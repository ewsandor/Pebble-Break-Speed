### 7.10 Stats page (STA-1…STA-5)

Opened by Up from Standby, Ready or Error (`ui/stats_window.c`). Geometry comes from the portable
`core/stats_layout.c` and is unit-tested for overlaps, the display shape and the pockets;
`core/stats_plot.c` computes the bars. The session history is `core/session_stats.c`: totals plus a
ring of the last 64 events (a `uint16_t` speed in mm/s per kept break, 0 for a miscue; about
130 B).

- **Frame.** Emery: green cloth with wood rails and six pockets, no separators. Gabbro: a 10 px
  brown ring around the green circle. Flint: plain black or white.
- **Plot.** Axis range from the low and high (rounded to even values, minimum span 4, average
  included). A bar is one unit wide, a miscue two; the pitch grows to 8 px for few events. Bars:
  Excellent white, Average mint green, Fair yellow, Poor bright red (this page only; the result
  screen keeps maroon); white when no goals apply; black on flint. The average line is yellow and
  dashed, drawn dark where it crosses a bar (one pass over the bars). The newest event has a small
  marker below the axis. A miscue is a red X (flint: black, 1 px) with a white halo, centered in
  its slot and drawn after the bars so neighbors never clip it.
- **Fewer than 5 kept breaks:** High, Low and Last columns; no breaks: "No breaks yet".
- **Buttons.** Back closes; every other press restarts the 10 s timer.

Physical colors and flint X legibility are checked on hardware (§16).
