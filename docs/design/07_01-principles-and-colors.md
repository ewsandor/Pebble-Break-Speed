### 7.1 Principles and colors (UI-3, UI-5)

- **Button-led.** Each control is a short hint next to its button: Up top right, Select middle
  right, Down bottom right. Back, on the left, returns or exits.
- **Visual language** of PushTo Tool and Chess Viewer: system fonts, a centered clock, solid
  colors that encode state, and no decoration.
- **Billiard ball**: a white center circle holding a single large letter or number. A striped
  ball has a colored stripe across the middle with white above and below; a solid ball fills the
  whole screen with the color. Only break results use solid balls (BRK-3).

| Role | Ball color | Pebble color | Used for |
|---|---|---|---|
| Good / ready | Green (6) | `GColorIslamicGreen` | Ready, Excellent, Kept |
| Standby | Medium-dark blue | `GColorCobaltBlue` | Standby |
| Ball number | Yellow, blue, red, purple, orange, green, maroon, black (1–8; 9–15 striped) | `GColorYellow`, `GColorBlue`, `GColorRed`, `GColorPurple`, `GColorOrange`, `GColorIslamicGreen`, `GColorBulgarianRose`, `GColorBlack` | Average, or any break when no goals are set |
| Fair / warning | Yellow (1) | `GColorYellow` | Calibrating, Fair |
| Poor | Maroon (7) | `GColorBulgarianRose` | Poor |
| Bad / error | Red (3) | `GColorRed` | Error, Miscue |
| Indeterminate | Black (8) | `GColorBlack` | "--" |

A color's meaning depends on the screen: yellow is Calibrating on the ready screen and Fair on
the result screen. Text on a stripe or solid color is white, except black on yellow and orange.
On flint every ball is a black stripe with white text. Final shades are tuned on hardware (E-8).
