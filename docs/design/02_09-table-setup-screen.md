### 2.9 Table setup screen

| ID | Requirement | Design |
|---|---|---|
| TBL-1 | Table setup shall show a top-down American pool table: full screen on rectangular displays, inside the circle on a neutral background on round displays, and simplified on black-and-white displays. | §7.6 |
| TBL-2 | It shall show wood rails, six pockets, diamonds, and dashed head and foot strings, using simple shapes, with a size label such as "8-Foot". The cloth is traditional green. | §7.6 |
| TBL-3 | A static, legal 8-ball rack shall sit at the foot spot: the 8 ball in the center, a stripe and a solid in the back corners, inside a wood frame. The arrangement and stripe orientations are fixed at compile time. | §7.6 |
| TBL-4 | The cue ball shall be drawn at its configured position in the kitchen, touching the head cushion at the final vertical position. | §7.6 |
| TBL-5 | A short Down press ("Table") on Standby/Ready shall open table setup without changing it. In setup, short Up shall cycle to the next size and long Up to the previous size. Short Select and Down shall step the horizontal and vertical positions. Holding Select or Down shall reverse that axis's direction without moving; subsequent short presses shall use the remembered direction, shown by small arrows on the corresponding side of the cue ball. | §5.5, §7.8 |
| TBL-6 | The microphone shall be off during table setup. Setup shall return after 5 s without a press, or on Back. | §5.5 |
