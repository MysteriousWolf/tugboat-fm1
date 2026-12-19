---
name: build
description: Build the Tugboat firmware package (build/tugboat.fwsc) for the M-VAVE FM-1. Use when asked to build, compile, or make the firmware, including 12/16-voice or release builds, or when a build fails.
---

# Build the firmware

1. If `.venv/bin/python`, `~/.jieli/toolchain/pi32v2/bin/clang` or `~/fw-AC79_AIoT_SDK/cpu/wl82/tools/uboot.boot` is
   missing, run `tools/setup.sh` first (it only adds what is missing).
2. On macOS the compiler runs in Docker. If `docker info` fails, start it with `open -a Docker` and wait until
   `docker info` succeeds (poll every few seconds, up to about a minute).
3. Build (takes a few minutes; run it in the background):

   | Want | Command |
   | --- | --- |
   | normal build | `./build.sh` |
   | 12 or 16 voices | `NVOICE=12 ./build.sh` |
   | release package | `./build.sh --release X.Y` (one digit each; identity FM-1_9XY) |

4. Report the last lines: the `ok` checks (image size, RAM, pool) and `package build/tugboat.fwsc`.

## When it fails

- `the flash is full`: build.py retries with the text boot logo by itself; if that fails too, the image is too big.
  Look at what grew (`build/felucca.dis`); do not drop features without asking.
- `no rsvg-convert`: `brew install librsvg` (graphics are SVG, rasterized during the build).
- A generator failing (`tools/gen_*.py`): run it alone, e.g. `.venv/bin/python tools/gen_logo.py /tmp/x.h`.

## Notes

- The version on the device is `FELUCCA_VERSION` in `firmware/src/ui.c` (`"TUGBOAT X.Y"`; splash.c strips the name).
- Outputs: `build/felucca.bin` (app), `build/loader/ota.bin` (update loader), `build/tugboat.fwsc` (the package).
- After building, offer `/test` and, to try it on a device, `/site` (serves the installer locally).
