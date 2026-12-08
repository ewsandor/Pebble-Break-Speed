#!/usr/bin/env python3
"""Generate deterministic synthetic break recordings and their labels (DESIGN.md §14.1).

Standard library only. Each fixture is 16 kHz mono 16-bit PCM with a known cue-strike and
rack-impact onset. The rack impact arrives later by the shooter's propagation delay, as it
would at a watch worn by the shooter. Fixtures exercise the software path only; they are not
acoustic or accuracy evidence (DESIGN.md §14.2).

Usage: generate.py --out DIR [--list]
       generate.py --out DIR --single SIZE HPOS VPOS MPH
The first form writes DIR/<name>.wav and DIR/labels.csv; the second writes one clean break,
DIR/single-SIZE-HPOS-VPOS-MPH.wav, for any table setup.
"""
import argparse
import csv
import math
import random
import struct
import wave
from pathlib import Path

RATE = 16000
BALL_IN = 2.25
SOUND_M_S = 343.0
MPH_M_S = 0.44704
# BCA playing surfaces in inches, indexed like TableSize in src/c/core/table_geometry.h.
TABLES = {0: (78, 39), 1: (88, 44), 2: (92, 46), 3: (100, 50)}
LEAD_S = 1.2   # ambient before the cue strike: covers calibration
TAIL_S = 0.6


def travel_m(size, hpos, vpos):
    """Independent float implementation of DESIGN.md §6.4."""
    length, width = TABLES[size]
    r = BALL_IN / 2
    x = -width / 2 + hpos * width / 16
    y = length / 2 + vpos * length / 32
    if hpos == 0:
        x += r
    elif hpos == 16:
        x -= r
    if vpos == 8:
        y -= r
    return (math.hypot(x, y) - BALL_IN) * 0.0254


def onset_interval(size, hpos, vpos, mph):
    """Samples between the two onsets heard by the shooter's watch."""
    d = travel_m(size, hpos, vpos)
    return round((d / (mph * MPH_M_S) + d / SOUND_M_S) * RATE)


class Signal:
    def __init__(self, seconds, seed):
        self.x = [0.0] * int(seconds * RATE)
        self.rng = random.Random(seed)

    def noise(self, rms, smooth=0.0):
        """White or low-passed noise at roughly the given RMS."""
        y = 0.0
        gain = rms * (1.0 if smooth == 0 else math.sqrt((1 + smooth) / (1 - smooth)))
        for n in range(len(self.x)):
            w = self.rng.gauss(0, 1)
            y = smooth * y + (1 - smooth) * w
            self.x[n] += gain * y

    def hum(self, amplitude, base=60.0):
        for n in range(len(self.x)):
            t = n / RATE
            self.x[n] += amplitude * (math.sin(2 * math.pi * base * t) +
                                      0.5 * math.sin(2 * math.pi * 2 * base * t + 0.3) +
                                      0.25 * math.sin(2 * math.pi * 3 * base * t + 1.1))

    def babble(self, amplitude):
        """Slowly modulated low tones, a stand-in for voices."""
        tones = [(self.rng.uniform(150, 600), self.rng.uniform(0.5, 3.0), self.rng.random() * 6)
                 for _ in range(6)]
        for n in range(len(self.x)):
            t = n / RATE
            self.x[n] += amplitude / 3 * sum(
                (0.5 + 0.5 * math.sin(2 * math.pi * m * t + p)) * math.sin(2 * math.pi * f * t)
                for f, m, p in tones)

    def impulse(self, start, peak, freqs, tau_s, noise_mix=0.4):
        """A click: fast rise from sample `start`, exponential decay, a few partials."""
        phases = [self.rng.random() * 2 * math.pi for _ in freqs]
        length = int(tau_s * 8 * RATE)
        for k in range(length):
            n = start + k
            if n >= len(self.x):
                break
            t = k / RATE
            env = (1 - math.exp(-t / 0.00008)) * math.exp(-t / tau_s)
            tone = sum(math.sin(2 * math.pi * f * t + p) for f, p in zip(freqs, phases)) / len(freqs)
            self.x[n] += peak * env * ((1 - noise_mix) * tone + noise_mix * self.rng.uniform(-1, 1))

    def cue(self, start, peak):
        self.impulse(start, peak, (1900, 3300, 4700), 0.0025)

    def rack(self, start, peak):
        self.impulse(start, peak, (2900, 5100, 6900), 0.004)

    def pcm(self, gain=1.0):
        return [max(-32768, min(32767, int(round(v * gain)))) for v in self.x]


def write_wav(path, samples):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(struct.pack("<%dh" % len(samples), *samples))


