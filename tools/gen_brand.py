#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Copy the shared brand into the web pages, in place (so each page also works opened as a file):

  assets/brand/theme.css  -> between /*THEME*/ and /*THEME-END*/ in each page's <style>
  the logo (gen_logo.py)  -> between <!--LOGO--> and <!--LOGO-END-->
  assets/brand/sea.js     -> between /*SEA*/ and /*SEA-END*/ (the logo's moving sea)
  assets/brand/third-party/m-vave.svg -> /*MVAVE*/"path"/*MVAVE-END*/ in web/fm1_model.js (the back of the 3D FM-1)

  tools/gen_brand.py           rewrite the pages
  tools/gen_brand.py --check   exit 1 if a page is out of date (tests/run_tests.sh)
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import gen_logo  # noqa: E402

PAGES = [ROOT / "web" / "editor.html", ROOT / "web" / "site" / "index.html"]


def theme():
    css = (ROOT / "assets" / "brand" / "theme.css").read_text(encoding="utf-8")
    return re.sub(r"/\*.*?\*/\s*", "", css, flags=re.S).strip()


def mvave():
    svg = (ROOT / "assets" / "brand" / "third-party" / "m-vave.svg").read_text(encoding="utf-8")
    return re.search(r'viewBox="([^"]+)"', svg).group(1), re.search(r' d="([^"]+)"', svg).group(1)


def update(text):
    out, n1 = re.subn(r"/\*THEME\*/.*?/\*THEME-END\*/", lambda m: "/*THEME*/\n" + theme() + "\n/*THEME-END*/", text, flags=re.S)
    out, n2 = re.subn(r"<!--LOGO-->.*?<!--LOGO-END-->", lambda m: "<!--LOGO-->" + gen_logo.logo().strip() + "<!--LOGO-END-->",
                      out, flags=re.S)
    sea = (ROOT / "assets" / "brand" / "sea.js").read_text(encoding="utf-8").strip()
    out = re.sub(r"/\*SEA\*/.*?/\*SEA-END\*/", lambda m: "/*SEA*/\n" + sea + "\n/*SEA-END*/", out, flags=re.S)
    vb, d = mvave()
    out = re.sub(r"/\*MVAVE\*/.*?/\*MVAVE-END\*/", lambda m: f'/*MVAVE*/{{ box: "{vb}", d: "{d}" }}/*MVAVE-END*/', out, flags=re.S)
    return out, n1, n2


def main():
    check, stale = "--check" in sys.argv, []
    for p in [*PAGES, ROOT / "web" / "fm1_model.js"]:
        old = p.read_text(encoding="utf-8")
        new, n1, n2 = update(old)
        if p in PAGES and (n1 != 1 or n2 < 1):
            sys.exit(f"{p}: needs one /*THEME*/ ... /*THEME-END*/ and a <!--LOGO--> ... <!--LOGO-END-->")
        if new != old:
            stale.append(p.relative_to(ROOT))
            if not check:
                p.write_text(new, encoding="utf-8")
    if check and stale:
        sys.exit("brand out of date (run tools/gen_brand.py): " + ", ".join(map(str, stale)))
    print("brand: " + ("up to date" if not stale else "updated " + ", ".join(map(str, stale))))


if __name__ == "__main__":
    main()
