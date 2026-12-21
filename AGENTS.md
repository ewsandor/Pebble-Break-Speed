# Break Speed: agent instructions

These instructions are for any coding agent (Claude Code, GitHub Copilot,
Cursor, ...) in any environment: a local machine, CI or a cloud sandbox.

Break Speed is a Pebble watchapp (C, Pebble SDK) that estimates a pool break's cue
ball speed by timing two impact sounds with the watch microphone. A PebbleKit JS
component hosts the Clay settings page; the watch needs no phone to measure.

**Status:** implemented and emulator-tested; detection parameters are provisional until
hardware data exists. [DESIGN.md](DESIGN.md) is the authority. It is an index: each section is
one file in [docs/design/](docs/design/) with the section number in its name (`07_02-layout.md`
is §7.2; `NN_00-…` is a section index). §2 holds the requirements, which supersede
[docs/historical/REQUIREMENTS.md](docs/historical/REQUIREMENTS.md). Read the relevant section
file, not the whole design, before product or architecture changes, and update it when you
change what it describes. Do not invent detection parameters, correction factors or accuracy
claims; parameters still to be measured are listed in DESIGN.md §16. Change requirements
only with the owner's agreement.

## Platforms

Only watches with the local Microphone API (`mic_capture_start()`):
- emery (200×228 color) and gabbro (260×260 round color): primary.
- flint (144×168 black and white): supported with abbreviations.

aplite, basalt, chalk and diorite have no microphone or only dictation. `PBL_MICROPHONE`
is also defined on dictation-only platforms; check
`defined(PBL_MICROPHONE) && !defined(PBL_SDK_FROZEN)` or the start result.

## Source map

- `src/c/main.c`: entry point. `src/c/app/`: state machine, microphone, settings,
  session, strings, logging. `src/c/ui/`: ball and table windows, layout (`layout.c`), colors.
- `src/c/core/`: portable C99 detector, geometry and speed; integer/fixed-point, time
  in samples, no `pebble.h`, no dynamic allocation in the audio path; host-testable.
- `src/pkjs/`: Clay settings page and SETTINGS forwarding. Message keys: UNITS,
  GOAL_EXC, GOAL_FAIR, GOAL_POOR, FLICK, REVIEW_S (DESIGN.md §9.2).
- `test/host` (unit and audio regression), `test/audio` (synthetic fixtures),
  `test/pkjs`, `test/emulator` (suites, store screenshots, layout review), `test/tools`.

## Conventions

- Pebble SDK C style: `prv_` for static functions, `snake_case`; comments only for
  non-obvious intent and platform constraints.
- Never transmit, persist or log raw audio, including in debug builds (DESIGN.md MEA-2).
- Smallest dependency set; list dependencies and artwork, with licenses, in CREDITS.md
  and the settings About section.
- Update README.md for user-facing setup and use, and DESIGN.md for requirements,
  architecture, behavior and test policy. Keep tests deterministic (DESIGN.md §14.1).
- AI tools may help develop the project but are never part of the product runtime or
  the test and release gates.

## Toolchain

The pebble-tool and SDK versions are pinned in `tools/setup_env.sh`. Run it to
install or repair the toolchain (pebble-tool, SDK, IPv4 shim for IPv6-less
containers, `npm ci`); CI and Copilot run it via `.github/actions/setup-pebble`.
Check for an existing install first (`command -v pebble`, `pebble sdk list`).

## Verify every change

A successful build is not enough: build, run it, look at it and read the logs. Do not
claim tests passed unless they ran.

```bash
make -C test/host && make -C test/host corpus     # core unit tests, audio regression
node test/pkjs/settings.test.js                   # phone-side SETTINGS conversion
python3 test/pkjs/clay_selftest.py                # Clay page (needs Chromium/Chrome)
python3 -m unittest discover -s test/tools        # CI job selection
pebble build                                      # release; debug: pebble build -- --mode=debug
python3 test/emulator/run.py --platform emery     # sanity tier, one platform
python3 test/emulator/layout_review.py --platform emery   # every ball screen in the bezel
pebble screenshot --emulator emery --vnc --scale 1 --no-open shot.png
```

- Pass `--vnc` and the same `--emulator <platform>` to every emulator command when headless.
- Locally: host checks, and for UI or state changes the sanity tier and a screenshot
  check on the platforms the change touches (emery, flint, gabbro each need a look).
  Compare each screenshot with what was asked, and fix differences before you stop.
- CI runs the full sanity tier and release smoke on all three platforms on every PR (the
  required `sanity` check); let it, rather than repeating it locally. A manual dispatch is
  also a test tool: it can run the comprehensive tier or narrow platforms on any pushed
  branch, and repeated dispatches give reliability runs (the `pebble-local-testing` skill
  has the inputs).
- Keep `pebble logs` or `--logs` open only while you need the output. On a real
  watch, an open log stream keeps Bluetooth on and drains the batteries.

### Microphone in the emulator

```bash
make -C test/host fixtures                        # build/host-tests/audio/
pebble emu-mic --emulator emery --vnc --file build/host-tests/audio/clean-8ft-25mph.wav
pebble emu-permission --emulator emery --vnc WatchMicrophone --deny     # --grant / --reset
```

- The OS Listening indicator covers the bottom of the screen while the mic is on (emery
  38 px, flint 30 px, gabbro dome ~36 px). On rect displays it shrinks to a corner square at
  the bottom left after 3 s; wait about 4 s before a screenshot. Only the right-aligned Down
  hint may sit in that band; nothing goes under the corner square or the dome.
  Button hints sit level with the physical buttons (DESIGN.md §7.2).
- Emulator audio tests check the software path only. They are not acoustic or accuracy
  evidence (DESIGN.md §14.2).

## Project skills

Step-by-step procedures are in `.agents/skills/<name>/SKILL.md` (also reachable as
`.claude/skills`, where Claude Code loads them as skills); any other agent can read
them as plain Markdown.

| Skill | For |
|---|---|
| `pebble-local-testing` | Setup, builds, every test suite, local vs CI runs, debugging, size checks, physical watch |
| `emulator-management` | Emulator lifecycle, logs, driving the app, screenshots, quirks |
| `detector-tuning` | Calibration and tuning of the detector and frame guard, fixtures, recordings |
| `clay-settings` | Settings page and SETTINGS keys, offline preview and self-test |
| `ui-layout-review` | Ball-screen layout, hints aligned with the buttons, bezel screenshots, before/after for PRs |
| `artwork-assets` | Icons, resources, store assets, credits |
| `design-refinement` | Recording decisions and measurements in DESIGN.md, Mermaid checks, doc consistency |
| `version-bump` | Version updates and the release flow |

## SDK documentation

https://developer.repebble.com has the SDK guides and API reference. The index
is https://developer.repebble.com/llms.txt. Add `.md` to any page URL for
Markdown, for example https://developer.repebble.com/guides/events-and-services/buttons.md.
