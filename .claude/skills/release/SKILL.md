---
name: release
description: Publish Tugboat - the website to GitHub Pages and/or a versioned GitHub release with the firmware package. Use when asked to publish, deploy, release, or update the live site.
---

# Publish

Everything here is public: confirm with the user what is being published (site only, or a release vYY.N) before pushing.

## The website only

```sh
./build.sh && tools/site.sh && tools/publish_pages.sh
```

`publish_pages.sh` replaces the `gh-pages` branch of `origin` with `build/site` and prints the URL
(https://mysteriouswolf.github.io/tugboat-fm1/). Pages must be enabled once:
`gh api -X POST repos/MysteriousWolf/tugboat-fm1/pages -f 'source[branch]=gh-pages' -f 'source[path]=/'`
(already enabled: `gh api repos/MysteriousWolf/tugboat-fm1/pages`).

## A release vYY.N

1. `FELUCCA_VERSION` in `firmware/src/ui.c` reads `"TUGBOAT YY.N"`; `CHANGELOG.md` has a `## YY.N: ...` section at the
   top, plain language, user-facing changes first.
2. `/build` and `/test` pass.
3. Commit, then `git tag vYY.N && git push origin main vYY.N`.
4. Package: `cp build/tugboat.fwsc build/tugboat-YY.N.fwsc`.
5. Notes: the `## YY.N` section of CHANGELOG.md (without its heading) into a temp file, plus the install link.
   `gh release create vYY.N build/tugboat-YY.N.fwsc --title "Tugboat YY.N" --notes-file NOTES`.
6. Publish the website (above) so the installer serves the new package.
7. Report the release URL and the site URL.
