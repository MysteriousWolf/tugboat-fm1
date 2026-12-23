#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The project's repositories as a family: an icon and a README banner for each, on the logo's sea.
  tools/gen_family.py [DIR]     -> assets/brand/family/NAME-icon.svg, NAME-banner.svg, NAME-social.svg (1280 x 640)
The lettering is the wordmark's (assets/brand/wordmark.svg: x-height 74, stroke 17, round ends), drawn as lines."""
import re
import sys
from pathlib import Path

BRAND = Path(__file__).resolve().parent.parent / "assets" / "brand"
MARK = (BRAND / "mark.svg").read_text(encoding="utf-8")
WHITE, GREY, YELLOW, OCHRE, ORANGE, RUST, DARK = "#F4F4F6", "#C9CBD6", "#FFC618", "#DB9200", "#FF621A", "#D0440C", "#33343D"
BOAT = re.search(r'<g class="boat">.*?</g>', MARK, re.S).group(0)
SEA = "".join(re.findall(r'<path class="(?:gap|sea)"[^>]*/>', MARK))

O = "M8.5 -37 A28.5 28.5 0 0 1 65.5 -37 A28.5 28.5 0 0 1 8.5 -37 Z"
LETTERS = {                                          # (width, centre line)
    "a": (74, O + "M65.5 -65.5 V-8.5"), "b": (74, O + "M8.5 -103.5 V-8.5"), "d": (74, O + "M65.5 -103.5 V-8.5"),
    "o": (74, O), "p": (74, O + "M8.5 -65.5 V26.5"), "g": (74, O + "M65.5 -65.5 V-2 A28.5 28.5 0 0 1 15 16"),
    "c": (66, "M57.2 -57.2 A28.5 28.5 0 1 0 57.2 -16.8"), "e": (74, "M8.5 -37 H65.5 A28.5 28.5 0 1 0 57.2 -16.8"),
    "f": (56, "M48 -103.5 A28 28 0 0 0 20 -75.5 V-8.5 M8.5 -65.5 H44"), "h": (74, "M8.5 -103.5 V-8.5 M8.5 -37 A28.5 28.5 0 0 1 65.5 -37 V-8.5"),
    "i": (17, "M8.5 -65.5 V-8.5 M8.5 -98 V-97"), "j": (39, "M30.5 -65.5 V4 A22 22 0 0 1 8.5 26 M30.5 -98 V-97"),
    "l": (17, "M8.5 -103.5 V-8.5"), "m": (105, "M8.5 -65.5 V-8.5 M8.5 -43.5 A22 22 0 0 1 52.5 -43.5 V-8.5 M52.5 -43.5 A22 22 0 0 1 96.5 -43.5 V-8.5"),
    "n": (74, "M8.5 -65.5 V-8.5 M8.5 -37 A28.5 28.5 0 0 1 65.5 -37 V-8.5"), "r": (52, "M8.5 -65.5 V-8.5 M8.5 -37 A28.5 28.5 0 0 1 37 -65.5 H43"),
    "s": (60, "M49 -65.5 H24 A14.25 14.25 0 0 0 24 -37 H37 A14.25 14.25 0 0 1 37 -8.5 H10"),
    "t": (58, "M20 -89.5 V-38.5 A30 30 0 0 0 50 -8.5 M8.5 -65.5 H45"), "u": (74, "M8.5 -65.5 V-37 A28.5 28.5 0 0 0 65.5 -37 V-65.5"),
    "y": (74, "M8.5 -65.5 V-37 A28.5 28.5 0 0 0 65.5 -37 M65.5 -65.5 V-2 A28.5 28.5 0 0 1 15 16"),
    "-": (50, "M8.5 -37 H41.5"), "1": (39, "M8.5 -82 L30.5 -103.5 V-8.5"), " ": (22, ""),
}


def text(s, x, y, k, colour):
    out, at = [], 0
    for c in s:
        w, d = LETTERS[c]
        out.append(f'<path transform="translate({at})" d="{d}"/>' if d else "")
        at += w + 13
    return (f'<g transform="translate({x:g} {y:g}) scale({k:g})" fill="none" stroke="{colour}" stroke-width="17" '
            f'stroke-linecap="round" stroke-linejoin="round">{"".join(out)}</g>', (at - 13) * k)


def ring():
    band = f'<circle r="60" fill="none" stroke="{WHITE}" stroke-width="42" stroke-dasharray="34 60.248"/>'
    return (f'<g transform="translate(120 108) rotate(24)"><circle r="60" fill="none" stroke="{ORANGE}" stroke-width="42"/>'
            f'<circle r="43.5" fill="none" stroke="{RUST}" stroke-width="9"/>{band}</g>')


