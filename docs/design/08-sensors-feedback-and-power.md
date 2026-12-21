## 8. Sensors, Feedback and Power

### 8.1 Microphone lifecycle and privacy (MEA-1, MEA-2)

- Capture runs only in Calibrating and Ready. It stops for setup, review, Standby, errors and exit.
- `audio_input` keeps nothing beyond the current frame. The detector keeps only filter state,
  envelope, noise floor and onset indices.

### 8.2 Restart and auto-standby (RDY-4)

- After focus loss or an interruption, the app keeps the armed state and restarts capture when
  focus returns (`app_focus_service`).
- After the permission is revoked, it shows the permission error and does not retry by itself.
- After 1 minute in Ready without a break, capture stops and the app returns to Standby. The
  timer starts each time Ready is entered. `AUTO_STANDBY_S` is a compile-time constant. The
  stop gives the short pulse.
- Every start goes through one path in the controller that gives the long pulse and, with
  Vibrate on, starts capture after `START_VIBE_GUARD_MS` (§5.2).

### 8.3 Wrist flick (RDY-3)

`gesture.c` subscribes to shake events while the flick is enabled and a Standby, Calibrating,
Ready, Error or Break result screen is shown. Status-screen events toggle listening; result-screen
events keep and re-arm. Events during setup and feedback are ignored, without a pulse. If
field use shows false triggers from cue strokes (E-10), the setting's default becomes Off.

The motor might read as a shake and toggle listening in a loop. Shakes within
`GESTURE_DEBOUNCE_MS` (provisional, 800 ms, longer than the long pulse; E-13) of the last
accepted flick or of the last vibration are dropped.

### 8.4 Vibration and detection feedback (RDY-11, BRK-4)

Standard SDK patterns only, no custom `VibePattern`. `feedback.c` has one entry point per
meaning and honors the Vibrate setting (`VIBRATE`, default on); it logs one line per pulse
(`vibe long`, `vibe short`, `vibe double`).

| Pattern | Call | Meaning | Events |
|---|---|---|---|
| Long | `vibes_long_pulse()` | Recording started, or a valid break | Start by flick or Select; re-arm after a result (flick or Retry); restart after table setup or Stats closes or focus returns while armed; valid break |
| Short | `vibes_short_pulse()` | Recording stopped normally | Stop by flick, Select or Back; 1-minute auto-standby; table setup or Stats opened while listening |
| Double | `vibes_double_pulse()` | Failure | A start fails; permission revoked while listening; indeterminate result ("--") |

No pulse: a stop caused by focus loss, flicks the app ignores (setup, feedback, flick off),
speeds outside 5–40 mph (ignored, listening continues) and leaving the app from Standby or
Error. `light_enable_interaction()` runs on every detection, honoring the user's backlight
settings, even when Vibrate is off.

The app never vibrates while capture runs: the microphone hears the motor. Stops, breaks and
errors turn capture off first. For starts see §5.2: pulse, then `START_VIBE_GUARD_MS`
(provisional, 700 ms; the SDK does not publish the pattern lengths), then capture. The short
pulse calls `vibes_cancel()` first, so a stop during the delay is the latest thing felt.

### 8.5 Power

- The microphone is the main consumer. It runs only while listening, and auto-standby limits idle
  listening to 1 minute. Measured drain is E-5.
- Shake events are cheap; no accelerometer data stream is used.
- The display is redrawn only on state changes, the minute tick and animations, never per frame.
