## 15. Risk Register

| ID | Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|---|
| R-1 | Dropped frames corrupt an interval undetected | Medium | High | Local bounded processing; no drawing while timing; frame guard; "--" when suspected (E-2) |
| R-2 | Microphone response, gain control or clipping blurs onsets | Unknown | High | Hardware characterization (E-3); first threshold crossing, not the peak |
| R-3 | The cue strike is too quiet against room noise | Medium | High | High-pass filter; adaptive floor; field data (E-6) |
| R-4 | A cue stroke triggers the shake gesture | Low | Medium | Gesture only on status screens; field check (E-10); default Off if needed |
| R-5 | Neighboring tables produce false pairs | Medium | Medium | 5–40 mph window; Standby; Miscue; documented limitation for loud rooms (E-6) |
| R-6 | Microphone drain is too high | Medium | Medium | Standby at launch; 1-minute auto-standby (E-5) |
| R-7 | The user does not allow the microphone on the app's page | Medium | High | Error text; README setup step |
| R-8 | Firmware older than 4.44.3 | Medium | High | "Not supported" error with an update hint |
| R-9 | The motor is heard by the microphone during calibration | Medium | High | Capture starts only after the start pulse and `START_VIBE_GUARD_MS`; other pulses play with capture off (E-13) |
| R-10 | The motor reads as a shake and re-triggers the flick | Medium | Medium | `GESTURE_DEBOUNCE_MS` window after each flick and vibration (E-13) |
