---
name: ui-layout-review
description: Change or review Break Speed's ball-screen layout on emery, flint and gabbro; align button hints with the physical buttons, check the Listening indicator, capture every screen in the watch bezel, and prepare before/after screenshots for a PR.
---

# UI layout review

Applies to changes in `src/c/ui/layout.c` (all platform numbers) and `src/c/ui/ball_window.c`
(what is drawn where), and to any review of how the ball screens look. DESIGN.md §7.2 is the
authority for the layout; record changed numbers there (design-refinement skill).

## Button positions

Hints sit level with their buttons (DESIGN.md §7.2). The button centers, in display pixels,
come from the SDK emulator bezel art; print them with:

```sh
python3 tools/bezel_preview.py --platform emery --centers x -o /dev/null
```

| Platform | Back | Up | Select | Down |
|---|---|---|---|---|
| emery 200×228 | left, y 40 | y 40 | y 112–114 (center) | y 188 |
| flint 144×168 | left, y 23 | y 23 | y 84–85 (center) | y 145 |
| gabbro 260×260 | left, y 130 (center line) | about 24° above | y 128–130 (center line) | about 24° below |

- The art is about 3–5 % smaller than the real case, and the PebbleOS ActionBarLayer puts its
  Up/Down icons 10–14 px nearer the center (emery 54/174, flint 33/135, gabbro y 89/171). Treat
  the rows as ±5 px until a hardware photo confirms them.
- Sources: SDK `toolchain/share/qemu/pebble-decorations/*.png` with the screen origins and button
  boxes from PebbleOS `pebble/emscripten/shell.html`; `action_bar_layer.c`
  `prv_vertical_icon_margin`. No published mechanical drawing gives button positions.

## Capture and look

```sh
pebble build -- --mode=debug
python3 test/emulator/layout_review.py --no-build --keep --guides     # every platform
python3 test/emulator/layout_review.py --no-build --keep --platform gabbro
```

It drives the debug build through Standby, Calibrating (full Listening banner), Ready (corner
icon), an Excellent result, Kept, Standby with the last speed, a solid Average result with
statistics, Miscue, a "--" result and Error. Shots go to `build/layout-review/<platform>/`, and
`build/layout-review/<platform>.png` places them in the watch bezel; `--guides` draws a magenta
line from each button across the screen. View the sheets, not only single shots.

For any screenshot: `python3 tools/bezel_preview.py --platform P --guides a.png b.png -o sheet.png`.

## What to check

- Each hint's text is centered on its guide line (±3 px), Select inside the stripe, Back on the
  left. On gabbro, Back's hint is left of the circle on the center line, facing Select.
- Nothing is cut off: no "…" from `GTextOverflowModeTrailingEllipsis`. Side labels fall back to
  Gothic 14 Bold, then to the flint abbreviation; check the longest ones ("Calibrating",
  "Excellent", "No reading", "Cancel", "Discard", "Miscue").
- Listening indicator (DESIGN.md §3.3, UI-4): the full-width banner may cover the Down hint for its
  first 3 s; after it shrinks, nothing may sit under the corner icon (bottom left, 38×38 on
  emery, 30×30 on flint) or the gabbro dome (bottom center, about 36 px).
- Round: text stays inside the circle with a margin; a line's usable width at height y is
  `2*sqrt(130² - (y-130)²)` minus margins, taken at the text edge farthest from the center.
- Solid balls: text above and below the stripe uses the on-color, not black.
- flint is black and white and 144 px wide: the Up/Back row shares the top with the clock.

## Before and after for a PR

Build the base commit in a worktree so both builds run on the same emulators:

```sh
git worktree add /tmp/bs-base origin/main
ln -s "$PWD/node_modules" /tmp/bs-base/node_modules
(cd /tmp/bs-base && pebble build -- --mode=debug)
python3 test/emulator/layout_review.py --keep --guides \
  --pbw /tmp/bs-base/build/break-speed-debug.pbw --out build/layout-review-base
python3 test/emulator/layout_review.py --no-build --keep --guides
git worktree remove --force /tmp/bs-base
```

Do not rebuild `build/` while a suite or capture runs: each platform installs the PBW when it
starts, so a rebuild mixes builds. A capture takes about 1 min per platform once the emulators
have booted.

The GitHub API cannot attach images to a PR. To show screenshots in a PR without adding them to
the default branch: commit the sheets (for example `docs/design/layout-review/`), push, link
them in the PR body as
`https://github.com/<owner>/<repo>/blob/<that commit>/<path>?raw=true`, then remove them in the
next commit. GitHub keeps the PR's commits under `refs/pull/<n>/head`, so the links keep
working after a squash merge. Keep images in the repository only when they replace the mockups
in `docs/design/mockups/` (design-refinement skill).

Then run the emulator sanity suite on every platform (pebble-local-testing skill):
`test/emulator/run.py` samples stripe colors at fixed points (`STRIPE`, `check_ball`) and the
bottom-line row, so a stripe or row change must update it.
