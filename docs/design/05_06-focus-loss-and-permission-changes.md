### 5.6 Focus loss and permission changes

```mermaid
sequenceDiagram
  autonumber
  participant OS as PebbleOS
  participant A as Audio input
  participant C as Controller
  participant U as Ball window
  OS-->>A: Stopped by focus loss or interruption
  A->>C: Capture lost
  C->>U: Show Standby and remember the armed state, no pulse
  OS-->>C: Focus regained
  C->>C: Long pulse, then start capture again if still armed (§5.2)
  OS-->>A: Stopped because the permission was revoked
  A->>C: Permission revoked
  C->>U: Show the permission error and give the double pulse
```

Focus loss gives no pulse: the OS alert is already vibrating. Table setup or the Stats page
opening while listening stops capture with the short pulse; closing it re-arms with the long pulse.
