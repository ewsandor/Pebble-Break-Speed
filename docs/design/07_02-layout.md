### 7.2 Layout (UI-1, UI-3, UI-4, UI-8, HW-4)

**Button positions.** Hints are centered on the button rows below, in display pixels. No
published drawing gives button positions; the rows come from the bezel art of the SDK emulator
(QEMU decorations), placed with the screen origins and button boxes of PebbleOS
`pebble/emscripten/shell.html`. The art is about 3–5 % smaller than the published case sizes.
The firmware's ActionBarLayer puts its Up and Down icons 10–14 px nearer the center (emery 54 and
174, flint 33 and 135, gabbro 89 and 171), so the rows are provisional until checked on hardware
(E-12). `tools/bezel_preview.py` shows screenshots in the bezel art.

| Platform | Back | Up | Select | Down |
|---|---|---|---|---|
| emery | left, y 40 | y 40 | y 112–114, the display center | y 188 |
| flint | left, y 23 | y 23 | y 84–85, the display center | y 145 |
| gabbro | left, y 130, the center line | about 24° above the center line | y 128–130, the center line | about 24° below the center line |

**Rectangular (emery, flint).** The stripe is 1/2 of the display height, centered on the
display and the Select button, between the Up/Back row and the Down hint. While listening, the
full-width Listening banner covers the Down hint for 3 s; the corner square that follows sits at
the bottom left, clear of the right-aligned hint.

| Section | emery (px) | flint (px) | Content | Button |
|---|---|---|---|---|
| Top | 57 | 42 | Clock, centered; below it the Up/Back row at y 40 (flint 28): Back hint left, info line beside it (right-aligned after a Back hint, otherwise left-aligned); Up is labeled "Stats" (right-aligned) | Back, Up |
| Stripe | 114 | 84 | Label (left); circle with the glyph; Select hint (right); unit (right of the circle, low) | Select |
| Bottom | 57 | 42 | Down hint, right-aligned, at y 188 (flint 142); below it, with the microphone off, the bottom line (instruction, error guidance or session count), centered | Down |

flint's rows are 3–5 px nearer the center than the art's buttons, toward the firmware's action bar
icons: the Up/Back row at y 28 clears the clock, and the Down hint at y 142 leaves room for the
bottom line below it (y 160). The two rows are symmetric about Select (±57 px).

**Round (gabbro).** The whole display is the ball. The sections use the full 260 px (81, 97 and
82 px), so the stripe is centered on the display and the Select button; it cannot grow, because
the Down hint sits just below it, level with the Down button. Back and Select are on the center
line: on a result the Back hint takes the left of the circle, facing the Select hint, and the
quality label moves above the stripe, between the clock and the statistics. The Down hint is
right-aligned at y 190, 26 px from the right edge. Below it are the last speed, error text or
session count (y 211) and the bottom line (y 231, at most 150 px wide), above the dome. Hints
are inset to stay inside the circle.

**Fonts:**

| Element | emery, gabbro | flint |
|---|---|---|
| Circle glyph | Bitham 42 Bold | Bitham 30 Black |
| Clock, hints | Gothic 18 Bold | Gothic 18 Bold |
| Side labels | Gothic 18 Bold, else 14 Bold | Gothic 14 Bold, else an abbreviation |
| Secondary text | Gothic 18, else 14 | Gothic 14 |

Glyphs are centered on their ink, not the font's line box. Bitham 42 Bold ink starts 13 px into
the line and is 29 px tall; Bitham 30 Black starts at 9 px and is 21 px tall. The circle radius
is 31 px on emery, 44 px on gabbro and 23 px on flint. Bitham 42 Bold is the largest system font with capitals,
so the larger emery stripe keeps the glyph and circle size. flint keeps Bitham 30 Black: a
circle for Bitham 42 Bold (radius 31) would leave 37 px beside it, too little for "Cancel" in
Gothic 14 Bold.

flint uses abbreviations for labels that do not fit in Gothic 14 Bold: "Stby", "Calib.", "Exc.",
"Avg", "None", "Skip".
