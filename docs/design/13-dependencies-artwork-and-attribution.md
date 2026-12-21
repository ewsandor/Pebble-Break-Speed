## 13. Dependencies, Artwork and Attribution

### 13.1 Software (DEP-1)

| Dependency | Where | License | Purpose |
|---|---|---|---|
| Pebble SDK 4.44 | Build, watch | SDK terms | Platform |
| `@rebble/clay` (pinned) | Phone | MIT | Settings page |

Test tooling uses gcc, Python 3 (standard library), Node.js and, for the Clay page self-test, a
headless Chromium or Chrome. Artwork generation uses Inkscape and Pillow.

### 13.2 Artwork (ART-1 … ART-3, UI-7)

| Asset | Format | Notes |
|---|---|---|
| App icon: 8-ball rack | SVG; 1024, 144 and 80 px PNGs on green felt | Legal rack, apex down, with touching balls and a rounded wood frame tangent to the outer balls. Stripe angles vary within the Pebble Iconography palette; some white number spots are hidden. The frame fills the width with 12/144 side margins and sits optically low, with empty space above and below in a 3:2 ratio (21 and 14 px at 144 px). |
| Menu icon | 25×25 px black and white, transparent background | Five solids and five white balls with black stripes. A white pixel suggests the number on the center solid (the 8 ball) and two other solids. Stripe angles are pixel-aligned at 0°, 45°, 90° and 135°. The rack is centered horizontally and optically centered vertically: it sits 1 px low (3 empty rows above, 2 below) because the apex-down rack is heavier at the top. |
| Store screenshots | Generated per platform (§14.3) | — |
| System icons | Pebble iconography (Apache-2.0), if used | Credited in CREDITS.md |

Sources are kept in `resources/source/`. On-screen balls, table and check mark are drawn with
graphics primitives and need no bitmaps.

### 13.3 Build integration (DEP-2)

Clay is an npm dependency in `package.json`. No submodules are needed.
