### 5.2 Arming and calibration

```mermaid
sequenceDiagram
  autonumber
  actor User
  participant C as Controller
  participant A as Audio input
  participant D as Detector
  participant U as Ball window
  User->>C: Wrist flick or Select
  C->>U: Show Calibrating in yellow
  opt Vibrate on
    C->>User: Long pulse
    C->>C: Wait START_VIBE_GUARD_MS
  end
  C->>A: Start capture
  alt Start succeeded
    loop Every 20 ms frame
      A->>D: Process samples
    end
    D-->>C: Noise floor settled
    C->>U: Show Ready in green
    C->>C: Start the one minute auto standby timer
  else Permission denied
    C->>U: Show the permission error
    C->>User: Double pulse
  else Busy or unavailable
    C->>U: Show the error with its reason
    C->>User: Double pulse
  end
```

The motor is audible to the microphone, so capture never runs while a pulse plays. With
Vibrate on, every start gives the long pulse first, shows Calibrating at once and starts
capture after `START_VIBE_GUARD_MS` (provisional, 700 ms, E-13); the 0.5 s Calibrating minimum
counts from the capture start. A stop during that delay cancels the pending start, gives the
short pulse (which cancels the long one) and returns to Standby. A start error found after the
delay gives the double pulse. With Vibrate off, capture starts immediately.

Calibrating lasts at least 0.5 s and at most 2 s, ending when the noise floor moves less than
1/16 over a frame. These values are provisional (E-4).
