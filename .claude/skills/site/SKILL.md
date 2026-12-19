---
name: site
description: Make and preview the Tugboat website (overview, installer, editor) from the current build, locally. Use when asked to preview the site or web pages, try the installer or editor locally, or install a local build on an FM-1.
---

# Make and preview the website

1. Needs `build/tugboat.fwsc`; if it is missing or older than the firmware sources, run `/build` first.
2. `tools/site.sh` writes `build/site/`; `tools/site.sh --serve` also serves it on http://localhost:8767/ (run in the
   background; stop it by its task id when done).
3. Pages: `/` the overview (`web/site/index.html`), `/webapp/installer/` (`web/index_pkg.html`), `/webapp/editor/`
   (`web/editor.html`; `?mock=1` works without an FM-1).
4. To look at a page, screenshot it with headless Chrome/Playwright at desktop (1280 wide) and phone (390 wide) sizes.

## Editing the pages

- `web/site/index.html`: the overview. The control map and menu map are data in its script (`C`, `MENUS`,
  `ENGINES`): keep them in step with the firmware (`firmware/src/panel.c` buttons, `firmware/src/params.c` PAGES,
  synth build).
- `web/index_pkg.html`: the installer. Its script is the install logic: change the markup and the `TEXT` strings,
  not the flow. `<!--LOGO-->`, `/*LIB*/`, `/*META*/` are filled by `web/make_site.py`.
- English only, plain and short. Colours: `--orange #ff621a`, `--yellow #ffc618`, `--blue #287cff` on `#0b0b0d`.
- After editing, run `node web/test_web.mjs`.

## Installing on a connected FM-1

Web MIDI needs Chrome or Edge on localhost or https. From the terminal instead:
`.venv/bin/python tools/fm1_install.py build/tugboat.fwsc` (`--info` shows what the FM-1 runs). Installing firmware is
the user's call: ask before flashing a device.
