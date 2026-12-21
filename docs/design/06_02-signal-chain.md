### 6.2 Signal chain (MEA-3)

```mermaid
flowchart LR
  pcm["PCM 16 kHz<br/>int16"] --> hpf["High-pass filter<br/>first-order IIR, Q15"]
  hpf --> env["Envelope<br/>rectify and smooth"]
  env --> nf["Noise floor<br/>slow tracker while quiet"]
  env --> det["Onset detector<br/>envelope over k times floor"]
  nf --> det
  det --> ref["Onset refinement<br/>first sample over threshold"]
  ref --> pair["Pairing<br/>window from geometry"]
  pair --> out["BdEvent"]
```

1. **High-pass filter**: removes DC, handling noise and low-frequency rumble. One
   multiply-accumulate per sample in Q15.
2. **Envelope**: rectified signal with a short attack and longer release.
3. **Noise floor**: tracked slowly while no impulse is active. Calibrating lasts until this
   estimate settles (E-4).
4. **Onset detection**: an impulse starts when the envelope exceeds a multiple of the noise
   floor, an absolute minimum, and a multiple of the recent envelope minimum (the rise rule). A
   hold-off ignores the first ring-down; the rise rule rejects the rest. A loud cue strike on a
   phone rings above the absolute minimum for about 200 ms, and bumps in that ring-down passed
   for the rack impact (20–22 mph read for breaks of 13–15 mph) until the rise rule was added. The noise
   floor is not updated while the envelope is above its threshold.
5. **Onset refinement**: the onset is the first sample whose filtered magnitude crossed the
   threshold since the envelope was last below half of it, so the envelope's rise time does not
   delay the onset.
6. **Pairing**: after a cue strike, a rack impact is accepted only inside the window derived from
   the travel distance and the 5–40 mph limits (§6.3). An impulse sooner than the window is
   ignored and the cue strike kept; once the window has passed, the next impulse becomes the
   new cue strike.

The threshold is computed once per frame from the noise floor. The parameters are provisional
starting values in `bd_default_tuning()`, to be replaced from labeled recordings (E-1):

| Parameter | Provisional value |
|---|---|
| High-pass cutoff | About 1 kHz (pole 22124 in Q15) |
| Envelope attack, release | Shift 1; shift 6 (about 4 ms) |
| Noise-floor tracking | Shift 11 (about 128 ms) |
| Threshold | 8 × noise floor, at least 1000 (filtered units) |
| Rise rule | Envelope at least 6 × its recent minimum (`rise_ratio`); the minimum falls at once and rises with shift 10, about 64 ms (`low_shift`) |
| Stale first crossing | Dropped after 2 ms without the envelope following |
| Hold-off | 20 ms |
| Calibration | 0.5 s minimum, 2 s maximum (E-4) |

On the synthetic fixtures (§14.1) every expected break is found, with onset errors up to
0.3 ms. This checks the software only; it is not accuracy evidence.

**First recordings (E-1).** Five breaks and one miscue, recorded with a Samsung S22+ in a quiet
basement (48 kHz, converted to 16 kHz mono), phone on the rail beside the bridge hand, 9-ft table,
cue ball a couple of inches left of and toward the head rail from the standard start (labeled
hpos 7, vpos 1). They are committed, trimmed, in `test/audio/recordings` (CREDITS.md). Both onsets
are clipped, 193–220 ms apart. The noise floor is about 60 filtered units and footsteps and
shuffling stay under 600, below the 1000 minimum. Before the rise rule the detector paired the cue
strike with a ring-down bump 135–150 ms later in all five breaks (20–22 mph for 13–15) and read
the miscue as a 34 mph break. With it, every break gives the labeled pair and the miscue gives
none, for `rise_ratio` 4 to 32 and `low_shift` 8 to 11, so the chosen 6 and 10 sit inside the
plateau. The phone level (both strikes at full scale) says nothing about the watch microphone: the
rise ratio is relative, the 1000 minimum is not (E-3). With that setup the detector reads 14, 15,
14, 13 and 14 mph, the same as the phone app; those numbers are pinned in the labels but are not an
independent reference. Onsets are within 0.4 ms of hand labels.
