#!/usr/bin/env python3
"""Emulator sanity and comprehensive tests (DESIGN.md §14.1).

Deterministic, standard library only, no AI tools. Drives the debug build on the SDK emulators
with buttons, the wrist tap, permissions, settings messages and synthetic audio, and checks the
app's debug log and screenshot colors. Emulator audio checks the software path only; it is not
acoustic or accuracy evidence (DESIGN.md §14.2).

  python3 test/emulator/run.py                         # sanity, every target platform
  python3 test/emulator/run.py --tier comprehensive --platform emery
  python3 test/emulator/run.py --no-build --keep       # reuse the build and the emulators
  python3 test/emulator/run.py --release-smoke         # release build: launch and arm only

The release build logs errors only, so its smoke test checks screenshots instead of the log.

Screenshots and logs go to build/emulator-tests/<platform>/.
"""
import argparse
import json
import re
import subprocess
import sys
import time
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pngread  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
PBW = ROOT / "build/break-speed-debug.pbw"
AUDIO = ROOT / "build/host-tests/audio"
SIZES = {"emery": (200, 228), "flint": (144, 168), "gabbro": (260, 260)}
# Role colors as the emulator screenshots render them (display color correction included).
PALETTE = {
    "white": (255, 255, 255), "black": (0, 0, 0), "standby": (22, 99, 141),
    "green": (94, 152, 96), "yellow": (255, 238, 171), "red": (227, 84, 98),
    "blue": (0, 104, 202), "purple": (149, 86, 148), "orange": (230, 110, 107),
    "maroon": (74, 22, 27),
}
# Stripe height: half the display on rect (between the Up/Back and Down rows), 3/8 on round.
STRIPE = {"emery": 228 // 2, "flint": 168 // 2, "gabbro": 260 * 3 // 8}
# Stats screen (DESIGN.md §7.x): a point on the cloth clear of text, and the plot area
# (x0, y0, x1, y1) in display pixels.
STATS_CLOTH = {"emery": (100, 70), "flint": (72, 55), "gabbro": (130, 95)}
STATS_PLOT = {"emery": (44, 74, 172, 154), "flint": (26, 48, 142, 114),
              "gabbro": (66, 104, 220, 176)}
DEFAULTS = {"UNITS": 0, "GOAL_EXC": 0, "GOAL_FAIR": 0, "GOAL_POOR": 0, "FLICK": 1, "REVIEW_S": 15,
            "VIBRATE": 1}
FATAL = re.compile(r"app fault|app crash|assert(?:ion)? failed|panic|Traceback", re.IGNORECASE)


class Failure(Exception):
    pass


class Emulator:
    def __init__(self, platform, out, keys, uuid):
        self.platform, self.out, self.keys, self.uuid = platform, out, keys, uuid
        self.log_path = out / "app.log"
        self.commands = (out / "commands.log").open("w")
        self.process = None
        self.mark = 0
        self.shots = 0

    def args(self, action, *extra):
        return ["pebble", action, "--emulator", self.platform, "--vnc", *map(str, extra)]

    def run(self, action, *extra, timeout=120):
        args = self.args(action, *extra)
        self.commands.write(" ".join(args) + "\n")
        self.commands.flush()
        result = subprocess.run(args, cwd=ROOT, text=True, stdout=self.commands,
                                stderr=subprocess.STDOUT, timeout=timeout)
        if result.returncode:
            raise Failure(f"{action} failed; see {self.out / 'commands.log'}")

    def log(self):
        return self.log_path.read_text(errors="replace")

    def wait(self, pattern, timeout=20):
        """Waits for a log line after the current mark and moves the mark past it."""
        deadline = time.monotonic() + timeout
        regex = re.compile(pattern)
        while time.monotonic() < deadline:
            text = self.log()
            if FATAL.search(text):
                raise Failure(f"app or emulator error, see {self.log_path}")
            match = regex.search(text, self.mark)
            if match:
                self.mark = match.end()
                return match
            if self.process.poll() is not None:
                raise Failure("log connection closed")
            time.sleep(0.05)
        raise Failure(f"timed out waiting for /{pattern}/")

    def expect_quiet(self, pattern, seconds):
        time.sleep(seconds)
        if re.search(pattern, self.log()[self.mark:]):
            raise Failure(f"unexpected /{pattern}/")

    def sync(self):
        self.mark = len(self.log())

    def vibes(self, start):
        """Vibration kinds logged since offset start, in order."""
        return re.findall(r"vibe (long|short|double)", self.log()[start:])

    def expect_vibes(self, start, kinds, settle=1.0):
        """Waits for late lines, then requires exactly these vibrations since start."""
        time.sleep(settle)
        got = self.vibes(start)
        if got != kinds:
            raise Failure(f"vibrations {got}, expected {kinds}")

    def tap(self):
        self.run("emu-tap", "--direction", "x+")

    def double_tap(self):
        """Two taps started together, far inside the flick debounce window."""
        procs = [subprocess.Popen(self.args("emu-tap", "--direction", "x+"), cwd=ROOT,
                                  stdout=self.commands, stderr=subprocess.STDOUT)
                 for _ in range(2)]
        for p in procs:
            p.wait(timeout=60)

    def start(self, pbw):
        relaunch = self.process is not None
        self.mark = len(self.log()) if relaunch else 0
        self.log_file = self.log_path.open("a" if relaunch else "w")
        self.process = subprocess.Popen(self.args("install", pbw, "--logs"), cwd=ROOT,
                                        stdout=self.log_file, stderr=subprocess.STDOUT,
                                        start_new_session=True)
        match = self.wait(r"table size=(\d+) h=(\d+) v=(\d+)", timeout=180)
        self.table = [int(v) for v in match.groups()]
        self.wait(r"state Standby")

    def stop(self):
        if self.process and self.process.poll() is None:
            self.process.terminate()
            self.process.wait(timeout=10)
        if hasattr(self, "log_file"):
            self.log_file.close()

    def button(self, name, *extra):
        self.run("emu-button", "click", name, *extra)

    def settings(self, **values):
        args = [f"{self.keys[k]}={v}" for k, v in values.items()]
        self.run("send-app-message", "--app-uuid", self.uuid, "--int", *args)
        self.wait(r"settings units=")

    def mic(self, wav):
        self.run("emu-mic", "--file", wav, timeout=60)

    def screenshot(self, name, scale=1):
        self.shots += 1
        path = self.out / f"{self.shots:02d}-{name}.png"
        self.run("screenshot", "--scale", scale, "--no-open", path)
        return path

    def color_at(self, path, x, y):
        image = pngread.read(path)
        pixel = image.pixel(x, y)
        return min(PALETTE, key=lambda k: sum((a - b) ** 2 for a, b in zip(PALETTE[k], pixel)))

    def check_ball(self, path, stripe, background="white"):
        """Stripe color, and the white or solid background above it."""
        w, h = SIZES[self.platform]
        sh = STRIPE[self.platform]
        top = (h - sh) // 2
        x = 20 if self.platform == "gabbro" else 3
        if self.platform == "flint":
            stripe = "black"
            background = "white"
        got = self.color_at(path, x, top + sh - 3)
        if got != stripe:
            raise Failure(f"{path.name}: stripe is {got}, expected {stripe}")
        bx, by = (w // 2, 6) if self.platform == "gabbro" else (3, top // 2)
        got = self.color_at(path, bx, by)
        if got != background:
            raise Failure(f"{path.name}: background is {got}, expected {background}")

    def check_stats(self, path, kept_text=None):
        """The Stats screen is on the cloth: green, or white on flint (STA-2)."""
        want = "white" if self.platform == "flint" else "green"
        got = self.color_at(path, *STATS_CLOTH[self.platform])
        if got != want:
            raise Failure(f"{path.name}: Stats cloth is {got}, expected {want}")

    def count_in_plot(self, path, color):
        """Pixels of a role color inside the Stats plot area."""
        x0, y0, x1, y1 = STATS_PLOT[self.platform]
        image = pngread.read(path)
        return sum(1 for y in range(y0, y1) for x in range(x0, x1)
                   if min(PALETTE, key=lambda k: sum((a - b) ** 2 for a, b in
                                                     zip(PALETTE[k], image.pixel(x, y)))) == color)

    def set_table(self, size, hpos, vpos):
        """Moves the table setup to the target with the setup buttons, correcting from the
        logged position after each press group, then waits for setup to close and save."""
        target = [size, hpos, vpos]
        if self.table == target:
            return
        buttons = (("up", 4), ("select", 17), ("down", 9))
        opened = False
        for _ in range(6):
            current = self.table
            pending = [(name, (t - c) % n) for (name, n), t, c in zip(buttons, target, current)]
            pending = [(name, k) for name, k in pending if k]
            if not pending:
                break
            name, k = pending[0]
            if not opened:
                # The first press opens setup; presses during the push animation are lost.
                self.button("down")
                opened = True
            else:
                self.button(name, "--repeat", k, "--interval", 300)
            time.sleep(0.8)
            matches = re.findall(r"setup size=(\d+) h=(\d+) v=(\d+)", self.log()[self.mark:])
            if matches:
                self.table = [int(v) for v in matches[-1]]
        if self.table != target:
            raise Failure(f"table setup reached {self.table}, expected {target}")
        self.button("back")
        time.sleep(0.8)

    def check_head_rail(self, path, hpos):
        """The cue ball touches the head cushion; reversed arrows sit beside that ball."""
        image = pngread.read(path)
        w, h = SIZES[self.platform]
        scale = image.width // w
        ox, oy, ow, oh = ((w - 146) // 2, (h - 206) // 2, 146, 206) if self.platform == "gabbro" \
            else (0, 0, w, h)
        rail, radius = (9, 3) if self.platform == "flint" else (12, 4)
        left, right, bottom = ox + rail, ox + ow - rail - 1, oy + oh - rail - 1
        x0, x1 = left + 3 + radius, right - 3 - radius
        x, y = x0 + (x1 - x0) * hpos // 16, bottom - radius
        pixel = lambda px, py: image.pixel(px * scale, py * scale)
        if pixel(x, y) != PALETTE["white"] or pixel(x, bottom) != PALETTE["black"]:
            raise Failure("cue ball does not touch the head cushion")
        offset = radius + 9
        hx = max(4, x - offset)
        hy = y
        vy = y - offset
        ink = PALETTE["black" if self.platform == "flint" else "white"]
        if pixel(hx - 3, hy) != ink or pixel(x, vy - 3) != ink:
            raise Failure("reversed direction arrows are not anchored to the cue ball")

    def check_arrow_flip(self, forward, reverse):
        """Check arrow tips on opposite sides without moving the default cue ball."""
        before, after = pngread.read(forward), pngread.read(reverse)
        w, h = SIZES[self.platform]
        ox, oy, ow, oh = ((w - 146) // 2, (h - 206) // 2, 146, 206) if self.platform == "gabbro" \
            else (0, 0, w, h)
        rail, radius = (9, 3) if self.platform == "flint" else (12, 4)
        left, right = ox + rail, ox + ow - rail - 1
        x = (left + 3 + radius + right - 3 - radius) // 2
        y = oy + rail + (oh - 2 * rail) * 3 // 4
        offset = radius + 9
        ink = PALETTE["black" if self.platform == "flint" else "white"]
        for px, py in ((x + offset, y - 2), (x, y + offset + 3)):
            if before.pixel(px, py) != ink or after.pixel(px, py) == ink:
                raise Failure("forward arrow did not move away from its original side")
        for px, py in ((x - offset, y - 2), (x, y - offset - 3)):
            if after.pixel(px, py) != ink or before.pixel(px, py) == ink:
                raise Failure("reverse arrow did not move to its direction's side")


class Suite:
    def __init__(self, emu, tier):
        self.emu, self.tier = emu, tier
        self.results = []

    def case(self, name, tiers=("sanity", "comprehensive")):
        def wrap(fn):
            if self.tier in tiers:
                started = time.monotonic()
                try:
                    fn()
                    self.results.append((name, True, ""))
                    status = "ok  "
                except Failure as error:
                    self.results.append((name, False, str(error)))
                    status = f"FAIL {error}"
                print(f"{self.emu.platform}: {status} {name} ({time.monotonic() - started:.0f} s)",
                      flush=True)
            return fn
        return wrap

    def listen(self):
        """Arms from Standby and waits for Ready."""
        e = self.emu
        e.sync()
        e.button("select")
        e.wait(r"state Calibrating")
        e.wait(r"state Ready", timeout=10)

    def stop_listening(self):
        e = self.emu
        e.sync()
        e.button("select")
        e.wait(r"state Standby")

    def start_ordered(self, how="select"):
        """Arms from Standby with one long pulse; capture starts only after the guard delay."""
        e = self.emu
        e.sync()
        start = e.mark
        seen = {}
        if how == "select":
            e.button("select")
        else:
            e.tap()
        deadline = time.monotonic() + 15
        while "capture" not in seen and time.monotonic() < deadline:
            text = e.log()[start:]
            now = time.monotonic()
            if "vibe long" in text:
                seen.setdefault("vibe", now)
            if "capture start 0" in text:
                seen["capture"] = now
            time.sleep(0.02)
        if "capture" not in seen or "vibe" not in seen:
            raise Failure("no vibe long followed by capture start")
        text = e.log()[start:]
        if text.index("vibe long") > text.index("capture start"):
            raise Failure("capture started before the start pulse")
        if seen["capture"] - seen["vibe"] < 0.4:
            raise Failure("capture started without the guard delay")
        e.wait(r"state Ready", timeout=10)
        e.expect_vibes(start, ["long"], settle=0.2)

    def play_break(self, wav, expected):
        """Plays a break and returns the shown reading; retries once on an emulator "--"."""
        e = self.emu
        for attempt in range(2):
            e.sync()
            e.mic(wav)
            match = e.wait(r"result (speed|--) (\d+)")
            if match.group(1) == "speed":
                shown = int(match.group(2))
                if abs(shown - expected) > 1:
                    raise Failure(f"{Path(wav).name} read {shown}, expected {expected}")
                return shown
            if attempt == 0:
                # Emulator frame timing jitters more than hardware; see DESIGN.md §14.1.
                print(f"{e.platform}: retrying {Path(wav).name} after an indeterminate result")
                e.button("back")
                e.wait(r"review closed standby", timeout=10)
                self.listen()
        raise Failure(f"{Path(wav).name} was indeterminate twice")

    def run(self):
        e = self.emu
        case = self.case

        @case("launch shows Standby")
        def _():
            e.run("emu-permission", "WatchMicrophone", "--grant", "--uuid", e.uuid)
            e.settings(**DEFAULTS)
            e.set_table(1, 8, 0)
            e.sync()
            e.check_ball(e.screenshot("standby"), "standby")

        @case("Up opens Stats (no breaks yet); Back returns to Standby")
        def _():
            e.sync()
            e.button("up")
            e.wait(r"stats opened kept=0 miscues=0")
            time.sleep(0.8)
            e.check_stats(e.screenshot("stats-empty"))
            e.button("back")
            e.wait(r"stats closed")
            e.expect_quiet(r"state Calibrating|Heap Usage for App", 1)
            e.check_ball(e.screenshot("standby-after-stats"), "standby")

        @case("short Select arms: long pulse, guard delay, Calibrating then Ready")
        def _():
            self.start_ordered("select")
            time.sleep(4)  # let the Listening indicator shrink
            e.check_ball(e.screenshot("ready"), "green")

        @case("break, Keep: 25 mph, blue stripe (10 ball)")
        def _():
            self.play_break(AUDIO / "clean-8ft-25mph.wav", 25)
            e.check_ball(e.screenshot("result-25"), "blue")
            e.sync()
            e.button("up")  # reserved on a result: Stats does not open (BRK-5)
            e.expect_quiet(r"stats opened", 0.8)
            e.button("select")
            e.wait(r"kept \d+ mm/s")
            e.wait(r"review closed standby", timeout=10)
            e.expect_quiet(r"state Calibrating", 1)
            e.check_ball(e.screenshot("standby-last"), "standby")
            self.listen()

        @case("break, Miscue: 20 mph")
        def _():
            self.play_break(AUDIO / "noisy-8ft-20mph.wav", 20)
            e.button("down")
            e.wait(r"miscue")
            e.wait(r"review closed standby", timeout=10)
            self.listen()

        @case("Up in Ready stops listening and opens Stats; Back resumes")
        def _():
            e.sync()
            e.button("up")
            e.wait(r"state Standby")
            e.wait(r"stats opened kept=1 miscues=1")
            time.sleep(0.8)
            e.check_stats(e.screenshot("stats-few"))
            e.expect_quiet(r"state Calibrating", 0.5)  # still off while Stats is open
            e.button("back")
            e.wait(r"stats closed")
            e.wait(r"state Calibrating")
            e.wait(r"state Ready", timeout=10)

        @case("Discard changes neither kept breaks nor miscues")
        def _():
            self.play_break(AUDIO / "clean-8ft-25mph.wav", 25)
            before = pngread.read(e.screenshot("before-discard"))
            e.sync()
            e.button("back")
            e.wait(r"discarded")
            e.wait(r"review closed standby")
            e.expect_quiet(r"kept \d+ mm/s|miscue|state Calibrating", 1)
            e.check_ball(e.screenshot("discard-standby"), "standby")
            self.listen()
            self.play_break(AUDIO / "clean-8ft-25mph.wav", 25)
            after = pngread.read(e.screenshot("after-discard"))
            w, h = SIZES[e.platform]
            # Both result screens must have identical statistics and session counts.
            for y0, y1 in ((h // 8, h // 3), (h * 2 // 3, h)):
                if any(before.pixel(x, y) != after.pixel(x, y)
                       for y in range(y0, y1) for x in range(w)):
                    raise Failure("Discard changed result statistics/counts")
            e.button("back")
            e.wait(r"review closed standby")
            self.listen()

        @case("result wrist flick keeps and re-arms: long pulse for the break and the start")
        def _():
            e.sync()
            start = e.mark
            self.play_break(AUDIO / "clean-8ft-25mph.wav", 25)
            time.sleep(1)  # a flick inside the debounce window after the break pulse is dropped
            e.tap()
            e.wait(r"kept \d+ mm/s")
            e.wait(r"review closed rearm")
            e.wait(r"state Ready", timeout=10)
            e.expect_vibes(start, ["long", "long"])
            if "backlight" not in e.log()[start:]:
                raise Failure("the break did not turn on the backlight")

        @case("too fast and too slow are ignored")
        def _():
            e.sync()
            e.mic(AUDIO / "too-fast-8ft-50mph.wav")
            e.mic(AUDIO / "too-slow-8ft-3mph.wav")
            e.expect_quiet(r"result |vibe |state ", 1)

        @case("auto-keep after 1 s")
        def _():
            e.settings(REVIEW_S=1)
            self.play_break(AUDIO / "hum-8ft-25mph.wav", 25)
            e.wait(r"auto keep", timeout=4)
            e.wait(r"review closed standby", timeout=10)
            e.settings(REVIEW_S=15)
            self.listen()

        @case("setup opens unchanged; holds reverse direction and previous size")
        def _():
            e.sync()
            e.button("down")
            e.wait(r"setup opened size=1 h=8 v=0")
            e.expect_quiet(r"setup size=", 0.8)
            e.button("up", "--duration", 1000)
            e.wait(r"setup size=0 h=8 v=0")
            e.button("up")
            e.wait(r"setup size=1 h=8 v=0")
            e.button("select", "--duration", 1000)
            e.wait(r"setup horizontal direction=-1")
            e.expect_quiet(r"setup size=", 0.3)
            e.button("select")
            e.wait(r"setup size=1 h=7 v=0")
            e.button("down", "--duration", 1000)
            e.wait(r"setup vertical direction=-1")
            e.button("down")
            e.wait(r"setup size=1 h=7 v=8")
            e.check_head_rail(e.screenshot("table", scale=6), 7)
            e.wait(r"state Ready", timeout=10)
            e.button("down")
            e.wait(r"setup opened size=1 h=7 v=8")
            time.sleep(0.8)
            e.button("select")
            e.wait(r"setup size=1 h=6 v=8")
            e.button("down")
            e.wait(r"setup size=1 h=6 v=7")
            e.button("select", "--duration", 1000)
            e.wait(r"setup horizontal direction=1")
            e.button("down", "--duration", 1000)
            e.wait(r"setup vertical direction=1")
            e.button("back")
            e.wait(r"state Ready", timeout=10)
            e.table = [1, 6, 7]
            e.set_table(1, 8, 0)
            e.wait(r"state Ready", timeout=10)

        @case("direction arrows swap sides without moving the cue ball")
        def _():
            e.sync()
            e.button("down")
            e.wait(r"setup opened size=1 h=8 v=0")
            forward = e.screenshot("table-forward")
            e.wait(r"state Ready", timeout=10)
            e.button("down")
            e.wait(r"setup opened size=1 h=8 v=0")
            time.sleep(0.6)
            e.button("select", "--duration", 1000)
            e.wait(r"setup horizontal direction=-1")
            e.button("down", "--duration", 1000)
            e.wait(r"setup vertical direction=-1")
            reverse = e.screenshot("table-reverse")
            e.check_arrow_flip(forward, reverse)
            e.expect_quiet(r"setup size=", 0.1)
            e.wait(r"state Ready", timeout=10)
            e.button("down")
            e.wait(r"setup opened size=1 h=8 v=0")
            time.sleep(0.6)
            e.button("select", "--duration", 1000)
            e.wait(r"setup horizontal direction=1")
            e.button("down", "--duration", 1000)
            e.wait(r"setup vertical direction=1")
            e.button("back")
            e.wait(r"state Ready", timeout=10)

        @case("setup persists when exiting while setup is open")
        def _():
            self.stop_listening()
            e.sync()
            e.button("down")
            e.wait(r"setup opened size=1 h=8 v=0")
            time.sleep(0.8)
            e.button("select")
            e.wait(r"table saved size=1 h=9 v=0")
            # Reinstall terminates the launch without closing setup via Back or idle.
            e.stop()
            e.start(PBW)
            if e.table != [1, 9, 0]:
                raise Failure(f"setup not retained: {e.table}")
            e.set_table(1, 8, 0)
            self.listen()

        @case("wrist flick stops (short) and starts (long) listening")
        def _():
            e.sync()
            start = e.mark
            e.tap()
            e.wait(r"state Standby")
            e.expect_vibes(start, ["short"])
            e.tap()
            e.wait(r"state Ready", timeout=10)
            e.expect_vibes(start, ["short", "long"])

        @case("Select stops with a short pulse; Back stops with a short pulse")
        def _():
            e.sync()
            start = e.mark
            e.button("select")
            e.wait(r"state Standby")
            e.expect_vibes(start, ["short"])
            self.start_ordered("select")
            e.sync()
            start = e.mark
            e.button("back")
            e.wait(r"state Standby")
            e.expect_vibes(start, ["short"])
            self.start_ordered("select")

        @case("Select during the guard delay cancels the start: short pulse, no capture")
        def _():
            self.stop_listening()
            e.sync()
            start = e.mark
            e.button("select", "--repeat", 2, "--interval", 150)
            e.wait(r"state Standby")
            e.expect_vibes(start, ["long", "short"], settle=1.5)
            if "capture start" in e.log()[start:]:
                raise Failure("capture started after the start was cancelled")
            self.listen()

        @case("two flicks inside the debounce window give one toggle")
        def _():
            self.stop_listening()
            e.sync()
            start = e.mark
            e.double_tap()
            e.wait(r"state Ready", timeout=10)
            time.sleep(0.5)
            if "state Standby" in e.log()[start:]:
                raise Failure("the second flick toggled listening again")
            e.expect_vibes(start, ["long"], settle=0.2)

        @case("setup opening while listening gives short; closing re-arms with long")
        def _():
            e.sync()
            start = e.mark
            e.button("down")
            e.wait(r"setup opened")
            e.expect_vibes(start, ["short"], settle=0.3)
            e.tap()
            time.sleep(1)  # flicks are ignored during setup
            e.button("back")
            e.wait(r"state Ready", timeout=10)
            e.expect_vibes(start, ["short", "long"], settle=0.3)
            if "flick axis" in e.log()[start:]:
                raise Failure("a flick was taken during setup")

        @case("permission revoked while listening shows the error")
        def _():
            e.sync()
            start = e.mark
            e.run("emu-permission", "WatchMicrophone", "--deny", "--uuid", e.uuid)
            e.wait(r"capture stopped, reason 2")
            e.wait(r"state Error")
            e.expect_vibes(start, ["double"])
            e.check_ball(e.screenshot("error-revoked"), "red")

        @case("permission denied at start shows the error; granting recovers")
        def _():
            e.sync()
            start = e.mark
            e.button("select")
            e.wait(r"microphone start failed: 6")  # still in Error, so no state change
            e.expect_vibes(start, ["long", "double"])
            e.run("emu-permission", "WatchMicrophone", "--grant", "--uuid", e.uuid)
            self.listen()

        @case("Back in Error exits", tiers=("sanity", "comprehensive"))
        def _():
            e.sync()
            e.run("emu-permission", "WatchMicrophone", "--deny", "--uuid", e.uuid)
            e.wait(r"state Error")
            e.sync()
            start = e.mark
            e.button("back")
            e.wait(r"Heap Usage for App", timeout=10)
            e.expect_vibes(start, [], settle=0.2)
            e.stop()
            e.start(PBW)
            e.run("emu-permission", "WatchMicrophone", "--grant", "--uuid", e.uuid)
            self.listen()

        @case("goals: Average keeps the ball color, Excellent is green", tiers=("comprehensive",))
        def _():
            e.settings(GOAL_EXC=25, GOAL_FAIR=18, GOAL_POOR=12)
            self.play_break(AUDIO / "noisy-8ft-20mph.wav", 20)
            # 20 is the 5 ball: a solid orange screen with the Average label.
            e.check_ball(e.screenshot("result-average-solid"), "orange", background="orange")
            e.button("select")
            e.wait(r"review closed standby", timeout=10)
            self.listen()
            self.play_break(AUDIO / "clean-8ft-25mph.wav", 25)
            e.check_ball(e.screenshot("result-excellent"), "green")
            e.button("select")
            e.wait(r"review closed standby", timeout=10)
            self.listen()
            e.settings(GOAL_EXC=0, GOAL_FAIR=0, GOAL_POOR=0)

        @case("km/h", tiers=("comprehensive",))
        def _():
            e.settings(UNITS=1)
            self.play_break(AUDIO / "clean-8ft-25mph.wav", 40)
            e.screenshot("result-kmh")
            e.button("select")
            e.wait(r"review closed standby", timeout=10)
            self.listen()
            e.settings(UNITS=0)

        @case("every table size, corners and default", tiers=("comprehensive",))
        def _():
            self.stop_listening()
            for size in range(4):
                for hpos, vpos, mph in ((8, 0, 22), (0, 8, 30), (15, 3, 15)):
                    wav = subprocess.run(
                        [sys.executable, str(ROOT / "test/audio/generate.py"), "--out",
                         str(AUDIO / "single"), "--single", str(size), str(hpos), str(vpos),
                         str(mph)], check=True, text=True, capture_output=True).stdout.strip()
                    e.set_table(size, hpos, vpos)
                    self.listen()
                    self.play_break(wav, mph)
                    e.button("down")
                    e.wait(r"review closed standby", timeout=10)
            e.set_table(1, 8, 0)
            self.listen()

        @case("focus loss returns to Standby and re-arms", tiers=("comprehensive",))
        def _():
            e.sync()
            start = e.mark
            script = ("from libpebble2.services.notifications import Notifications\n"
                      "Notifications(pebble).send_notification('Test', 'Focus loss')\n")
            result = subprocess.run(e.args("repl"), input=script, cwd=ROOT, text=True,
                                    capture_output=True, timeout=60)
            e.commands.write(result.stdout + result.stderr)
            e.wait(r"state Standby")
            e.wait(r"focus 0")
            e.expect_vibes(start, [], settle=0.5)  # the OS alert vibrates; the app does not
            e.button("back")  # dismiss the notification
            e.wait(r"focus 1", timeout=15)
            e.wait(r"state Ready", timeout=10)
            e.expect_vibes(start, ["long"], settle=0.2)

        @case("flick off: tap ignored and redundant instruction hidden", tiers=("comprehensive",))
        def _():
            self.stop_listening()
            e.settings(FLICK=0)
            e.run("emu-tap", "--direction", "x+")
            e.expect_quiet(r"state Calibrating|vibe ", 2)
            image = pngread.read(e.screenshot("standby-no-flick"))
            w, h = SIZES[e.platform]
            sh = STRIPE[e.platform]
            bottom_cy = (h - sh) // 2 + sh + 53 if e.platform == "gabbro" \
                else h - (8 if e.platform == "flint" else 19)
            if any(image.pixel(x, y) != PALETTE["white"]
                   for y in range(bottom_cy - 5, bottom_cy + 6)
                   for x in range(w // 4, w * 3 // 4)):
                raise Failure("Standby instruction is visible with flick disabled")
            e.settings(FLICK=1)

        @case("Stats times out after 10 s; a press restarts the timer", tiers=("comprehensive",))
        def _():
            e.sync()  # Standby here: the flick case before it left listening off
            e.button("up")
            e.wait(r"stats opened")
            time.sleep(6)
            e.button("select")  # any press restarts the timer
            e.expect_quiet(r"stats idle close", 6)
            e.wait(r"stats idle close", timeout=8)
            e.wait(r"stats closed")
            e.check_ball(e.screenshot("standby-after-idle"), "standby")

        @case("Stats trend plot with a miscue and goals", tiers=("comprehensive",))
        def _():
            self.listen()
            e.settings(GOAL_EXC=25, GOAL_FAIR=18, GOAL_POOR=12)
            # The app may have restarted since the miscue, so keep five breaks to be sure of a plot
            # (STATS_PLOT_MIN) and take the miscue from the Miscue button.
            for wav, mph in ((AUDIO / "clean-8ft-25mph.wav", 25), (AUDIO / "noisy-8ft-20mph.wav", 20),
                             (AUDIO / "hum-8ft-25mph.wav", 25), (AUDIO / "clean-8ft-25mph.wav", 25),
                             (AUDIO / "noisy-8ft-20mph.wav", 20)):
                self.play_break(wav, mph)
                e.button("select")
                e.wait(r"review closed standby", timeout=10)
                self.listen()
            self.play_break(AUDIO / "hum-8ft-25mph.wav", 25)
            e.button("down")  # a miscue in the middle of the session, then one more break
            e.wait(r"review closed standby", timeout=10)
            self.listen()

            e.sync()
            e.button("up")
            e.wait(r"stats opened kept=(\d+) miscues=(\d+)")
            time.sleep(0.8)
            path = e.screenshot("stats-plot")
            e.check_stats(path)
            # The plot has bars and, from the earlier miscue, an X (red; black on flint).
            bars = e.count_in_plot(path, "black" if e.platform == "flint" else "white")
            if bars < 40:
                raise Failure(f"Stats plot shows too few bar pixels: {bars}")
            if e.platform != "flint" and e.count_in_plot(path, "red") < 4:
                raise Failure("Stats plot shows no miscue X")
            e.button("back")
            e.wait(r"stats closed")
            e.wait(r"state Ready", timeout=10)
            e.settings(GOAL_EXC=0, GOAL_FAIR=0, GOAL_POOR=0)
            self.stop_listening()

        @case("Vibrate off: no pulses, capture starts at once, backlight still on",
              tiers=("comprehensive",))
        def _():
            e.settings(VIBRATE=0)  # the previous case leaves Standby
            e.sync()
            start = e.mark
            e.button("select")
            e.wait(r"capture start 0", timeout=2)
            e.wait(r"state Ready", timeout=10)
            self.play_break(AUDIO / "clean-8ft-25mph.wav", 25)
            e.button("select")
            e.wait(r"review closed standby", timeout=10)
            self.listen()
            self.stop_listening()
            e.expect_vibes(start, [], settle=0.5)
            if "backlight" not in e.log()[start:]:
                raise Failure("the break did not turn on the backlight")
            e.settings(VIBRATE=1)

        @case("Back in Ready stops listening; Back in Standby exits")
        def _():
            if self.tier == "comprehensive":
                self.listen()
            e.sync()
            start = e.mark
            e.button("back")
            e.wait(r"state Standby")
            e.expect_quiet(r"Heap Usage for App|state Calibrating", 1)
            e.expect_vibes(start, ["short"], settle=0)
            e.check_ball(e.screenshot("back-standby"), "standby")
            e.sync()
            start = e.mark
            e.button("back")
            e.wait(r"Heap Usage for App", timeout=10)
            e.expect_vibes(start, [], settle=0)

        return self.results


def release_smoke(platform, out):
    """Installs the release build and checks Standby, then Ready, by screenshot colors."""
    pbw = ROOT / "build/break-speed.pbw"
    with zipfile.ZipFile(pbw) as archive:
        info = json.loads(archive.read("appinfo.json"))
    emu = Emulator(platform, out, info["appKeys"], info["uuid"])
    emu.run("install", pbw, timeout=180)
    emu.run("emu-permission", "WatchMicrophone", "--grant", "--uuid", emu.uuid)
    time.sleep(2)
    emu.check_ball(emu.screenshot("release-standby"), "standby")
    emu.button("select")
    time.sleep(5)
    emu.check_ball(emu.screenshot("release-ready"), "green")
    emu.button("select")
    emu.button("back")
    print(f"{platform}: ok   release smoke")


def build(skip):
    if not skip:
        result = subprocess.run(["pebble", "build", "--", "--mode=debug"], cwd=ROOT, text=True,
                                capture_output=True)
        if result.returncode:
            sys.exit(result.stdout + result.stderr)
    subprocess.run(["make", "-C", "test/host", "fixtures"], cwd=ROOT, check=True,
                   stdout=subprocess.DEVNULL)
    with zipfile.ZipFile(PBW) as pbw:
        info = json.loads(pbw.read("appinfo.json"))
    return info["appKeys"], info["uuid"]


def main():
    project = json.loads((ROOT / "package.json").read_text())
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--platform", action="append", choices=sorted(SIZES))
    parser.add_argument("--tier", choices=("sanity", "comprehensive"), default="sanity")
    parser.add_argument("--no-build", action="store_true", help="reuse build/ as it is")
    parser.add_argument("--keep", action="store_true", help="leave the emulators running")
    parser.add_argument("--release-smoke", action="store_true",
                        help="smoke-test build/break-speed.pbw instead of the debug suite")
    parser.add_argument("--out", type=Path, default=ROOT / "build/emulator-tests")
    args = parser.parse_args()
    platforms = args.platform or project["pebble"]["targetPlatforms"]
    if args.release_smoke:
        if not args.no_build:
            subprocess.run(["pebble", "build"], cwd=ROOT, check=True, capture_output=True)
        failures = 0
        for platform in platforms:
            out = args.out / platform
            out.mkdir(parents=True, exist_ok=True)
            try:
                release_smoke(platform, out)
            except Failure as error:
                print(f"{platform}: FAIL release smoke: {error}")
                failures += 1
        return 1 if failures else 0
    keys, uuid = build(args.no_build)

    failures = 0
    for platform in platforms:
        out = args.out / platform
        out.mkdir(parents=True, exist_ok=True)
        emu = Emulator(platform, out, keys, uuid)
        try:
            emu.start(PBW)
            results = Suite(emu, args.tier).run()
            failures += sum(1 for _, ok, _ in results if not ok)
        except Failure as error:
            print(f"{platform}: FAIL {error}")
            failures += 1
        finally:
            emu.stop()
            if not args.keep:
                subprocess.run(["pebble", "kill"], cwd=ROOT, stdout=subprocess.DEVNULL,
                               stderr=subprocess.DEVNULL)
    print(f"{'PASS' if not failures else 'FAIL'}: {failures} failure(s); output in {args.out}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
