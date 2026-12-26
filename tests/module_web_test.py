#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Modules from end to end: the FM-1's module files, the web editor's code (web/editor.html) and the firmware's commands
(tests/module_web.c as WebAssembly), driven by tests/module_web_test.mjs.

    tests/module_web_test.py

Needs build/gen, a pi32v2 compiler (TOOLCHAIN), clang with wasm32, wasm-ld and node; says so and passes without them."""
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
os.environ.setdefault("PI32V2_LLVM", str(Path.home() / ".pi32v2-llvm" / "toolchain"))
if (Path(os.environ["PI32V2_LLVM"]) / "bin" / "clang").exists():
    os.environ.setdefault("TOOLCHAIN", "llvm")
import build_module as bm  # noqa: E402
import gen_play  # noqa: E402

OUT = ROOT / "build" / "module_web"
EXPORTS = ["rx", "sysex", "tx", "tx_take", "start", "restart", "nor", "cut", "dead", "song"]


def main():
    cc, ld = gen_play.tools()
    node = shutil.which("node")
    try:
        bm.build.tc("cc", "--version")
    except SystemExit:
        cc = None
    if not (cc and ld and node):
        print("   (modules from end to end: left out, no wasm-ld, node or pi32v2 compiler)")
        return 0
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    names = sorted(f.stem for f in bm.MODS.glob("*.c"))
    for n in names:
        img = bm.make(n)
        (OUT / f"{n}.tbm").write_bytes(img)
        (OUT / f"{n}.placed").write_bytes(bm.place(img, bm.MOD_BASE + 0x4300, bm.WRITING))
    subprocess.run([cc, "--target=wasm32", "-O1", "-w", "-ffreestanding", "-fno-builtin-memset", "-fno-builtin-memcpy",
                    "-ffunction-sections", "-fdata-sections", "-DTUGBOAT_SYNTH=1", "-Iweb/play/include", "-Ibuild/gen", "-Ifirmware/src",
                    "-Ifirmware/hal", "-c", "tests/module_web.c", "-o", OUT / "fm1.o"], cwd=ROOT, check=True)
    subprocess.run([ld, "--no-entry", "--gc-sections", "-z", "stack-size=262144", "--initial-memory=34603008", "--allow-undefined",
                    *(f"--export=play_{e}" for e in EXPORTS), OUT / "fm1.o", "-o", OUT / "fm1.wasm"], cwd=ROOT, check=True)
    return subprocess.run([node, ROOT / "tests" / "module_web_test.mjs", OUT, *names]).returncode


if __name__ == "__main__":
    sys.exit(main())
