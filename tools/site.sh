#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Make the website (overview, installer, editor) from the last build, and optionally serve it.
#   tools/site.sh [VERSION] [--serve]     -> build/site   (VERSION: default the firmware's, firmware/src/ui.c)
set -e
cd "$(dirname "$0")/.."
[ -x .venv/bin/python ] && PY=.venv/bin/python || PY=python3
VER=$(sed -n 's/^#define FELUCCA_VERSION "TUGBOAT \([^"]*\)".*/\1/p' firmware/src/ui.c)
SERVE=0
for a in "$@"; do
    case "$a" in --serve) SERVE=1 ;; *) VER="$a" ;; esac
done
[ -f build/tugboat.fwsc ] || { echo "site.sh: no build/tugboat.fwsc (run ./build.sh first)"; exit 1; }
rm -rf build/site
"$PY" web/make_site.py build/tugboat.fwsc "$VER" build/site
touch build/site/.nojekyll
if [ "$SERVE" = 1 ]; then
    echo "site: http://localhost:8767/  (Web MIDI needs localhost or https; Ctrl+C stops)"
    exec "$PY" -m http.server 8767 --bind 127.0.0.1 --directory build/site
fi
