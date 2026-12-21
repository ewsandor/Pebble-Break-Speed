---
name: emulator-management
description: Start, reuse, drive and stop the Pebble SDK emulators for Break Speed; logs, permissions, microphone audio, settings messages, time, taps, notifications and screenshots.
---

# Emulator management

Applies to any machine set up with `tools/setup_env.sh` (it pins the pebble-tool and SDK versions). Pass `--emulator <platform> --vnc`
to every command: `--vnc` works with and without a desktop, and the platform must match the
emulator you mean. Targets are emery, flint and gabbro (`package.json`).

## Lifecycle

- **Reuse before starting.** `pgrep -af qemu-pebble` lists running emulators (look for
  `machine pebble-<platform>`). Any `pebble` command with `--emulator P` starts P if needed;
  the first boot takes about 30 s.
- **Shared machines.** Starting a platform can stop another user's emulator. Ask before
  `pebble kill` or `pebble wipe` (which wipes every platform). The test runners leave
  emulators running with `--keep`, and stop them otherwise.
- **Stop a log stream** by PID, never by name: `pgrep -f "pebble install --emulator"` then
  `kill <pid> ...`. Leaving streams open slows later commands.
- **Flash state** (persisted settings and table setup) survives reinstalls. Settings can be
  reset by message (below); the table by the setup buttons. Resetting flash
  (`~/.local/share/pebble-sdk/4.44/<platform>/qemu_spi_flash.bin`) needs the emulator stopped,
  a backup, and approval on a shared machine.

## Install and logs

```sh
pebble build -- --mode=debug
# Install and stream logs to a file in the background; bound it with timeout.
(timeout 900 pebble install --emulator emery --vnc build/break-speed-debug.pbw --logs \
  > /tmp/bs-emery.log 2>&1 &)
grep -v "PHONESIM\|N/A%" /tmp/bs-emery.log | tail
```

The debug build logs every state change and event, never audio (MEA-2). Useful lines:
`table size=S h=H v=V` (launch), `state <State>`, `capture start <result>, window <lo>-<hi>
samples`, `result speed N` / `result -- 0`, `kept`, `miscue`, `auto keep`,
`setup opened size=S h=H v=V` (no edit), `setup size=S h=H v=V`, `table saved`,
`review closed standby|rearm`, `setup horizontal|vertical direction=1|-1`, `settings units=...`, `focus 0|1`,
`capture stopped, reason R` (0 focus lost, 1 interrupted, 2 permission revoked),
`microphone start failed: N` (6 = permission denied). The release build logs errors only.

## Driving the app

```sh
E="--emulator emery --vnc"
pebble emu-button $E click select                        # Begin / Cancel listening
pebble emu-button $E click down                          # Table: opens setup unchanged
pebble emu-button $E click select --duration 1000        # in setup: flip horizontal direction only
pebble emu-tap $E --direction x+                         # wrist flick (SDK shake event)
pebble emu-mic $E --file build/host-tests/audio/clean-8ft-25mph.wav   # a synthetic break
pebble emu-permission $E WatchMicrophone --deny          # or --grant, --reset
pebble emu-set-time $E 21:34:00
pebble emu-time-format $E --format 12h
```

- **Settings** go through AppMessage with numeric keys, read from the PBW:
  `unzip -p build/break-speed-debug.pbw appinfo.json | python3 -c "import json,sys; print(json.load(sys.stdin)['appKeys'])"`,
  then `pebble send-app-message $E --app-uuid <uuid> --int 10001=25 10002=18 10003=12`.
  The debug UUID is in `wscript`.
- **Settings page**: `pebble emu-app-config $E` opens the real Clay page; for offline review
  use the clay-settings skill.
- **Focus loss**: send a notification through the REPL, then dismiss it with Back:
  `printf '%s\n' "from libpebble2.services.notifications import Notifications" "Notifications(pebble).send_notification('Test', 'Focus loss')" | pebble repl $E`
- **Fixtures** come from `make -C test/host fixtures` (in `build/host-tests/audio/`) or
  `python3 test/audio/generate.py --out DIR --single SIZE HPOS VPOS MPH` for any table setup.
  The table setup in the app must match the fixture's geometry.
  Horizontal indices are 0–16 (center 8); vertical indices are 0–8 (head string 0).
  Ordinary Keep, Miscue, Discard and auto-keep return to Standby. Arm before the next fixture,
  or use a result-screen tap to keep and re-arm. Setup edits are saved immediately.
  Back discards a result; in Ready it stops listening, and in Standby/Error it exits.
  Up on status screens opens Stats (Back closes it; it times out after 10 s). Setup arrows move with the cue ball.

## Test runners

```sh
python3 test/emulator/run.py [--platform P] [--tier sanity|comprehensive] [--no-build] [--keep]
python3 test/emulator/run.py --release-smoke [--platform P]
python3 test/emulator/store_screenshots.py [--platform P] [--no-build] [--keep]
```

Screenshots and logs go to `build/emulator-tests/<platform>/` (`app.log`, `commands.log`). Add
a case with the `@case(name, tiers=...)` decorator in `Suite.run`; wait on log lines with
`e.wait(pattern)` and check colors with `e.check_ball(path, stripe, background)`.

## Screenshots and visual review

```sh
pebble screenshot $E --scale 2 --no-open /tmp/bs-emery.png
```

- Wait about 4.5 s after the microphone starts for the Listening bar to shrink.
- Feedback screens last 1 s, less than `pebble screenshot` takes to start: start the button in
  the background and the screenshot about 0.6 s later,
  `pebble emu-button $E click down & sleep 0.6; pebble screenshot ...`
  (`press_and_shot` in `test/emulator/layout_review.py`).
- To judge hint positions against the buttons, place shots in the watch bezel:
  `python3 tools/bezel_preview.py --platform P --guides a.png -o sheet.png` (ui-layout-review
  skill).
- Check emery, flint (black and white, small) and gabbro (round) for every layout change.
  To compare many screens, paste them side by side (Pillow) and view one image.
- Screenshots include the emulator's display color correction: orange looks salmon and yellow
  pale on emery and gabbro (DESIGN.md §7.9). `PALETTE` in `test/emulator/run.py` holds the
  rendered values.

## Quirks found so far

- Every command fails with `Connection refused`: see "Fresh machine or cloud container" in the
  pebble-local-testing skill (no IPv6, or a stale `/tmp/pb-emulator.json`).

- Button presses during a window push animation can be lost; press once, wait for the log,
  then repeat (`Emulator.set_table` in `test/emulator/run.py`).
- `emu-set-time` fires pending app timers, which closes table setup early.
- In the emulator, `time_ms()` seconds and milliseconds are not in step, and audio frame
  timing jitters by 40–70 ms. The frame guard tolerates the first; the second occasionally
  turns a break into "--", so the runner retries a break once.
- The microphone capture service holds about 644 B of the app heap until exit ("Still
  allocated" in the exit log). It is not an app leak.
