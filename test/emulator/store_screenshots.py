#!/usr/bin/env python3
"""Store screenshots for every target platform from a fixed app state (INF-2, DESIGN.md §14.3).

Uses the debug build, whose screens are identical to release and whose log drives the steps,
a fixed clock (21:34), default settings and synthetic breaks. Deterministic; standard library only.

  python3 test/emulator/store_screenshots.py [--platform P] [--no-build] [--keep]

Writes build/store-screenshots/<platform>/NN-<name>.png at the native resolution.
"""
import argparse
import json
import shutil
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from run import AUDIO, DEFAULTS, PBW, ROOT, SIZES, Emulator, Failure, Suite, build  # noqa: E402

sys.path.insert(0, str(ROOT / "test/audio"))
from generate import single  # noqa: E402

CLOCK = "21:34:00"


def capture(emu, out):
    suite = Suite(emu, "sanity")

    def shot(name, settle=1.0, set_clock=True, stripe=None, background="white"):
        time.sleep(settle)
        if set_clock:
            # Changing the clock also fires app timers, so the table shot sets it beforehand.
            emu.run("emu-set-time", CLOCK)
            time.sleep(0.5)
        path = emu.screenshot(name)
        if stripe:
            emu.check_ball(path, stripe, background)
        shutil.copy(path, out / path.name)

    emu.run("emu-permission", "WatchMicrophone", "--grant", "--uuid", emu.uuid)
    emu.settings(**DEFAULTS)
    emu.set_table(1, 8, 0)
    for speed, stripe, background in ((12, "purple", "white"), (17, "blue", "blue")):
        suite.listen()
        shown = suite.play_break(single(AUDIO, 1, 8, 0, speed), speed)
        if shown != speed:
            raise Failure(f"expected {speed} MPH for {stripe} result, got {shown}")
        shot(f"result-{speed}mph", stripe=stripe, background=background)
        emu.button("select")
        emu.wait(r"review closed standby", timeout=10)
    suite.listen()
    shot("ready", settle=4.5, stripe="green")  # the Listening indicator has shrunk
    emu.run("emu-set-time", CLOCK)
    emu.sync()
    emu.button("up")
    emu.wait(r"stats opened kept=2")
    time.sleep(0.8)
    shot("stats", set_clock=False)
    emu.button("back")
    emu.wait(r"stats closed")
    emu.wait(r"state Ready", timeout=10)
    emu.button("down")
    emu.wait(r"setup opened size=1 h=8 v=0")
    shot("table", set_clock=False)
    emu.wait(r"state Ready", timeout=10)
    suite.stop_listening()
    emu.set_table(1, 8, 0)


def main():
    project = json.loads((ROOT / "package.json").read_text())
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--platform", action="append", choices=sorted(SIZES))
    parser.add_argument("--no-build", action="store_true")
    parser.add_argument("--keep", action="store_true", help="leave the emulators running")
    parser.add_argument("--out", type=Path, default=ROOT / "build/store-screenshots")
    args = parser.parse_args()
    keys, uuid = build(args.no_build)
    failures = 0
    for platform in args.platform or project["pebble"]["targetPlatforms"]:
        out = args.out / platform
        work = ROOT / "build/store-work" / platform
        for d in (out, work):
            shutil.rmtree(d, ignore_errors=True)
            d.mkdir(parents=True)
        emu = Emulator(platform, work, keys, uuid)
        try:
            emu.run("emu-set-time", CLOCK)
            emu.start(PBW)
            capture(emu, out)
            print(f"{platform}: {len(list(out.glob('*.png')))} screenshots in {out}")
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
