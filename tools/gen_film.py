#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What the website's 3D FM-1 shows: web/film.c plays the firmware's real UI and records its screens and lights; this
builds and runs it with the host compiler and packs the result (after ./build.sh: it needs build/gen).

  tools/gen_film.py [OUT]     -> build/film.json (web/make_site.py puts it into the overview page)

The JSON: pal (the colours, "rrggbb"), z (base64 of the zlib stream of all the screens, a byte a pixel, each XORed with
the one before), clips {name: [[screen, ms, lights low, lights high, buttons down, keys down, knobs x 7], ...]}."""
import base64
import json
import os
import shlex
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEAD, PIX = struct.Struct("<12sHIIHI7h"), 240 * 240


def record():
    with tempfile.TemporaryDirectory() as tmp:
        exe, raw = Path(tmp) / "film", Path(tmp) / "film.bin"
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-O2", "-w", "-DTUGBOAT_SYNTH=1", "-Ibuild/gen", "-Ifirmware/src", "-Ifirmware/hal",
                        "-o", exe, "web/film.c", "-lm"], cwd=ROOT, check=True)
        subprocess.run([exe, raw], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        return raw.read_bytes()


def main(out):
    raw, size = record(), HEAD.size + 2 * PIX
    clips, screens, seen, pal = {}, [], {}, {}
    for at in range(0, len(raw), size):
        name, ms, lo, hi, down, keys, *knobs = HEAD.unpack_from(raw, at)
        px = raw[at + HEAD.size:at + size]
        if px not in seen:
            seen[px] = len(screens)
            words = struct.unpack(f">{PIX}H", px)            # the canvas is byte-swapped, as the LCD takes it
            screens.append(bytes(pal.setdefault(w, len(pal)) if len(pal) < 256 or w in pal else 0 for w in words))
        clips.setdefault(name.rstrip(b"\0").decode(), []).append([seen[px], ms, lo, hi, down, keys, *knobs])
    if len(pal) > 255:
        print(f"film: more than 256 colours ({len(pal)}): some lost", file=sys.stderr)
    prev, stream = 0, bytearray()
    for s in screens:
        cur = int.from_bytes(s, "little")
        stream += (cur ^ prev).to_bytes(PIX, "little")
        prev = cur
    z = base64.b64encode(zlib.compress(bytes(stream), 9)).decode()
    rgb = [f"{(w >> 11) * 255 // 31:02x}{(w >> 5 & 63) * 255 // 63:02x}{(w & 31) * 255 // 31:02x}" for w in pal]
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps({"pal": rgb, "n": len(screens), "z": z, "clips": clips}, separators=(",", ":")), encoding="utf-8")
    print(f"film: {sum(map(len, clips.values()))} frames in {len(clips)} clips, {len(screens)} screens, {len(rgb)} colours, "
          f"{out.stat().st_size} B -> {out}")


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build" / "film.json")
