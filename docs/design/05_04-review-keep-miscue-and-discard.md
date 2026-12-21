### 5.4 Review, Keep, Miscue and Discard

```mermaid
sequenceDiagram
  autonumber
  actor User
  participant U as Ball window
  participant S as Session
  participant C as Controller
  U->>U: Start the auto keep timer
  alt Select Keep, flick, or timeout with a speed
    U->>S: Add the break to the statistics
    U->>U: Show Kept briefly
  else Down Miscue
    U->>S: Count a miscue
    U->>U: Show Miscue briefly
  else Back Discard, or Select Retry, flick or timeout with no reading
    U->>U: Discard
  end
  U->>C: Review finished
  C->>U: Slide in Standby from the left
  opt Review ended with a wrist flick or Retry
    C->>C: Long pulse, then restart capture through Calibrating (§5.2)
  end
```
