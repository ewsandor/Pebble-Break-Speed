### 7.8 Buttons and animation (RDY-10, BRK-5, TBL-5, UI-6)

| Screen | Up | Select | Down | Back |
|---|---|---|---|---|
| Standby, Ready, Error | Stats | Begin / Cancel listening; Retry in Error | Table: open setup unchanged | Stop listening; otherwise exit |
| Table setup | Next size; hold: previous | Step horizontal; hold: reverse direction | Step vertical; hold: reverse direction | Return |
| Break result | Reserved | Keep (Retry with "--": discard and re-arm) | Miscue | Discard |
| Feedback | — | — | — | — |

Long Up is reserved outside table setup. Stats ignores Up. A detected break slides in from the right; every return to
Standby/Ready slides in from the left; table setup opens with the standard window push. No
animation runs while a break is being timed.
