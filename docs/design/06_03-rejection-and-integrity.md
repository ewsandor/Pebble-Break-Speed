### 6.3 Rejection and integrity (MEA-7, MEA-8)

| Condition | Outcome |
|---|---|
| Rack impact outside the window (implied speed below 5 mph or above 40 mph) | No result; keep listening |
| Frame discontinuity inside the pair | Result "--" |
| Impulses inside the hold-off | Ignored as ring-down or ball clatter |

`SPEED_MIN_MPH` (5) and `SPEED_MAX_MPH` (40) are compile-time constants. At 5 mph the window is
at most 0.9 s, on the longest 9-ft travel.

**Frame-continuity guard.** The guard counts samples and accumulates elapsed time from
`time_ms()` as each frame arrives. Frames arrive on the app task, possibly in bursts of two. A
drop shows as wall-clock time running ahead of the sample count, relative to the smallest lag
seen, by more than one frame plus a 12 ms jitter allowance (provisional, E-2). Elapsed time is
summed from the millisecond field between frames, because frames are always well under a second
apart and the emulator's seconds and milliseconds are not in step; a gap of 2 s or more is
always a drop. Its reliability on hardware is E-2.
