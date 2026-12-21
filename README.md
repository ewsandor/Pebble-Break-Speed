# Pool Break Speed

A Pebble watchapp that estimates the cue ball speed of a pool break. While listening, the
watch microphone times the interval between the cue striking the cue ball and the cue ball
striking the rack. The app combines that interval with the table size and cue ball position
you choose to show the speed in MPH or km/h.

> **Status: implemented and emulator-tested; detection is not yet tuned on real tables**
> ([DESIGN.md](DESIGN.md)). Break Speed is a training aid, not a measuring instrument; no
> accuracy figure is published until it has been verified on real tables.

## Supported watches

| Watch | Platform | Support |
|---|---|---|
| Pebble Time 2 | emery | Full |
| Pebble Round 2 | gabbro | Full |
| Pebble 2 Duo | flint | Full (some labels abbreviated) |

Older watches (Pebble, Pebble Time, Pebble Time Round, Pebble 2) do not provide the
microphone interface the app needs. Firmware 4.44.3 or later is required.

## Interface mockups

| Ready | Break result | Table setup |
|---|---|---|
| ![Ready](docs/design/mockups/emery-status.png) | ![Break](docs/design/mockups/emery-break.png) | ![Table](docs/design/mockups/emery-table.png) |

More screens for every platform are in [DESIGN.md §7.9](docs/design/07_09-mockups.md).

## Setup

1. Install Pool Break Speed from the Pebble app store.
2. In the Pebble mobile app, open Pool Break Speed's page and **allow the microphone**. An
   automatic permission setting is not sufficient; the permission must be allowed for the app.
3. Optionally open the app's settings to choose units, speed goals, the wrist flick,
   vibration and the auto-keep time.

## Use

| Button | Ready / Standby screen | Break result | Table setup |
|---|---|---|---|
| Up | Stats: open session statistics (stops listening) | Reserved | Next size (hold: previous) |
| Select | Begin / Cancel listening | Keep; Retry with "--" (listen again) | Move left–right (hold: reverse direction) |
| Down | Table: open setup | Miscue | Move toward/away from head rail (hold: reverse direction) |
| Back | Stop listening; otherwise exit | Discard and return | Return |

The Stats page shows the session average, high and low, and (from 5 kept breaks) a trend plot
with one bar per kept break and a red X per miscue. It closes with Back or after 10 s without a
button press; stopping a listen to view it re-arms through calibration afterwards.

Start listening by flicking your wrist or pressing Select. Place the cue ball on the position
shown, then break. The result appears with a long vibration (a double one for "--"); press Select to keep it or Down
to mark a miscue, or Back to discard an incidental detection without changing any counts.
Ordinary result exits return to Standby for reracking. A wrist flick on the result keeps it
and starts listening again through calibration. Kept breaks form the session average, high
and low; miscues are counted separately. The app stops listening after a minute without a break.

The watch vibrates whenever listening changes, so you can tell without looking: a long
buzz when listening starts (and for a valid break), a short buzz when it stops, and a double
buzz for an error or a "--" result. A stop caused by an incoming notification or call does not
buzz. After the long buzz, calibration begins a moment later so the motor is not heard. Turn
this off with the Vibrate option in settings; the backlight still turns on for a break.

Opening table setup does not change it. Horizontal placement has 17 positions and vertical
placement has 9, with matching physical step sizes. Hold Select or Down to flip its direction
without moving; arrows move to the corresponding side of the cue ball and show the direction
used by subsequent short presses.
The last vertical position touches the head rail. Directions are
remembered during the launch. Table size and placement are saved after each change and retained
across launches, including when upgrading from the coarser horizontal grid.

Wear the watch yourself while breaking. The app corrects for where the shooter's watch hears
the two impacts; a watch worn by an observer reads high, by up to about 2 mph at 25 mph when
standing behind the rack.

