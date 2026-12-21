## 16. Open Items

No product decisions are open. These items need measurement or data:

| ID | Item | Affects |
|---|---|---|
| E-1 | Collect labeled recordings; choose the filter, threshold and hold-off parameters; decide whether recordings are committed | §6.2, §14.1 |
| E-2 | Show on hardware that the frame guard detects drops; measure the drop rate | §6.3, R-1 |
| E-3 | Characterize the watch microphone and the onset jitter of cue strikes and rack impacts | §6.5, R-2 |
| E-4 | Noise-floor settling time, which sets the Calibrating duration | §5.2 |
| E-5 | Microphone power draw on each platform; confirm the 1-minute auto-standby | §8.5, R-6 |
| E-6 | False-trigger and missed-break rates in a busy pool hall; revisit the 5 mph minimum. The filters do not reject speech or music: two loud syllables or beats 50–900 ms apart pair as a break (synthetic check, 3000 peak and above) | R-3, R-5 |
| E-7 | Verify table dimensions against the current BCA equipment specification | §6.4 |
| E-8 | Tune stripe, cloth and text colors on hardware | §7.1 |
| E-9 | Measure per-frame CPU and heap on flint hardware (emulator sizes are in §11.1) | §11 |
| E-10 | Shake-gesture false triggers during cue strokes; confirm the flick default | §8.3, R-4 |
| E-11 | Confirm the Listening-indicator heights on hardware (emulator: 38, 30, about 36 px) | §3, §7.2 |
| E-12 | Confirm the button rows on hardware, for example from a photo of each watch showing a test pattern (emulator art: emery 40/112/188, flint 23/85/145, gabbro Up and Down about 24° from the center line) | §7.2 |
| E-13 | On hardware: set `START_VIBE_GUARD_MS` (provisional 700 ms) and `GESTURE_DEBOUNCE_MS` (provisional 800 ms); confirm the Calibrating noise floor is unchanged by the start pulse and that the motor does not re-trigger the flick; confirm the three patterns are easy to tell apart on the wrist while holding a cue | §5.2, §8.3, §8.4, R-9, R-10 |
| E-14 | Check the Stats page on hardware: bar and X colors (bright red Poor, mint, yellow), flint 1 px X legibility, 10 s timeout feel, Up while listening | §7.10 |
