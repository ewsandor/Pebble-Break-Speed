### 5.7 State machine

```mermaid
stateDiagram-v2
  [*] --> Standby
  Standby --> Calibrating: flick or Select
  Standby --> Error: start failed
  Error --> Calibrating: flick or Select
  Calibrating --> Ready: noise floor settled
  Calibrating --> Standby: flick or Select
  Ready --> Standby: Back or flick or Select or one minute idle
  Ready --> Review: break detected
  Ready --> Error: permission revoked
  Review --> Feedback: Keep or Miscue or timeout
  Review --> Standby: Discard, or timeout with no reading
  Review --> Calibrating: flick or Retry with no reading
  Feedback --> Standby: after ordinary review
  Feedback --> Calibrating: after flick Keep feedback
  Ready --> Setup: Down Table
  Standby --> Setup: Down Table
  Standby --> Stats: Up
  Ready --> Stats: Up
  Error --> Stats: Up
  Stats --> Standby: Back or 10 s idle, was not armed
  Stats --> Calibrating: Back or 10 s idle, was armed
  Setup --> Calibrating: Back or idle, was armed
  Setup --> Standby: Back or idle, was not armed
  Standby --> [*]: Back
  Error --> [*]: Back
```

The microphone is on only in Calibrating and Ready, and with Vibrate on only after the start
pulse and `START_VIBE_GUARD_MS` (the screen shows Calibrating during that delay). Every
transition into Calibrating gives the long pulse. Every transition from Calibrating or Ready to
Standby gives the short pulse, except focus loss (none) and a break (§8.4); a transition to
Error gives the double pulse. Focus loss returns to Standby and remembers
the armed state (§5.6). An indeterminate result that is discarded skips Feedback.
