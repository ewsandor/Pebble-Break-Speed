---
name: pebble-local-testing
description: Build, test and debug Pebble Break Speed locally: release and debug builds, host unit and audio tests, phone-side tests, emulator suites, crash and size analysis, local vs CI runs (manual CI dispatch inputs), and a physical watch.
---

# Building, testing and debugging

Applies to any Linux or macOS machine with pebble-tool and the SDK installed (`pebble --version`,
`pebble sdk list`), gcc, Python 3 and Node.js. The pebble-tool and SDK versions are pinned in
`tools/setup_env.sh`. Do not reinstall the SDK or use `sudo` unless a required tool is actually
missing. `npm ci` (Clay) is run by the setup script.

## Fresh machine or cloud container

Check first: `command -v pebble`, `pebble sdk list`, `pgrep -af qemu-pebble`. If missing, run the
one setup command (CI and Copilot run it too, via `.github/actions/setup-pebble/action.yml`):

```sh
tools/setup_env.sh    # pebble-tool, SDK, IPv4 shim if needed, npm ci; idempotent
```

- The SDK and toolchain download from `sdk.repebble.com` (list from `dash.repebble.com`). A
  proxy refusal (`403 Forbidden`, "no rule or network setting allows this host") means the
  environment's network policy must allow those hosts; docs are on `developer.repebble.com`.
- Emulator libraries on Debian/Ubuntu: `libsdl2-2.0-0 libglib2.0-0t64 libpixman-1-0 zlib1g
  libsndio7.0 libpng16-16t64`; `ldd $(command -v qemu-pebble) | grep "not found"` lists gaps.
- **No IPv6** (no `/proc/net/tcp6`): every emulator command ends in `[Errno 111] Connection
  refused`, and `-vv` shows `OSError: [Errno 97] Address family not supported` from pypkjs,
  whose server binds `("", port)`, which gevent treats as IPv6. `tools/setup_env.sh` installs an
  IPv4 shim when IPv6 is missing: rerun it, then `pebble kill`. Reinstalling pebble-tool removes
  the shim, so rerun the script after that too.
- **Stale emulator state**: after a killed run, `/tmp/pb-emulator.json` can name a defunct QEMU
  ("QEMU is already running" then `Connection refused`). Run `pebble kill`, stop any leftover
  `websockify` by PID, and remove `/tmp/pb-emulator.json` (ask first on a shared machine).
- The first boot of each platform takes 30–60 s; a later `pebble install` reuses it.

## Builds

```sh
pebble build                    # release: build/break-speed.pbw
pebble build -- --mode=debug    # debug:   build/break-speed-debug.pbw ("Pool Break Speed Debug")
```

The debug build has its own UUID, `-Og -g`, `BREAKSPEED_DEBUG=1` and logs every level through
`BS_LOG` (`src/c/app/log.h`). Never publish it. Both builds share `build/`; copy a PBW elsewhere
if you need both at once.

## Tests (DESIGN.md §14.1)

Run the smallest set that covers the change; before a PR, the host checks locally and the full emulator sanity tier in CI (see "Locally or in CI"):

```sh
make -C test/host                       # core unit tests (gcc, no SDK)
make -C test/host corpus                # audio regression on the synthetic fixtures
node test/pkjs/settings.test.js         # phone-side SETTINGS conversion
python3 test/pkjs/clay_selftest.py      # Clay page custom function (needs Chromium/Chrome)
python3 test/emulator/run.py --platform emery          # emulator sanity, one platform
python3 test/emulator/run.py                           # emulator sanity, every platform
python3 test/emulator/run.py --tier comprehensive      # release-gate tier (about 10 min per platform)
python3 test/emulator/run.py --release-smoke           # release build, by screenshot
```

- Core change (`src/c/core/`): unit tests and corpus first; they run in seconds.
- UI or state change: emulator sanity on emery, flint and gabbro, and look at the screenshots
  in `build/emulator-tests/<platform>/`. Layout changes: the ui-layout-review skill
  (`test/emulator/layout_review.py`, bezel sheets, before/after).
- Do not run `pebble build` while an emulator suite or capture runs: each platform installs
  `build/*.pbw` when it starts, so a rebuild mixes builds. Build a baseline in a
  `git worktree` instead.
