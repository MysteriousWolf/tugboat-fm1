---
name: logo
description: Change Tugboat's logo, icons or other graphics. Use when asked to edit the logo, mark, wordmark, app icon, boot splash, or the UI icon atlas.
---

# Graphics

All graphics are SVG in the repo; PNGs and firmware headers are made at build time (`tools/raster.py`, using
`rsvg-convert`). Never commit a PNG.

| Edit this | To change |
| --- | --- |
| `assets/brand/mark.svg` (240 x 240) | the tugboat: every logo, the app icons, the boot splash |
| `assets/brand/wordmark.svg` | "tugboat" as monoline strokes (x-height 72, stroke 12, baseline y = 0) |
| `tools/gen_logo.py` | how they are combined: `logo()`, `splash()` (240 x 188 on the device), `icon()` |
| `assets/icons.svg` + `icons.json` | the 12 x 12 UI icons (one rect a pixel run; 3 ink levels: #555, #AAA, #FFF) |

After editing:

```sh
.venv/bin/python tools/gen_logo.py --svg assets/brand     # regenerate logo.svg, splash.svg, icon*.svg
.venv/bin/python tools/gen_logo.py --png /tmp/tugboat-png  # look at the rasters
```

- The boot splash uses a 16-colour palette: black plus white `#F2F2F2`, orange `#FF621A`, yellow `#FFC618`, blue
  `#287CFF` (each at three levels). A new colour needs `splash_header()` in gen_logo.py changed too.
- Show the result (montage of the icon, logo and splash) before committing.
- The firmware's ABOUT page draws a tiny tugboat with rectangles (`firmware/src/ui_menu.c`, `ui.menu == 2`).
