---
name: pebble-local-testing
description: Build, debug, and install Pebble Break Speed in the SDK emulator or on a watch, including microphone input and permission checks.
---

# Pebble building and testing

Applies to any Linux or macOS machine with pebble-tool 5.3.0 and SDK 4.44
(`pebble --version`, `pebble sdk list`). Do not reinstall the SDK or use `sudo`
unless a required tool is actually missing.

## Builds

- `pebble build` builds the release PBW (`build/pebble-break-speed.pbw`) for
  emery, flint and gabbro.
- `pebble build -- --mode=debug` builds `build/break-speed-debug.pbw`, an
  unoptimized app with its own UUID ("Break Speed Debug"). Never publish it.
- Builds of different modes overwrite `build/`; copy a PBW elsewhere first if
  both are needed.
- No host or emulator test suite exists yet (DESIGN.md §14). Do not report tests
  as passed until they exist and have been run.

## Emulator

Reuse the running emulator where possible. Starting an emulator for a different
model can stop an existing one; on a shared machine, check for running
`qemu-pebble` processes first and do not disrupt someone else's session. In headless environments pass `--vnc` to every emulator
command, and pass the same `--emulator <platform>` to install, screenshot, logs
and button commands.

```sh
pebble install --emulator emery --vnc build/break-speed-debug.pbw
pebble screenshot --emulator emery --vnc --scale 6 --no-open /tmp/break-speed-emery.png
pebble emu-button --emulator emery --vnc click select
pebble emu-button --emulator emery --vnc click select --duration 1000   # long press
```

Check emery, flint and gabbro for layout changes. The round gabbro display and
the small flint display need their own screenshots.

### Microphone

The emulator grants `WatchMicrophone` to every app that declares it with
manifest v2. Feed audio while the app is listening:

```sh
pebble emu-mic --emulator emery --vnc --file test/audio/<fixture>.wav
pebble emu-mic --emulator emery --vnc --noise
pebble emu-permission --emulator emery --vnc WatchMicrophone --deny    # refusal / revocation
pebble emu-permission --emulator emery --vnc WatchMicrophone --reset
```

- The OS Listening indicator reserves the bottom of the screen: 38 px on emery,
  30 px on flint, and a dome of about 36 px on gabbro. It shrinks to a corner
  square after 3 s on rectangular models, so wait at least 4 s before a
  screenshot.
- `emu-mic` is paced to real time and the firmware buffers at most 250 ms.
  Emulator timing checks the software path only. It is not an acoustic or
  accuracy test; accuracy needs the physical protocol in DESIGN.md §14.2.
- Never commit recordings of real people or rooms. Test audio must be synthetic
  or recorded under the recording policy in DESIGN.md §14.1.

### Logs

`pebble logs --emulator <platform> --vnc` streams until stopped. Run it only
while needed, with a timeout, for example
`timeout 60 pebble logs --emulator emery --vnc`.

If an install fails with a PutBytes NACK before transfer, test an independent
app first. Resetting emulator flash (on Linux,
`~/.local/share/pebble-sdk/4.44/<platform>/qemu_spi_flash.bin`) can fix it, but
stop that emulator and back the file up first, and obtain approval on a shared
machine. Avoid `pebble wipe`, which affects every platform.

## Physical watch

```sh
pebble install --cloudpebble build/break-speed-debug.pbw
```

Allow the microphone on the app's page in the Pebble mobile app: an automatic
permission policy does not authorize local capture. Use `pebble logs
--cloudpebble` only briefly. An open log connection keeps Bluetooth active and
drains the watch and phone, and it can affect power measurements.