- The sanity run takes about 3 min per platform once the emulators have booted, and
  `layout_review.py` about 1 min. In a cloud session, background jobs can stall while no
  command is running: wait in the foreground, bounded, for example
  `timeout 590 tail --pid=<pid> -f /dev/null`, and check `uptime` if a run seems slow.
- Detector change: the detector-tuning skill.
- Settings change: the clay-settings skill.
- Emulator usage, logs and quirks: the emulator-management skill.

Do not report tests as passed unless they ran. Emulator audio checks the software path only;
accuracy needs the physical protocol in DESIGN.md §14.2.

## Locally or in CI

`.github/workflows/build.yml` is both the gate and a test tool:
- Pull requests, merge queues and pushes to `main`: builds, host tests, and the sanity tier
  plus release smoke on emery, flint and gabbro in parallel (the required `sanity` check).
  `v*` tags add the comprehensive tier, the release, store screenshots and publishing.
- Manual runs (`workflow_dispatch`) on any pushed branch run the suites you pick and never
  release, capture store screenshots or publish. `tools/ci_matrix.py` turns the inputs into
  job matrices.

| Run locally | Leave to CI |
|---|---|
| Host, corpus, pkjs and `test/tools` checks; builds; size checks | The full sanity tier on all platforms before merge |
| Sanity and screenshots on the platforms a change touches | Repeated reliability runs: dispatch N times and tally the results |
| Iterating on one platform's comprehensive tier | The comprehensive tier on several platforms: dispatch it |
| Reproducing one failing CI job on that platform | A failure seen only on CI runners |

- Locally the emulators run one platform at a time; CI runs them in parallel. Don't run the
  full sanity tier locally when a push is about to run it in CI, but run the quick local
  subset first so a broken build doesn't cost a CI round.
- A branch without a PR gets no CI run on push; dispatch the workflow, or open the PR.
- Dispatch inputs (all optional): `sanity` (default `true`), `comprehensive` (default
  `false`), `platforms` (empty or `all`: every platform; e.g. `emery,flint`).

  ```sh
  # Comprehensive tier on gabbro only, no sanity:
  gh api -X POST repos/ewsandor/Pebble-Break-Speed/actions/workflows/build.yml/dispatches \
    -f ref=<branch> -f 'inputs[sanity]=false' -f 'inputs[comprehensive]=true' -f 'inputs[platforms]=gabbro'
  # Full sanity tier (the default):
  gh api -X POST repos/ewsandor/Pebble-Break-Speed/actions/workflows/build.yml/dispatches -f ref=<branch>
  ```
- A dispatch with sanity off or platforms narrowed reports its summary job as
  `sanity (partial)`, so it can't satisfy the required `sanity` check.
- Each manual run gets its own concurrency group, so repeated dispatches run side by side.
- Unknown platform names fail the `build` job with the list of valid ones.

Say which tiers and platforms you ran, and where, when reporting results.

## Debugging

- **Logs**: install the debug build with `--logs` into a file (emulator-management skill) and
  read the state and event lines. Never add logging of audio sample values (MEA-2).
- **Crashes**: the log reports the app fault with its PC and LR addresses. Resolve each:
  `~/.local/share/pebble-sdk/SDKs/4.44/toolchain/arm-none-eabi/bin/arm-none-eabi-addr2line -e build/<platform>/pebble-app.elf 0x<pc>`.
  Debug builds give exact lines.
- **Interactive debugging**: `pebble gdb --emulator emery` with the debug build installed and
  running.
- **Size and memory** (E-9): `.../arm-none-eabi-size build/<platform>/pebble-app.elf` for code
  and static data; the exit log line `Heap Usage for App` gives the peak heap. flint (64 KB) is
  the binding platform. Record measurements in DESIGN.md §11.1.
- **Core logic** is easiest to debug on the host: add a case to `test/host/test_core.c` and use
  gdb on `build/host-tests/test_core`.

## Physical watch

```sh
pebble install --cloudpebble build/break-speed-debug.pbw
```

Allow the microphone on the app's page in the Pebble mobile app: an automatic permission policy
does not authorize local capture. Use `pebble logs --cloudpebble` only briefly: an open log
connection keeps Bluetooth active, drains the watch and phone, and affects power measurements.
Hardware runs are how E-2, E-3, E-5, E-8, E-10 and E-11 are closed; record results with the
design-refinement skill.
