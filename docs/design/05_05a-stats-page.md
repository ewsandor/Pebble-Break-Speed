### 5.5a Stats page

```mermaid
sequenceDiagram
  autonumber
  actor User
  participant B as Ball window
  participant C as Controller
  participant W as Stats window
  participant S as Session
  User->>B: Up (Standby, Ready or Error)
  B->>C: Stats requested
  C->>C: Stop capture if listening (short pulse)
  C->>W: Push the stats window
  W->>S: Read totals and history
  W->>W: Draw numbers, plot from 5 kept breaks
  loop Any button press
    User->>W: Press
    W->>W: Restart the 10 s idle timer
  end
  User->>W: Back, or 10 s idle
  W->>C: Pop the window
  C->>C: Calibrate again if the user had armed it (long pulse)
```

The page only reads the session; nothing is written or persisted (§9.4).
