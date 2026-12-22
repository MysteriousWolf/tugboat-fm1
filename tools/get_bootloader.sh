#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Tugboat's bootloader (MIT, github.com/tugboat-synth/tugboat-bootloader) as WebAssembly, for the website's demo.
#   tools/get_bootloader.sh     -> build/mboot.wasm
# From $MBOOT or ../tugboat-bootloader if there, else from a clone in ~/.cache/tugboat. It needs Rust with the
# wasm32-unknown-unknown target; without it, or without the source, it leaves with 3: the demo then has no bootloader.
set -e
cd "$(dirname "$0")/.."
OUT="$PWD/build/mboot.wasm"
DIR="${MBOOT:-$PWD/../tugboat-bootloader}"
if [ ! -d "$DIR" ]; then
    DIR="$HOME/.cache/tugboat/tugboat-bootloader"
    if [ -d "$DIR/.git" ]; then git -C "$DIR" pull -q --ff-only || true
    else git clone -q -b tugboat https://github.com/tugboat-synth/tugboat-bootloader "$DIR" || { echo "get_bootloader: no source" >&2; exit 3; }; fi
fi
[ -f "$DIR/tools/web.sh" ] || { echo "get_bootloader: $DIR has no tools/web.sh" >&2; exit 3; }
rm -f "$OUT"
sh "$DIR/tools/web.sh" "$OUT"
