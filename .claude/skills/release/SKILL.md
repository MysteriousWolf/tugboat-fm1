---
name: release
description: Publish Tugboat - the website to GitHub Pages and/or a versioned GitHub release with the firmware package. Use when asked to publish, deploy, release, or update the live site.
---

# Publish

Everything here is public: confirm with the user what is being published (site only, or a release vX.Y) before pushing.

## The website only

```sh
./build.sh && tools/site.sh && tools/publish_pages.sh
```

`publish_pages.sh` replaces the `gh-pages` branch of `origin` with `build/site` and prints the URL
(https://mysteriouswolf.github.io/tugboat-fm1/). Pages must be enabled once:
`gh api -X POST repos/MysteriousWolf/tugboat-fm1/pages -f 'source[branch]=gh-pages' -f 'source[path]=/'`
(already enabled: `gh api repos/MysteriousWolf/tugboat-fm1/pages`).

## A release vX.Y

1. `FELUCCA_VERSION` in `firmware/src/ui.c` reads `"TUGBOAT X.Y"`; `CHANGELOG.md` has a `## X.Y: ...` section at the
   top, plain language, user-facing changes first.
2. `/build` and `/test` pass.
3. Commit, then `git tag vX.Y && git push origin main vX.Y`.
4. Package: `cp build/tugboat.fwsc build/tugboat-X.Y.fwsc`.
5. Notes: the `## X.Y` section of CHANGELOG.md (without its heading) into a temp file, plus the install link.
   `gh release create vX.Y build/tugboat-X.Y.fwsc --title "Tugboat X.Y" --notes-file NOTES`.
6. Publish the website (above) so the installer serves the new package.
7. Report the release URL and the site URL.
