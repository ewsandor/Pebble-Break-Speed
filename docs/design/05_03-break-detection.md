### 5.3 Break detection

```mermaid
sequenceDiagram
  autonumber
  participant A as Audio input
  participant D as Detector
  participant C as Controller
  participant G as Geometry and speed
  participant F as Feedback
  participant U as Ball window
  loop Every 20 ms frame
    A->>A: Compare sample count with arrival time
    opt Drop suspected
      A->>D: Mark discontinuity
    end
    A->>D: Process samples
  end
  D-->>C: Impulse pair found
  C->>A: Stop capture
  C->>G: Speed from interval and table setup
  C->>F: Long vibration (valid) or double (indeterminate), and backlight
  C->>U: Slide in the break result from the right
```

The detector only reports pairs inside the 5–40 mph window (§6.3). A pair spoiled by a suspected
drop is shown as "--". A pair outside 5–40 mph is ignored silently: capture restarts without a
pulse and listening continues.
