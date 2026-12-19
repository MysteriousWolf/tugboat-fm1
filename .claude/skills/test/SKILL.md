---
name: test
description: Run Tugboat's host test suite (engines, UI, MIDI, storage, golden renders, web pages). Use when asked to test, verify a change, or check that nothing broke.
---

# Run the tests

```sh
SOAK_MIN=1 tests/run_tests.sh            # after ./build.sh (uses build/tugboat.fwsc)
SOAK_MIN=1 HOST_ONLY=1 tests/run_tests.sh   # without a firmware build
```

- Takes several minutes: run it in the background and redirect to a log, then grep the log for `FAIL`,
  `Assertion`, `error:` and lines like `N failed` with N > 0. Every check prints `ok` or `FAIL`.
- `SOAK_MIN` shortens the two soak runs (default 10 minutes each). Use the default only when asked for a full run.
- Web tests need Node.js (`node web/test_web.mjs`).
- Only the synth screens: compile `tests/tugboat_ui_test.c` the way `run_tests.sh` does (`SYN=` line) and pass a
  directory: it writes the device screens as `.ppm` there (convert with `magick x.ppm -filter point -resize 200% x.png`
  to look at them).

## Known on macOS

- `soak_test.c:130` (the groovebox soak, `TUGBOAT_SYNTH=0`) can assert on macOS; it did before the Tugboat rename too.
  Report it, don't hide it.

## After an intended change of the sound

Golden render hashes live in `tests/golden.txt`: `GOLDEN_UPDATE=1 tests/run_tests.sh` rewrites them,
`BUDGET_UPDATE=1` the CPU cost files. Only do this when the user confirms the sound change is intended.
