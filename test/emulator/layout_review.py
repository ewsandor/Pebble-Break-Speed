#!/usr/bin/env python3
"""Captures every distinct ball screen for a layout review and places them in the watch bezel.

Deterministic, standard library for the capture; Pillow for the bezel sheets
(tools/bezel_preview.py). Drives the debug build with a fixed clock, goals and synthetic breaks.

  python3 test/emulator/layout_review.py [--platform P] [--no-build] [--keep] [--guides]
  python3 test/emulator/layout_review.py --pbw OTHER.pbw --out DIR   # e.g. a baseline build

Writes build/layout-review/<platform>/NN-<state>.png and build/layout-review/<platform>.png,
a bezel sheet of all states. --guides marks the button centers on the sheet.
"""
import argparse
import json
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from run import AUDIO, PBW, ROOT, SIZES, Emulator, Failure, Suite, build  # noqa: E402

CLOCK = "21:34:00"
GOALS = {"UNITS": 0, "GOAL_EXC": 25, "GOAL_FAIR": 18, "GOAL_POOR": 12, "FLICK": 1,
         "REVIEW_S": 0, "VIBRATE": 1}
DEFAULTS = {"UNITS": 0, "GOAL_EXC": 0, "GOAL_FAIR": 0, "GOAL_POOR": 0, "FLICK": 1,
            "REVIEW_S": 15, "VIBRATE": 1}


def capture(emu, out):
    suite = Suite(emu, "sanity")

    def shot(name, settle=0.0):
        time.sleep(settle)
        path = emu.screenshot(name)
        shutil.copy(path, out / path.name)

    def press_and_shot(button, name):
        """Feedback screens last 1 s, less than a screenshot command takes to start, so the
        press runs while the screenshot command is already starting."""
        emu.sync()
        press = subprocess.Popen(emu.args("emu-button", "click", button), cwd=ROOT,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(0.6)
        shot(name)
        press.wait(timeout=30)

    emu.run("emu-permission", "WatchMicrophone", "--grant", "--uuid", emu.uuid)
    emu.settings(**GOALS)  # goals give the long quality labels; auto-keep off
    emu.set_table(1, 8, 0)
    emu.run("emu-set-time", CLOCK)
    shot("standby", settle=0.5)
    emu.sync()
    emu.button("up")
    emu.wait(r"stats opened kept=0")
    shot("stats-empty", settle=0.8)
    emu.button("back")
    emu.wait(r"stats closed")
    emu.sync()
    emu.button("select")
    emu.wait(r"state Calibrating")
    shot("calibrating")  # the full-width Listening banner is still up
    emu.wait(r"state Ready", timeout=10)
    shot("ready", settle=4.5)  # the banner has shrunk to the corner icon
    suite.play_break(AUDIO / "clean-8ft-25mph.wav", 25)
    shot("result-excellent")
    press_and_shot("select", "kept")
    emu.wait(r"review closed standby", timeout=10)
    shot("standby-last", settle=1.0)
    suite.listen()
    suite.play_break(AUDIO / "noisy-8ft-20mph.wav", 20)
    shot("result-average-solid")
    press_and_shot("down", "miscue")
    emu.wait(r"review closed standby", timeout=10)
    emu.sync()
    emu.button("up")  # stops listening, like table setup
    emu.wait(r"stats opened kept=1 miscues=1")
    shot("stats-few", settle=0.8)
    emu.button("back")
    emu.wait(r"stats closed")
    suite.listen()
    # Five kept breaks bring in the trend plot, with the miscue as an X.
    for wav, mph in (("noisy-8ft-20mph.wav", 20), ("hum-8ft-25mph.wav", 25),
                     ("clean-8ft-25mph.wav", 25), ("noisy-8ft-20mph.wav", 20)):
        suite.play_break(AUDIO / wav, mph)
        emu.button("select")
        emu.wait(r"review closed standby", timeout=10)
        suite.listen()
    emu.sync()
    emu.button("up")
    emu.wait(r"stats opened kept=5 miscues=1")
    shot("stats-plot", settle=0.8)
    emu.button("back")
    emu.wait(r"stats closed")
    emu.wait(r"state Ready", timeout=10)
    # "--" needs a dropped frame, which the emulator produces only by chance: best effort.
    # Ready here: Stats re-armed on closing.
    for attempt in range(3):
        emu.sync()
        emu.mic(AUDIO / "drop-8ft-25mph.wav")
        indeterminate = emu.wait(r"result (speed|--) (\d+)").group(1) == "--"
        if indeterminate:
            shot("result-none")
        emu.sync()
        emu.button("back")
        emu.wait(r"review closed standby", timeout=10)
        suite.listen()
        if indeterminate:
            break
    else:
        print(f"{emu.platform}: no indeterminate result in 3 tries; result-none not captured")
    emu.sync()
    emu.run("emu-permission", "WatchMicrophone", "--deny", "--uuid", emu.uuid)
    emu.wait(r"state Error")
    shot("error", settle=0.5)
    emu.run("emu-permission", "WatchMicrophone", "--grant", "--uuid", emu.uuid)
    emu.settings(**DEFAULTS)


def main():
    project = json.loads((ROOT / "package.json").read_text())
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--platform", action="append", choices=sorted(SIZES))
    parser.add_argument("--no-build", action="store_true")
    parser.add_argument("--keep", action="store_true", help="leave the emulators running")
    parser.add_argument("--guides", action="store_true", help="mark the button centers")
    parser.add_argument("--pbw", type=Path, default=PBW, help="debug PBW to capture")
    parser.add_argument("--out", type=Path, default=ROOT / "build/layout-review")
    args = parser.parse_args()
    build(args.no_build or args.pbw != PBW)
    with zipfile.ZipFile(args.pbw) as pbw:
        info = json.loads(pbw.read("appinfo.json"))
    failures = 0
    for platform in args.platform or project["pebble"]["targetPlatforms"]:
        out = args.out / platform
        work = args.out / "work" / platform
        for d in (out, work):
            shutil.rmtree(d, ignore_errors=True)
            d.mkdir(parents=True)
        emu = Emulator(platform, work, info["appKeys"], info["uuid"])
        try:
            emu.run("emu-set-time", CLOCK)
            emu.start(args.pbw)
            capture(emu, out)
            shots = sorted(out.glob("*.png"))
            sheet = args.out / f"{platform}.png"
            cmd = [sys.executable, str(ROOT / "tools/bezel_preview.py"), "--platform", platform,
                   "-o", str(sheet), *map(str, shots)]
            subprocess.run(cmd + (["--guides"] if args.guides else []), check=True)
            print(f"{platform}: {len(shots)} screenshots in {out}; sheet {sheet}")
        except Failure as error:
            print(f"{platform}: FAIL {error}")
            failures += 1
        finally:
            emu.stop()
            if not args.keep:
                subprocess.run(["pebble", "kill"], cwd=ROOT, stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