def synth():
    knobs = "".join(f'<circle cx="{x}" cy="{y}" r="8" fill="{WHITE}"/>' for x in (40, 64) for y in (62, 86))
    knobs += "".join(f'<circle cx="{x}" cy="62" r="8" fill="{WHITE}"/>' for x in (156, 178, 200))
    keys = "".join(f'<rect x="{34 + i * 22:g}" y="132" width="16" height="30" rx="8" fill="{DARK}"/>' for i in range(8))
    keys += "".join(f'<rect x="{x}" y="116" width="12" height="12" rx="6" fill="{DARK}"/>' for x in (47, 69, 113, 135, 157))
    return (f'<g transform="rotate(-5 120 120)"><rect x="16" y="38" width="208" height="140" rx="22" fill="{DARK}"/>'
            f'<rect x="82" y="50" width="60" height="50" rx="8" fill="#000"/>'
            f'<path d="M90 76 Q98 54 106 75 T122 75 T134 74" fill="none" stroke="{ORANGE}" stroke-width="5" stroke-linecap="round"/>'
            f'<rect x="150" y="78" width="58" height="22" rx="7" fill="{YELLOW}"/>{knobs}'
            f'<rect x="26" y="110" width="188" height="60" rx="14" fill="{YELLOW}"/>{keys}</g>')


def chip():
    pins = "".join(f'<rect x="{x}" y="22" width="12" height="100" rx="5" fill="{GREY}"/>' for x in (74, 101, 128, 155))
    pins += "".join(f'<rect x="38" y="{y}" width="164" height="12" rx="5" fill="{GREY}"/>' for y in (58, 85, 112, 139))
    return (f'{pins}<rect x="52" y="36" width="136" height="136" rx="20" fill="{YELLOW}"/><path d="M52 128 H188 V152 Q188 172 168 172 H72 Q52 172 52 152 Z" fill="{OCHRE}"/>'
            f'<rect x="72" y="56" width="96" height="84" rx="10" fill="#000"/>'
            f'<path d="M88 78 L108 96 L88 114" fill="none" stroke="{WHITE}" stroke-width="11" stroke-linecap="round" stroke-linejoin="round"/>'
            f'<path d="M120 116 H150" stroke="{ORANGE}" stroke-width="11" stroke-linecap="round"/>')


def lighthouse():
    return (f'<path d="M120 62 L6 24 V84 Z M120 62 L234 24 V84 Z" fill="{YELLOW}" opacity="0.32"/><path d="M120 62 L6 42 V68 Z M120 62 L234 42 V68 Z" fill="{YELLOW}"/>'
            f'<path d="M97 88 H143 L154.6 184 H85.4 Z" fill="{WHITE}"/><path d="M126 88 H143 L154.6 184 H131.3 Z" fill="{GREY}"/>'
            f'<path d="M94.1 112 H145.9 L149 138 H91 Z M88.1 162 H151.9 L154.6 184 H85.4 Z" fill="{ORANGE}"/>'
            f'<path d="M128.1 112 H145.9 L149 138 H129.4 Z M130.4 162 H151.9 L154.6 184 H131.3 Z" fill="{RUST}"/>'
            f'<rect x="88" y="80" width="64" height="11" rx="5.5" fill="{WHITE}"/><rect x="101" y="46" width="38" height="36" rx="5" fill="{DARK}"/>'
            f'<circle cx="120" cy="63" r="12" fill="{YELLOW}"/><path d="M95 48 Q98 24 120 20 Q142 24 145 48 Z" fill="{ORANGE}"/><circle cx="120" cy="19" r="5" fill="{WHITE}"/>')


FAMILY = {                                           # name: (picture, second line, what it says to a screen reader)
    "org": (BOAT, "synth project", "Tugboat synth project"), "tugboat-fm1": (synth(), "fm-1", "Tugboat for the FM-1"),
    "tugboat-flasher": (lighthouse(), "flasher", "Tugboat flasher"),
    "tugboat-bootloader": (ring(), "bootloader", "Tugboat bootloader"), "pi32v2-llc": (chip(), "compiler", "Tugboat compiler: pi32v2-llc"),
}


def doc(w, h, rx, label, body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img" aria-label="{label}">\n'
            f'<!-- generated by tugboat-fm1/tools/gen_family.py -->\n<rect width="{w}" height="{h}" rx="{rx}" fill="#000"/>\n{body}\n</svg>\n')


def pic(p, x, y, s):
    return f'<g transform="translate({x:g} {y:g}) scale({s / 240:g})">{p}{SEA}</g>'


def main(out):
    out.mkdir(parents=True, exist_ok=True)
    for name, (p, line, label) in FAMILY.items():
        size = 300
        wide = max(text(t, 0, 0, 1, "")[1] for t in ("tugboat", line))
        k = min(1, 800 / wide)
        wide *= k
        def lockup(w, h):
            x = (w - size - 50 - wide) / 2
            return (pic(p, x, h / 2 - size / 2 - 8, size) + text("tugboat", x + size + 50, h / 2 - 22 * k, k, WHITE)[0]
                    + text(line, x + size + 50, h / 2 + 118 * k, k, YELLOW)[0])
        (out / f"{name}-icon.svg").write_text(doc(240, 240, 0, label, pic(p, 24, 24, 192)), encoding="utf-8")
        (out / f"{name}-banner.svg").write_text(doc(1280, 360, 40, label, lockup(1280, 360)), encoding="utf-8")
        (out / f"{name}-social.svg").write_text(doc(1280, 640, 0, label, lockup(1280, 640)), encoding="utf-8")


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else BRAND / "family")
