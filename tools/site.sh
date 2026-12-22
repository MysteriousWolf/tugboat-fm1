#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Make the website (overview, the editor with its installer) from the last build, and optionally serve it.
#   tools/site.sh [VERSION] [--serve]     -> build/site   (VERSION: default the firmware's, firmware/src/ui.c;
#   build/tugboat-VERSION.fwsc if it is there, else build/tugboat.fwsc; a suffix, 26.1-beta1, marks the site as a beta)
set -e
cd "$(dirname "$0")/.."
PY=python3
VER=$(sed -n 's/^#define FELUCCA_VERSION "TUGBOAT \([^"]*\)".*/\1/p' firmware/src/ui.c)
SERVE=0
for a in "$@"; do
    case "$a" in --serve) SERVE=1 ;; *) VER="$a" ;; esac
done
PKG="build/tugboat-$VER.fwsc"
[ -f "$PKG" ] || PKG=build/tugboat.fwsc
[ -f "$PKG" ] || { echo "site.sh: no $PKG (run ./build.sh first)"; exit 1; }
case "$VER" in *-*) BETA=--beta ;; *) BETA= ;; esac
rm -rf build/site
"$PY" tools/gen_film.py                          # the firmware's screens for the overview's 3D FM-1
"$PY" tools/gen_play.py || [ $? = 3 ]             # the firmware as WebAssembly, for the editor's demo
sh tools/get_bootloader.sh || [ $? = 3 ]          # its bootloader, for the same
"$PY" web/make_site.py "$PKG" "$VER" build/site $BETA
touch build/site/.nojekyll
if [ "$SERVE" = 1 ]; then
    echo "site: http://localhost:8767/  (Web MIDI needs localhost or https; Ctrl+C stops)"
    exec "$PY" -m http.server 8767 --bind 127.0.0.1 --directory build/site
fi
