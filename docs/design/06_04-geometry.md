### 6.4 Geometry (SET-1 … SET-3)

**Tables** (BCA playing surface, verified before release, E-7):

| Size | Playing surface | Travel, default position | Shortest / longest travel | Vertical step | Horizontal step |
|---|---|---|---|---|---|
| 7-ft | 78×39 in | 36.8 in | 36.8 / 58.0 in | 2.4 in | 2.4 in |
| 8-ft | 88×44 in | 41.8 in | 41.8 / 65.9 in | 2.8 in | 2.8 in |
| 8½-ft | 92×46 in | 43.8 in | 43.8 / 69.1 in | 2.9 in | 2.9 in |
| 9-ft | 100×50 in | 47.8 in | 47.8 / 75.4 in | 3.1 in | 3.1 in |

Ball diameter 2¼ in. The head string to the foot spot is half the playing length.

**Positions:**
- **Horizontal** (17): left rail to right rail in quarter-diamond steps (W/16), including
  center at index 8. Rail positions place the ball frozen to the cushion.
- **Vertical** (9): head string, then quarter-diamond steps (L/32) toward the head rail: 1¾, 1½,
  1¼, 1st diamond, ¾, ½, ¼, and head rail (ball frozen to the cushion).

`travel = hypot(x, y) − D`, with `(x, y)` the cue ball center relative to the foot spot and `D`
the ball diameter.

**Propagation delay.** `δ = (r_rack − r_cue) / c`, with `c` ≈ 343 m/s. For a watch on the
shooter, near the cue line, `δ ≈ travel / c`: about 3.1 ms on an 8-ft table. The bridge hand
(about 10 in behind the cue ball) gives 3.07 ms and the cue hand (about 36 in behind) 3.06 ms, so
the hand makes no difference.

| True speed | Travel time (8-ft, default position) | 1 mph equals | Uncorrected reading |
|---|---|---|---|
| 10 mph | 237 ms | 23.7 ms | 9.9 mph |
| 20 mph | 119 ms | 5.9 ms | 19.5 mph |
| 25 mph | 95 ms | 3.8 ms | 24.2 mph |
| 30 mph | 79 ms | 2.6 ms | 28.9 mph |

The watch hears the travel time plus the 3.1 ms delay, for example 98 ms at 25 mph.

**Observer error** (for the README and store description). A watch worn by someone else still
gets the shooter correction and reads high. On an 8-ft table, from the default position, with the
observer about 1 m from the table:

| Observer position | At 15 mph | At 25 mph |
|---|---|---|
| Behind the shooter | 15.0 | 25.0 |
| Side rail, middle of the table | 15.3 | 25.8 |
| Side rail, level with the rack | 15.4 | 26.1 |
| Foot end, behind the rack | 15.6 | 26.8 |

**Omitted corrections** (MEA-5): cloth speed and spin (0.1–0.2 mph of deceleration over the
travel), Doppler shift (it changes frequency, not arrival time), air temperature (microseconds),
and contact durations (well under 1 ms).
