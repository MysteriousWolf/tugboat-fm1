# Building Tugboat

macOS or Linux. On macOS (and any non x86-64 Linux) the JieLi compiler runs in Docker.

## Set up once

Install Python 3, Docker Desktop (macOS) and librsvg (`brew install librsvg`, or `apt install librsvg2-bin`), then:

```sh
tools/setup.sh
```

It adds only what is missing: a `.venv` with Pillow, the JieLi toolchain in `~/.jieli/toolchain`, and JieLi's AC79 SDK
(Apache-2.0, three of its files go into the package) in `~/fw-AC79_AIoT_SDK`. `JIELI_TOOLCHAIN` and `AC79_SDK` override
these paths.

## Build

```sh
./build.sh                    # build/tugboat.fwsc  (+ build/felucca.bin, the app; build/loader/ota.bin, the loader)
NVOICE=12 ./build.sh          # 12 voices (or 16), on both cores
./build.sh --release 1.4      # release build: package identity FM-1_914, build/tugboat-1.4.fwsc
```

The version shown on the FM-1 is `FELUCCA_VERSION` in `firmware/src/ui.c`. Build switches (environment, `0` or `1`,
defaults in `firmware/src/felucca.c`): `FELUCCA_FLASH` (storage), `FELUCCA_OTA` (update entry), `FELUCCA_CDC` (USB serial
console), `FELUCCA_UAC` (USB audio), `FELUCCA_UART` (TRS MIDI in).

## Graphics

Every graphic is SVG and becomes pixels only during the build (`tools/raster.py`, with `rsvg-convert`):

| Source | Becomes |
| --- | --- |
| `assets/brand/mark.svg`, `wordmark.svg` | the boot splash, the web icons and logo (`tools/gen_logo.py`) |
| `assets/brand/logo.svg`, `splash.svg`, `icon*.svg` | generated from the two above: `tools/gen_logo.py --svg assets/brand` |
| `assets/icons.svg` | the 12 x 12 UI icons (`tools/gen_icons.py`) |

Edit `mark.svg` or `wordmark.svg`, run `tools/gen_logo.py --svg assets/brand`, rebuild.

## Test

```sh
tests/run_tests.sh            # everything, after ./build.sh
HOST_ONLY=1 tests/run_tests.sh   # without the JieLi toolchain
SOAK_MIN=1 tests/run_tests.sh    # shorter soak runs (default 10 minutes each)
```

Host tests cover storage, MIDI, the update entry and loader, every engine and page, the modulation, both cores, a
click test of the mix, project formats, golden renders of every sound (`tests/golden.txt`), CPU cost budgets, the
command-line installer and, with Node.js, the web pages. After an intended change of the sound,
`GOLDEN_UPDATE=1 tests/run_tests.sh` rewrites the hashes; `BUDGET_UPDATE=1` the cost files.

The groovebox Tugboat grew from (`TUGBOAT_SYNTH=0`: four tracks, drums, the CC0 samples in `assets/samples-cc0/`) is
still in the code: the regression tests build it.

## Install your build

```sh
tools/site.sh --serve         # the website with your build: http://localhost:8767/webapp/installer/
.venv/bin/python tools/fm1_install.py build/tugboat.fwsc   # or from the command line
.venv/bin/python tools/fm1_install.py --info               # what the connected FM-1 runs
```

Web MIDI needs `localhost` or `https`. If an install fails and the FM-1 no longer starts, hold OCT− while switching on
(USB rescue); failing that, recovery needs [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).

## Publish

```sh
tools/site.sh && tools/publish_pages.sh   # the website, to the gh-pages branch (GitHub Pages)
```

A release: tag `vX.Y`, `gh release create vX.Y build/tugboat-X.Y.fwsc` with the version's section of
[CHANGELOG.md](../CHANGELOG.md) as notes, then publish the site. The `/release` skill does all of it.
