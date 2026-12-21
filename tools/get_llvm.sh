#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Download the pi32v2 LLVM (clang, ld.lld; github.com/jvitkauskas/pi32v2-llvm), check it against the
# pinned SHA-256 and link it as DEST/toolchain. Native on macOS and Linux (arm64, x86-64).
#   tools/get_llvm.sh [DEST]      (default: ~/.pi32v2-llvm)
set -e
VER=23.1.8-3
DEST="${1:-$HOME/.pi32v2-llvm}"
case "$(uname -s)-$(uname -m)" in
    Darwin-arm64)  HOST=macos-arm64; SUM=ac65dfffce6faa84898d43ea1c93a73fdf1d7ba93d8a164706663948b3994720 ;;
    Darwin-x86_64) HOST=macos-x64;   SUM=e9c7e37975646126fc1fd8b8f90f2070c0eafee3c13e5fa5e84a0b2c772df2a4 ;;
    Linux-x86_64)  HOST=linux-x64;   SUM=8d4a54492e2bff33bc9418750c7beba26faa4363df3eb2faab69240d8273488a ;;
    Linux-aarch64) HOST=linux-arm64; SUM=d35c30c078c5e1e54a9877251d512c87cab0baf664dea06da18dfdd1a139afeb ;;
    *) echo "get_llvm: no pi32v2 LLVM build for $(uname -s) $(uname -m)"; exit 1 ;;
esac
NAME="pi32v2-llvm-$VER-$HOST"
mkdir -p "$DEST"
if [ ! -x "$DEST/$NAME/bin/clang" ]; then
    TMP="$DEST/$NAME.tar.xz"
    curl -fL --retry 3 -o "$TMP" "https://github.com/jvitkauskas/pi32v2-llvm/releases/download/pi32v2-$VER/$NAME.tar.xz"
    if command -v sha256sum >/dev/null; then GOT=$(sha256sum "$TMP" | cut -d' ' -f1); else GOT=$(shasum -a 256 "$TMP" | cut -d' ' -f1); fi
    [ "$GOT" = "$SUM" ] || { rm -f "$TMP"; echo "get_llvm: SHA-256 $GOT, expected $SUM"; exit 1; }
    tar -xJf "$TMP" -C "$DEST"
    rm -f "$TMP"
    [ "$(uname -s)" = Darwin ] && xattr -dr com.apple.quarantine "$DEST/$NAME" 2>/dev/null || true
fi
ln -sfn "$NAME" "$DEST/toolchain"
echo "PI32V2_LLVM=$DEST/toolchain ($NAME)"
