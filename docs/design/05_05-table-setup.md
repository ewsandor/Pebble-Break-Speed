### 5.5 Table setup

```mermaid
sequenceDiagram
  autonumber
  actor User
  participant B as Ball window
  participant C as Controller
  participant T as Table window
  participant S as Persist
  User->>B: Down Table
  B->>C: Setup requested
  C->>C: Stop capture if listening
  C->>T: Push the table window without changing setup
  loop While buttons are pressed
    User->>T: Short press steps, hold reverses axis or selects previous size
    T->>S: Save changed size or placement
    T->>T: Redraw and restart the idle timer
  end
  User->>T: Back, or 5 s idle
  T->>C: Pop the window, status slides in from the left
  C->>C: Restart capture if the user had armed it
```