# name, size, hpos, vpos, mph, expected, options
FIXTURES = [
    ("clean-8ft-25mph", 1, 8, 0, 25, "break", {}),
    ("clean-7ft-12mph", 0, 8, 0, 12, "break", {}),
    ("clean-9ft-33mph-corner", 3, 0, 8, 33, "break", {}),
    ("clean-8-5ft-18mph-right", 2, 14, 3, 18, "break", {}),
    ("slow-8ft-6mph", 1, 8, 0, 6, "break", {}),
    ("noisy-8ft-20mph", 1, 8, 0, 20, "break", {"noise": 250, "babble": 400}),
    ("hum-8ft-25mph", 1, 8, 0, 25, "break", {"hum": 6000}),
    ("clipped-8ft-30mph", 1, 8, 0, 30, "break", {"gain": 6.0}),
    ("clatter-8ft-22mph", 1, 8, 0, 22, "break", {"clatter_ms": (8, 31)}),
    ("distractor-8ft-25mph", 1, 8, 0, 25, "break", {"distractor_s": 0.95}),
    ("drop-8ft-25mph", 1, 8, 0, 25, "indeterminate", {"drop_after_ms": 40}),
    ("too-slow-8ft-3mph", 1, 8, 0, 3, "none", {}),
    ("too-fast-8ft-50mph", 1, 8, 0, 50, "none", {}),
    ("single-impulse", 1, 8, 0, 25, "none", {"single": True}),
    ("silence", 1, 8, 0, 25, "none", {"silent": True}),
]


def single(out, size, hpos, vpos, mph):
    out.mkdir(parents=True, exist_ok=True)
    interval = onset_interval(size, hpos, vpos, mph)
    first = int(LEAD_S * RATE)
    sig = Signal(LEAD_S + interval / RATE + TAIL_S, 1000 + size * 100 + hpos * 10 + vpos)
    sig.noise(60, smooth=0.3)
    sig.cue(first, 9000)
    sig.rack(first + interval, 7000)
    path = out / f"single-{size}-{hpos}-{vpos}-{mph}.wav"
    write_wav(path, sig.pcm())
    return path


def build(out):
    out.mkdir(parents=True, exist_ok=True)
    rows = []
    for seed, (name, size, hpos, vpos, mph, expected, opt) in enumerate(FIXTURES, start=1):
        interval = onset_interval(size, hpos, vpos, mph)
        first = int(LEAD_S * RATE)
        second = first + interval
        seconds = LEAD_S + interval / RATE + TAIL_S
        if opt.get("distractor_s"):
            first += int(opt["distractor_s"] * RATE)
            second += int(opt["distractor_s"] * RATE)
            seconds += opt["distractor_s"]
        sig = Signal(seconds, seed)
        if not opt.get("silent"):
            sig.noise(opt.get("noise", 60), smooth=0.3)
        if opt.get("babble"):
            sig.babble(opt["babble"])
        if opt.get("hum"):
            sig.hum(opt["hum"])
        if opt.get("distractor_s"):
            # A lone click from a neighboring table, well before the break.
            sig.rack(int(LEAD_S * RATE), 5000)
        if not opt.get("silent"):
            sig.cue(first, 9000)
            if opt.get("clatter_ms"):
                for ms in opt["clatter_ms"]:
                    sig.cue(first + int(ms * RATE / 1000), 4000)
            if not opt.get("single"):
                sig.rack(second, 7000)
        write_wav(out / f"{name}.wav", sig.pcm(opt.get("gain", 1.0)))
        drop_frame = ""
        if opt.get("drop_after_ms"):
            drop_frame = str((first + int(opt["drop_after_ms"] * RATE / 1000)) // 320)
        rows.append({
            "file": f"{name}.wav", "size": size, "hpos": hpos, "vpos": vpos,
            "expected": expected,
            "first_onset": first if expected != "none" else "",
            "second_onset": second if expected != "none" else "",
            "mph": mph if expected == "break" else "",
            "drop_frame": drop_frame,
        })
    with (out / "labels.csv").open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        writer.writeheader()
        writer.writerows(rows)
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--list", action="store_true", help="print the fixtures and exit")
    parser.add_argument("--single", nargs=4, type=int, metavar=("SIZE", "HPOS", "VPOS", "MPH"),
                        help="write one clean break for this table setup and speed")
    args = parser.parse_args()
    if args.single:
        print(single(args.out, *args.single))
        return
    if args.list:
        for name, size, hpos, vpos, mph, expected, _ in FIXTURES:
            print(f"{name}: size={size} h={hpos} v={vpos} {mph} mph -> {expected}")
        return
    rows = build(args.out)
    print(f"Wrote {len(rows)} fixtures to {args.out}")


if __name__ == "__main__":
    main()
