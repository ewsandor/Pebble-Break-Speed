---
alwaysApply: true
---

## Project Overview

This is Break Speed, a Pebble watchapp written in C using the Pebble SDK. It estimates a
pool break's cue ball speed by timing two impact sounds with the watch microphone. A PebbleKit
JS component hosts the Clay settings page.

**Status:** implemented and emulator-tested; detection parameters are provisional until
hardware data exists. [DESIGN.md](DESIGN.md) is the authority: §2 holds
the requirements, which supersede [docs/historical/REQUIREMENTS.md](docs/historical/REQUIREMENTS.md).
Read it before product or architecture changes. Do not invent detection parameters,
correction factors or accuracy claims; parameters still to be measured are listed in DESIGN.md
§16. Change requirements only with the owner's agreement.

## Supported Platforms

The app targets only the watches with the local Microphone API (`mic_capture_start()`):
- emery (Pebble Time 2, 200×228 color) — primary
- gabbro (Pebble Round 2, 260×260 round color) — primary
- flint (Pebble 2 Duo, 144×168 black and white) — supported with abbreviations

aplite, basalt, chalk and diorite are not supported: they have no microphone or only
dictation. `PBL_MICROPHONE` is also defined on dictation-only platforms; check
`defined(PBL_MICROPHONE) && !defined(PBL_SDK_FROZEN)` or the start result.

## Toolchain

The pebble-tool and SDK versions are pinned in `tools/setup_env.sh`. Run it to
install or repair the toolchain (pebble-tool, SDK, IPv4 shim for IPv6-less
containers, `npm ci`); CI and Copilot run it via `.github/actions/setup-pebble`.
Check for an existing install first (`command -v pebble`, `pebble sdk list`).

## Commands

```bash
# Build the app for all platforms (release)
pebble build

# Build the debug variant (separate UUID, installs beside release)
pebble build -- --mode=debug

# Clean build artifacts
pebble clean

# Install the app on specific emulator
pebble install --emulator emery

# Screenshot the running emulator
pebble screenshot --scale 6 --no-open screenshot.png
```

If you need more information on the `pebble` command or a sub-command, append `--help`.

## Verify your work

After every change, build, install, look at the result and read the logs. Do not stop at a successful build.

```bash
pebble build
pebble install --emulator emery --logs   # streams APP_LOG output; Ctrl-C once the app is up
pebble screenshot --scale 6 --no-open screenshot.png   # then view screenshot.png
pebble emu-button click select                          # drive the app
pebble screenshot --scale 6 --no-open screenshot.png   # check the new state
```

`pebble logs --emulator emery` streams until Ctrl-C, so run it in a second terminal or in the background while you interact with the app, and stop it before moving on.

Only keep a connection open (`pebble logs`, `--logs`) while you actually need its output. On a physical watch (`--phone` / `--cloudpebble`), an open log stream keeps Bluetooth active and drains the battery of the watch and phone. Leave out `--logs` when you only need to install, and stop any log stream as soon as you have what you need.

Repeat with `--emulator <platform>` for each platform in `targetPlatforms` in package.json. The round gabbro display and the small black-and-white flint display need their own check.

### Tests

Tests are deterministic and run locally without AI tools (DESIGN.md §14.1). Do not claim
tests passed unless they ran.

```bash
make -C test/host                       # core unit tests (gcc, no SDK)
make -C test/host corpus                # audio regression on synthetic fixtures
node test/pkjs/settings.test.js         # phone-side SETTINGS conversion
python3 test/pkjs/clay_selftest.py      # Clay page behavior (needs Chromium/Chrome)
python3 test/emulator/run.py [--platform emery] [--tier comprehensive] [--keep]
python3 test/emulator/run.py --release-smoke
python3 test/emulator/store_screenshots.py
python3 test/emulator/layout_review.py [--platform emery] [--guides]   # every ball screen in the bezel
```

Keep new tests deterministic and document their commands here and in README.md.

### Microphone in the emulator

