### 5.1 Launch

```mermaid
sequenceDiagram
  autonumber
  participant W as Watch app
  participant S as Persist
  participant P as PKJS
  W->>S: Load settings and table setup
  W->>W: Show Standby
  W->>W: Open AppMessage for settings
  W->>W: Subscribe to shake events if the flick is enabled
  P-->>P: Ready event, nothing to send
```
