## 14. Verification, Infrastructure and Release

### 14.1 Tests (INF-3)

| Level | Tooling | Scope | Status |
|---|---|---|---|
| Host unit (C) | `make -C test/host`; gcc, no SDK | Detector on synthetic signals (impulse pairs, noise, clipping, discontinuities, re-triggers, calibration); geometry against §6.4; units, rounding, 99 cap; goal bands; ball sequence | Implemented |
| Audio regression | `make -C test/host corpus` | Detection rate, onset error and reading on labeled WAVs: 15 synthetic fixtures and the 6 recordings in `test/audio/recordings` (`LABELS=` for others) | Implemented |
| Phone side | `node test/pkjs/settings.test.js`; `python3 test/pkjs/clay_selftest.py` | SETTINGS conversion and validation (including `VIBRATE`); the Vibrate toggle on the page; goal unit conversion and order on the Clay page | Implemented |
| Emulator sanity | `python3 test/emulator/run.py`; `--release-smoke` | Launch; Up opens Stats and Back returns; Up while listening stops listening and resumes after Back; Select arms and cancels; Calibrating to Ready; synthetic breaks show the expected speed; Keep, Miscue, Back Discard and auto-keep return to Standby; result flick keeps and re-arms; 5–40 mph limits; Table opens unchanged, holds reverse axes or select previous size, arrows swap sides, cue ball touches the head rail, edits survive relaunch; wrist flick; one vibration of the right kind for each start and stop path (Select, flick, Back, setup open and close, result re-arm, valid break, permission denied and revoked), none for focus loss, ignored flicks, out-of-range speeds and leaving from Standby; capture starts only after the start pulse and guard delay; Select during the delay cancels the start; two flicks inside the debounce window toggle once; permission denied and revoked; Back stops listening or exits Standby/Error; screenshot colors on all platforms; release build launch and arm | Implemented |
| Emulator comprehensive | `run.py --tier comprehensive` | Plus Stats timeout and trend plot, goals and solid balls, km/h, every table size at the default and two corner positions, focus loss, flick off, Vibrate off (no pulses, immediate capture, backlight on). Auto-standby's short pulse is not covered: the timeout is 60 s and is not shortened for tests | Implemented |
| Store screenshots | `python3 test/emulator/store_screenshots.py` | Five screens per platform (two results, Ready, Stats, Table) from a fixed state | Implemented |
| Layout review | `python3 test/emulator/layout_review.py [--guides]`; Pillow | Every ball screen per platform, placed in the watch bezel art with the button centers marked (§7.2); reviewed by eye, not a gate | Implemented |

- **Audio sources.** Synthetic WAV fixtures from a committed generator with fixed seeds;
  Creative Commons break recordings as references, credited in CREDITS.md; and, once a prototype
  exists, real breaks recorded by the developer on a physical table.
- **Recordings** are made with a separate recorder, never by the app, with the consent of
  everyone audible, and stored with their license. Whether they are committed is decided with E-1.
- The emulator suites drive the debug build, whose screens equal release, through buttons,
  `emu-tap`, `emu-mic`, `emu-permission`, AppMessage and the REPL, and check its log and
  screenshot colors. Emulator frame timing jitters more than hardware, so a break that reads
  "--" is replayed once.
- The emulator reads the drop fixture as a valid break, so the double pulse for "--" and the Retry re-arm are not covered there. The emulator cannot feel or hear the motor. The vibration tests check the software path (log
  order and kind) only, not pickup by the microphone (E-13).
- No AI tool is part of any test, gate or runtime path.

### 14.2 Physical verification (BAS-4)

Accuracy figures require this protocol on hardware:
1. A reference interval from an independent method: high-speed video (≥ 240 fps) of the cue ball
   crossing marked lines, or two microphones at the cue ball and the rack.
2. Each table size, representative positions, the watch on the shooter, and at least three
   players across the speed range.
3. Records of the watch reading, the reference, the room, the cloth, and firmware and app
   versions.
4. A published summary of mean error, spread, and detection and false-trigger rates.

### 14.3 GitHub workflows (INF-1, INF-2)

| Workflow | Trigger | Jobs | Status |
|---|---|---|---|
| `build.yml` | Pull request, push, `v*` tag, manual | Build release and debug; verify package identities and the microphone permission; host and phone-side tests; emulator sanity and release smoke per platform; a stable `sanity` gate | Implemented |
| `build.yml`, tags | `v*` tag | GitHub release; comprehensive emulator tests per platform; release gate; store screenshots per platform; App Store publication through OIDC (`vars.APPSTORE_APP_ID`, environment "Pebble Appstore"), with a manual-publishing issue on failure | Implemented, not yet run in CI |
| `copilot-setup-steps.yml` | Manual, or on change | Provision the SDK for cloud agents | Implemented |

Manual runs (`workflow_dispatch`) are a test tool. The inputs are `sanity` (default on), `comprehensive` (default off) and `platforms` (comma or space separated, empty or `all` for every `targetPlatforms` entry); `tools/ci_matrix.py` turns them and the event into the job matrices, and `test/tools/test_ci_matrix.py` tests it. A manual run never reaches `release`, `store-screenshots` or `publish`. When sanity is off or platforms are narrowed, the summary job reports as `sanity (partial)`, so it cannot satisfy the required `sanity` check. Manual runs use their own concurrency group (the run ID is appended), so several can run side by side.

Workflows pin pebble-tool 5.2.0 and SDK 4.44 through `tools/setup_env.sh`, which `.github/actions/setup-pebble` runs.

### 14.4 Build variants (INF-4)

```bash
pebble build                    # release: build/break-speed.pbw
pebble build -- --mode=debug    # debug:   build/break-speed-debug.pbw
```

| Aspect | Release | Debug |
|---|---|---|
| UUID | From `package.json` | `ca45738d-d925-4a21-926a-4f23dd10ba4d` (in `wscript`) |
| Display name | Pool Break Speed | Pool Break Speed Debug |
| Define | — | `BREAKSPEED_DEBUG=1` |
| Optimization | SDK default (`-Os`) | `-Og -g` |
| Logging | Errors | All levels, never audio samples |
| Distribution | Published | Local only |

No separate store-capture mode is needed: store screenshots use the debug build, whose screens
equal release, with a fixed clock and default settings (§14.3). The result screenshots show
synthetic 12 and 17 MPH breaks, with goals unset. The Stats screen shows those two kept breaks.

### 14.5 Documentation (INF-6)

- `README.md`: overview, permission setup, use, privacy, accuracy and observer notes.
- `DESIGN.md` and `docs/design/`: this design, an index plus one file per section (a `NN_00-…` index for the larger sections), kept as an as-built record.
- `CREDITS.md`, `LICENSE`: attribution and license.
- `AGENTS.md`, `.agents/skills/`: procedures for AI-assisted development: local testing and
  debugging, emulator management, detector tuning and calibration, the Clay page, artwork,
  design refinement and version bumps.
- `docs/historical/`: superseded documents.