```bash
make -C test/host fixtures                                               # build/host-tests/audio/
pebble emu-mic --emulator emery --vnc --file build/host-tests/audio/clean-8ft-25mph.wav
pebble emu-permission --emulator emery --vnc WatchMicrophone --deny     # --grant / --reset
```

- The OS Listening indicator covers the bottom of the screen while the mic is on (emery
  38 px, flint 30 px, gabbro dome ~36 px). On rect displays it shrinks to a corner square at
  the bottom left after 3 s; wait about 4 s before a screenshot. Only the right-aligned Down
  hint may sit in that band (the banner covers it briefly); nothing goes under the corner square
  or the dome. `src/c/ui/layout.c` holds the layout.
- Emulator audio tests check the software path only. They are not acoustic or accuracy
  evidence (DESIGN.md §14.2).
- Never transmit, persist or log raw audio, including in debug builds (DESIGN.md MEA-2).

### Headless Environments

If you're running in an environment without a window server (e.g., headless Linux, Docker, CI), you must add `--vnc` to **all commands that interact with the emulator**. This includes app installs, screenshots, button presses, and any `emu-*` commands:

```bash
pebble install --emulator basalt --vnc
pebble screenshot --vnc --scale 6 --no-open screenshot.png
pebble emu-button --emulator basalt --vnc click select
```

The `--vnc` flag enables a VNC-based display backend that doesn't require X11.

## Project Structure

```
src/c/main.c           - Entry point
src/c/app/             - State machine, microphone, settings, session, strings, logging
src/c/ui/              - Ball and table windows, layout, colors
src/c/core/            - Portable C99 detector, geometry and speed; no pebble.h
src/pkjs/              - Clay settings page and SETTINGS forwarding
resources/             - Icons (generated) and their SVG sources
tools/                 - Artwork build, Clay page preview, bezel screenshot preview
test/host/             - Host unit tests and audio regression runner
test/audio/            - Synthetic fixture generator
test/pkjs/             - Phone-side tests
test/emulator/         - Emulator suites and store screenshots
docs/design/mockups/   - Design mockup sheets
.agents/skills/        - Project AI skills (see below)
.github/               - CI workflows and the setup-pebble action
```
## Configuration

The project is a watchapp (`"watchface": false`), manifest v2 (the SDK default), declaring
`WatchMicrophone` and `configurable` (DESIGN.md §9.5). Message keys are UNITS, GOAL_EXC,
GOAL_FAIR, GOAL_POOR, FLICK and REVIEW_S (§9.2).

## Project skills

Use the skill in `.agents/skills/` that matches the task:

| Skill | For |
|---|---|
| `pebble-local-testing` | Setup (`tools/setup_env.sh`, cloud containers), builds, every test suite, debugging, size checks, physical watch |
| `emulator-management` | Emulator lifecycle, logs, driving the app, screenshots, quirks |
| `detector-tuning` | Calibration and tuning of the detector and frame guard, fixtures, recordings |
| `clay-settings` | Settings page and SETTINGS keys, offline preview and self-test |
| `ui-layout-review` | Ball-screen layout, hints aligned with the buttons, bezel screenshots, before/after for PRs |
| `artwork-assets` | Icons, resources, store assets, credits |
| `design-refinement` | Recording decisions and measurements in DESIGN.md, Mermaid checks, doc consistency |
| `version-bump` | Version updates and the release flow |

## Architecture

See DESIGN.md §4. Summary:

1. **Core** (`src/c/core/`): portable impulse-pair detector, table geometry and speed
   conversion. Integer/fixed-point (no FPU), time measured in samples, host-testable.
2. **App** (`src/c/app/`): state machine, microphone lifecycle, gestures, feedback, settings,
   session statistics, localization.
3. **UI** (`src/c/ui/`): striped-ball screens and the table setup screen. Button hints sit level
   with the physical buttons (DESIGN.md §7.2); layout comes from `layout.c`.
4. **Phone**: Clay settings only; the watch needs no phone connection to measure.

## Code and documentation conventions

- Pebble SDK C style: `prv_` prefix for static functions, descriptive `snake_case` names,
  comments only for non-obvious intent and platform constraints.
