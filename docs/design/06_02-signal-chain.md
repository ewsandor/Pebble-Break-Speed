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
   floor and an absolute minimum. A hold-off ignores the ring-down.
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
| Hold-off | 20 ms |
| Calibration | 0.5 s minimum, 2 s maximum (E-4) |

On the synthetic fixtures (§14.1) every expected break is found, with onset errors up to
0.3 ms. This checks the software only; it is not accuracy evidence.
