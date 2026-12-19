#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rasterize SVG at build time. Every graphic in the repo is SVG; PNGs exist only in build/.

  raster.png(svg_text, width, height, background=None) -> PIL.Image (RGBA)

Uses rsvg-convert (librsvg: `brew install librsvg`, `apt install librsvg2-bin`), else the cairosvg module.
"""
import io
import shutil
import subprocess

from PIL import Image


def png(svg, w, h, background=None):
    data = svg.encode() if isinstance(svg, str) else svg
    exe = shutil.which("rsvg-convert")
    if exe:
        cmd = [exe, "-w", str(w), "-h", str(h)] + (["-b", background] if background else [])
        out = subprocess.run(cmd, input=data, capture_output=True, check=True).stdout
    else:
        try:
            import cairosvg
        except ImportError:
            raise SystemExit("raster: need rsvg-convert (brew install librsvg / apt install librsvg2-bin) or pip install cairosvg")
        out = cairosvg.svg2png(bytestring=data, output_width=w, output_height=h, background_color=background)
    im = Image.open(io.BytesIO(out)).convert("RGBA")
    if im.size != (w, h):
        im = im.resize((w, h), Image.LANCZOS)
    return im