- Keep the core free of Pebble SDK code and dynamic allocation in the audio path.
- Use the smallest dependency set; list dependencies and artwork, with licenses, in CREDITS.md
  and the settings About section.
- Update README.md for user-facing setup and use, and DESIGN.md for requirements,
  architecture, behavior and test policy.
- AI tools may help develop the project but are never part of the product runtime or the
  test and release gates.

## SDK Documentation

The full Pebble SDK documentation is available at https://developer.repebble.com.

An index of every page is at https://developer.repebble.com/llms.txt. Use it to discover what's available. Every page also has a Markdown version: append `.md` to any documentation URL to fetch plain Markdown instead of HTML (e.g. `https://developer.repebble.com/guides/events-and-services/buttons.md`). Prefer the `.md` form when reading docs.

Main Categories:
- Tutorials - Step-by-step learning (C watchface tutorial in 5 parts, advanced topics)
- Developer Guides - Comprehensive reference organized by topic

Key Sections:
- App Resources - Images, fonts, vector graphics, 256 resource limit
- User Interfaces - Layer hierarchy, TextLayer, MenuLayer, round vs rectangular displays
- Events & Services - Buttons, accelerometer, compass, health data, background workers
- Communication - Bluetooth AppMessage, PebbleKit JS/Android/iOS integration
- Graphics & Animations - Drawing APIs, property animations, vector graphics
- Debugging - App logs, GDB, common errors and solutions
- Best Practices - Multi-platform support, battery conservation, modular architecture
- Design & Interaction - Glance-first design, one-click actions, platform guidelines
- App Store Publishing - Submission requirements, assets, analytics

Key Entry Points:
- https://developer.repebble.com/tutorials/watchface-tutorial/part1 - C development start
- https://developer.repebble.com/guides/events-and-services/buttons - Button handling
- https://developer.repebble.com/guides/user-interfaces/layers - UI foundations

## Development Best Practices

- Whenever making changes, run `pebble screenshot --scale 6 --no-open screenshot.png` and view the screenshot to make sure it's what the user requested. If not, make more changes until it does what it's supposed to.

## Emulator Button Control

Control emulator buttons programmatically with `pebble emu-button`:

```bash
# Click a button (press and release)
pebble emu-button click select

# Long press (e.g., 2 seconds to exit app)
pebble emu-button click back --duration 2000

# Repeat clicks (e.g., scroll down 5 times)
pebble emu-button click down --repeat 5

# Faster repeat interval
pebble emu-button click up --repeat 3 --interval 100
```

**Actions:**
- `click` - Press then release (use `--duration` for long press)
- `push` - Hold button down (use `release` to let go)
- `release` - Release all buttons

**Buttons:** `back`, `up`, `select`, `down`

**Best Practices:**
- Use `click` for normal navigation and selection
- Use `click --duration 2000` for long press (e.g., back button to exit)
- Use `--repeat` to scroll through menus instead of multiple commands
- After making UI changes, take a screenshot to verify the result

## AI Interaction Guidelines

- When given an image of a watchface to replicate, describe the target watchface in precise detail. Note every visual element present, as well as size, alignment, font weight, spacing, and location.

## AI Code Review Guidelines

- Once you think you've fulfilled the user's request, ask yourself if you see any issues with the current screenshot, and if there are any differences between the screenshot and the reference image or the user's description. If so, fix them.

## Efficient Emulator Testing

- Reuse the preinstalled Pebble CLI and SDK. Check `command -v pebble` and `pebble sdk list` before installing anything.
- Reuse a running emulator. Starting another model can stop an existing emulator; on a shared machine check for running `qemu-pebble` processes first. Do not reset or delete emulator state without approval.
- In headless environments pass `--vnc` and the same `--emulator <platform>` to every install, screenshot, logs, button and `emu-*` command.
- Capture one screenshot per materially different UI state on emery, flint and gabbro, and inspect it. Keep logs off unless needed; bound log streams with `timeout`.
- The project skill `.agents/skills/pebble-local-testing/` has the detailed procedures.