---
name: detector-tuning
description: Calibrate and tune the Break Speed impulse-pair detector and frame guard with synthetic fixtures and labeled recordings; add fixtures, label recordings and record chosen parameters.
---

# Detector calibration and tuning

The detector (`src/c/core/break_detect.c`) is portable C, so tuning runs on the host in
seconds. The values in `bd_default_tuning()` are provisional until set from labeled recordings
(DESIGN.md §6.2, E-1; calibration time E-4). Do not invent accuracy claims: synthetic and
emulator results are software checks, not accuracy evidence (§14.2).

## Loop

```sh
make -C test/host                       # unit tests: geometry, speed, goals, detector cases
make -C test/host corpus VERBOSE=1      # synthetic fixtures: per-file onset errors and readings
make -C test/host corpus LABELS=path/to/labels.csv VERBOSE=1   # your recordings
```

The corpus summary gives the detection rate, the maximum onset error and the mean interval
error. A row fails if the outcome differs, an onset is more than 1 ms (16 samples) off, or the
reading is more than 1 mph off.

## Parameters (`BdTuning`)

| Field | Effect | Change it when |
|---|---|---|
| `hpf_coeff_q15` | High-pass pole, Q15 of exp(-2π·fc/fs); lower is a higher cutoff | Rumble, voices or hum trigger onsets |
| `attack_shift` | Envelope rise; smaller is faster | Onsets are late on soft cue strikes |
| `release_shift` | Envelope decay; larger is slower | Ring-down re-triggers |
| `floor_shift` | Noise-floor tracking; larger is slower | The floor follows bursts of noise |
| `threshold_multiple` | Onset above k × floor | False onsets in steady noise, or missed soft strikes |
| `threshold_min` | Absolute onset minimum | Quiet rooms trigger on small clicks |
| `rise_ratio`, `low_shift` | Onset also needs envelope above ratio × recent minimum (minimum rises with this shift) | Ring-down bumps pass for the rack impact (too low), or a second strike during a loud ring-down is missed (too high) |
| `holdoff_ms` | Ring-down ignored after an onset | Clatter re-triggers; keep it well below the 40 mph interval (about 52 ms on 7-ft) |
| `calibration_min_ms`, `calibration_max_ms` | Calibrating duration | The floor is not settled at Ready |

Frame guard (`src/c/app/audio_input.c`): `GUARD_JITTER_MS` is the allowance beyond one 20 ms
frame (E-2). Too low gives "--" on good breaks; too high misses drops.

Change one parameter at a time, run the unit tests and the corpus, and keep the change only if
no row regresses. For a sweep, build `test/host/corpus.c` with a modified `bd_default_tuning()`
in a scratch copy rather than editing the tracked defaults.

## Fixtures

`test/audio/generate.py` (standard library) writes deterministic WAVs and `labels.csv`.
`FIXTURES` lists name, table size, positions, speed, expected outcome and options (`noise`,
`babble`, `hum`, `gain` for clipping, `clatter_ms`, `distractor_s`, `drop_after_ms`, `single`,
`silent`). Seeds follow the list order, so append new rows to keep existing WAVs identical.
`--single SIZE HPOS VPOS MPH` writes one clean break for any setup (used by the emulator tests).
The generator reimplements the geometry independently, so it also cross-checks
`table_geometry.c`.

## Labeled recordings

1. Record with a separate recorder, never with the app (MEA-2), with the consent of everyone
   audible. Note the table size, cue ball position, watch position and room.
2. Convert to 16 kHz mono 16-bit PCM, for example
   `ffmpeg -i in.wav -ac 1 -ar 16000 -sample_fmt s16 out.wav`.
3. Label the cue-strike and rack-impact onsets as sample indices: in an audio editor such as
   Audacity, zoom to the first sample that clearly rises above the noise and read its position
   in samples. A reference speed needs an independent method (§14.2).
4. Write `labels.csv` next to the files with the columns
   `file,size,hpos,vpos,expected,first_onset,second_onset,mph,drop_frame`
   (`expected` is `break`, `indeterminate` or `none`; leave unknown columns empty).
5. Whether recordings are committed is decided with E-1. Until then keep them outside the
   repository, and credit any Creative Commons sources in CREDITS.md.

## Recording the result

When a value is chosen from data, update `bd_default_tuning()`, record the value and its
evidence (corpus, detection rate, onset error) in DESIGN.md §6.2, and update or close the E
item in §16 (design-refinement skill). Confirm on the emulator with
`python3 test/emulator/run.py --platform emery`, and on hardware for E-2 and E-3.
