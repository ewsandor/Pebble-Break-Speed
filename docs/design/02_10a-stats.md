### 2.10a Stats

| ID | Requirement | Design |
|---|---|---|
| STA-1 | Short Up on Standby, Ready and Error shall open a Stats page and, if listening, stop listening; closing it re-arms through Calibrating when listening was active. The page closes on Back or after 10 s without a press; any other press restarts the timer. | §7.10 |
| STA-2 | The page shall show the session average (or "--"), the high and low of kept breaks, and the kept and miscue counts. With fewer than 5 kept breaks it shall show High, Low and Last instead of a plot; with none it shall say "No breaks yet". | §7.10 |
| STA-3 | From 5 kept breaks it shall plot a trend of the last 64 events: one bar per kept break, oldest to newest, a dashed average line, a mark on the newest, and a red X (black on flint) per miscue in sequence. Bars use goal colors on color displays. No standard deviation shall be shown. | §7.10 |
| STA-4 | Nothing on the page shall overlap or be clipped by the display shape, pockets or the Listening indicator. Emery and gabbro reuse the table colors (rails and pockets; brown ring around a green circle); flint is plain. | §7.10 |
| STA-5 | Session statistics shall remain in memory only and shall be lost on exit. | §9.4 |
