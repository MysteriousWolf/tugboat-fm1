---
name: site
description: Make and preview the Tugboat website (overview, installer, editor) from the current build, locally. Use when asked to preview the site or web pages, try the installer or editor locally, or install a local build on an FM-1.
---

# Make and preview the website

1. Needs `build/tugboat.fwsc`; if it is missing or older than the firmware sources, run `/build` first.
2. `tools/site.sh` writes `build/site/`; `tools/site.sh --serve` also serves it on http://localhost:8767/ (run in the
   background; stop it by its task id when done).
3. Pages: `/` the overview (`web/site/index.html`), `/webapp/editor/` (`web/editor.html`: the editor and, in its
   Install tab, the installer; `?mock=1` works without an FM-1). `/webapp/installer/` only redirects to `editor/#install`.
4. To look at a page, screenshot it with headless Chrome/Playwright at desktop (1280 wide) and phone (390 wide) sizes.

## Editing the pages

- `web/site/index.html`: the overview. The FM-1 is drawn by its script (`draw`, the real panel layout) and turns in
  3D as the story scrolls (`VIEWS`, `STEPS`). Its screens, lights, turns and presses are played on the firmware's real
  UI by `web/film.c` and packed by `tools/gen_film.py` (tools/site.sh runs it): change the clips there. The control map, menu map and engines
  are data there (`C`, `MENUS`, `ENGINES`, `ICON`): keep them in step with the firmware (`firmware/src/panel.c`,
  `firmware/src/params.c` PAGES, synth build).
- `web/editor.html`: its last script is the installer (the Install tab): change the markup and the `TEXT` strings,
  not the flow. `/*LIB*/`, `/*META*/null`, `<!--BANNER-->` are filled by `web/make_site.py`.
- Colours and the logo come from `assets/brand` (`theme.css`, `mark.svg`, `wordmark.svg`): edit them there, then
  `tools/gen_brand.py` copies them into the pages (between `/*THEME*/` and `<!--LOGO-->` markers). Yellow
  (`--accent`) is the accent. English only, plain and short.
- After editing, run `node web/test_web.mjs`.

## Installing on a connected FM-1

Web MIDI needs Chrome or Edge on localhost or https. Installing firmware is the user's call: ask before flashing a
device.
