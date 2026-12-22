#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# One-time setup for building Tugboat on macOS or Linux. Safe to run again: it only adds what is missing.
#   ~/.jieli/toolchain            the JieLi compiler (tools/get_toolchain.sh)
#   ~/.pi32v2-llvm/toolchain      the pi32v2 LLVM, TOOLCHAIN=llvm (tools/get_llvm.sh)
#   ~/fw-AC79_AIoT_SDK            three files of JieLi's AC79 SDK (Apache-2.0) the package needs
set -e
cd "$(dirname "$0")/.."
AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
JIELI="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"

if [ ! -x "$JIELI/pi32v2/bin/clang" ]; then
    echo "setup: JieLi toolchain"
    sh tools/get_toolchain.sh
fi

if [ ! -x "${PI32V2_LLVM:-$HOME/.pi32v2-llvm/toolchain}/bin/clang" ]; then
    echo "setup: pi32v2 LLVM"
    sh tools/get_llvm.sh
fi

if [ ! -f "$AC79_SDK/cpu/wl82/tools/uboot.boot" ]; then
    echo "setup: JieLi AC79 SDK -> $AC79_SDK"
    git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git "$AC79_SDK"
fi

missing=""
command -v python3 >/dev/null || missing="$missing python3"
command -v rsvg-convert >/dev/null || missing="$missing rsvg-convert (optional: the website's icons; brew install librsvg / apt install librsvg2-bin)"
python3 tools/gen_play.py --check || missing="$missing clang-with-wasm32+wasm-ld (optional: the website's playable demo; brew install llvm lld / apt install clang lld)"
command -v node >/dev/null || missing="$missing node (optional: the web tests)"
if [ "$(uname -s)" != Linux ] || [ "$(uname -m)" != x86_64 ]; then
    docker info >/dev/null 2>&1 || missing="$missing docker (running: the toolchain is Linux x86-64)"
fi
[ -z "$missing" ] && echo "setup: ready. ./build.sh" || echo "setup: still needed:$missing"