Each result looks like the pool ball with its number: 1–8 solid, 9–15 striped, repeating
from 16. Optional speed goals in the settings recolor the result green for excellent, yellow for
fair and maroon for poor.

## Privacy

Audio is analyzed on the watch as it is heard. It is never recorded, stored or sent to the
phone or the internet.

## Building

Run `tools/setup_env.sh` first to install pebble-tool, the Pebble SDK and the npm
dependencies; the versions are pinned in that script.

```sh
pebble build                     # release: build/break-speed.pbw
pebble build -- --mode=debug     # debug, separate app ID: build/break-speed-debug.pbw
pebble install --emulator emery
```

Tests ([DESIGN.md §14.1](docs/design/14-verification-infrastructure-and-release.md)) need gcc, Python 3 and Node.js; the
emulator suites also need the Pebble SDK, the Clay page check needs Chromium or Chrome, and the
layout review needs Pillow.

```sh
tools/setup_env.sh                      # pebble-tool, SDK and npm ci (Clay, for the settings page)
make -C test/host                       # core unit tests
make -C test/host corpus                # audio regression on synthetic breaks
node test/pkjs/settings.test.js         # phone-side settings
python3 test/pkjs/clay_selftest.py      # settings page behavior
python3 test/emulator/run.py            # emulator sanity on emery, flint and gabbro
python3 test/emulator/run.py --tier comprehensive
python3 test/emulator/store_screenshots.py
python3 test/emulator/layout_review.py  # every ball screen, placed in the watch bezel
```

Icons are generated from `resources/source/` with `tools/build_artwork.sh` (Inkscape).

### Manual CI runs

A manual run of the Build workflow (`workflow_dispatch`) is a test tool. Its inputs are
`sanity` (default on), `comprehensive` (default off) and `platforms` (for example `gabbro` or
`emery,flint`; empty or `all` means every target platform). A manual run never releases,
captures store screenshots or publishes. If sanity is off or the platforms are narrowed, the
summary job reports as `sanity (partial)`, so it cannot satisfy the required `sanity` check.
Each manual run has its own concurrency group, so several can run side by side. See
[DESIGN.md §14.3](docs/design/14-verification-infrastructure-and-release.md).

```sh
gh api -X POST repos/ewsandor/Pebble-Break-Speed/actions/workflows/build.yml/dispatches \
  -f ref=<branch> -f 'inputs[comprehensive]=true' -f 'inputs[platforms]=gabbro'
```

CI also runs the tool tests: `python3 -m unittest discover -s test/tools -v`.

### Quick start for coding agents and sandboxes

- GitHub Copilot runs `.github/workflows/copilot-setup-steps.yml` automatically,
  which calls `tools/setup_env.sh`.
- Any other sandbox: run `tools/setup_env.sh` in its setup step.
- A sandbox with a network allowlist needs `sdk.repebble.com` and
  `dash.repebble.com` (SDK download), `api.ipify.org` (emulator phone
  simulator) and `developer.repebble.com` (SDK docs), plus the npm and PyPI
  registries. No repository script fetches from other hosts.
- Claude Code cloud environments: set the environment's setup script to run the
  repository script. It starts in the directory that holds the checkouts, so use
  `for d in */; do if [ -x "$d/tools/setup_env.sh" ]; then "$d/tools/setup_env.sh" || echo "setup failed in $d"; fi; done; true`.
- Personal agent preferences belong in each person's own environment or user
  configuration, not in this repository.

#### IPv4-only containers

Some sandboxes have no IPv6. There, `pebble install` and the emulator suites fail
with `[Errno 111] Connection refused` because the emulator's phone simulator asks
gevent for an IPv6 wildcard listener. `tools/setup_env.sh` detects this and
installs a small shim into pebble-tool's Python environment (run `pebble kill`
afterwards if an emulator is already running). Reinstalling pebble-tool removes
the shim; rerun the script to restore it.

## License

MIT, © Edward Sandor. See [LICENSE](LICENSE) and [CREDITS.md](CREDITS.md).
