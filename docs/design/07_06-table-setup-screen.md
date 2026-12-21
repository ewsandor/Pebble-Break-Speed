### 7.6 Table setup screen (TBL-1 … TBL-4)

- **Layout**: foot (rack) at the top, head (kitchen) at the bottom. Rectangular displays fill the
  screen; gabbro draws a 146×206 px table on dark gray. Not to scale.
- **Rails**: `GColorWindsorTan` wood, 12 px (9 px on flint). **Pockets**: six black circles.
  **Diamonds**: small light dots, three per half long rail and three per short rail.
- **Strings**: dashed lines through the second diamonds from each end.
- **Label**: the size, for example "8-Foot" or "8½-Foot", centered on the table. The hyphen is
  correct because the label stands for "8-foot table".
- **Cloth**: `GColorIslamicGreen`; white on flint.
- **Rack**: 15 balls with a 1 px gap, apex ball on the foot spot, in a wood triangle frame. The 8
  ball is in the center of the third row; a stripe and a solid fill the back corners. Stripes
  are horizontal or vertical bands, fixed at compile time (45° bands are illegible on 7–9 px
  balls). The 6 and 14 balls use `GColorDarkGreen` to stand out from the cloth, and the 6 ball is
  not placed next to the 8. On flint, solids are filled and stripes are outlined.
- **Cue ball**: white with a dark outline at the configured position; the final vertical
  position touches the head cushion.
- **Direction hints**: small horizontal and vertical chevrons beside the cue ball, moving with
  it and appearing on the side toward which they point. Near an edge they move closer to the ball
  to stay visible. Both initially advance;
  holds flip only that axis. Directions survive setup closures within a launch, not app exits.
  Position stepping wraps at the endpoints.
