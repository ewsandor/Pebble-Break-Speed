### 2.8 Break result

| ID | Requirement | Design |
|---|---|---|
| BRK-1 | The speed shall be shown in whole units: one digit centered below 10, capped at 99, and "--" when indeterminate. The unit is a small label at the bottom-right of the number inside the stripe, hidden with "--". | §7.5 |
| BRK-2 | Units shall be MPH (default) or km/h. | §9.1 |
| BRK-3 | A result shall take the color and style of the pool ball with its number: 1–8 solid yellow, blue, red, purple, orange, green, maroon and black; 9–15 striped in the same colors; repeating every 15 (16 is the 1 ball). Three optional goals, entered in the selected unit, override the color and show a quality label: Excellent at or above (green), Fair below (yellow), Poor below (maroon); solid or striped still follows the number. Results between Fair and Excellent are labeled Average and keep the ball color. Without goals, no quality label is shown. "--" is a black stripe. Black-and-white displays always use a black stripe. | §7.1, §7.5, §9.1 |
| BRK-4 | A valid break shall give a long vibration and an indeterminate result a double vibration. Both turn on the backlight, honoring OS settings. | §8.4 |
| BRK-5 | Select ("Keep") keeps a valid break; on an indeterminate one, Select ("Retry") discards it and re-arms through Calibrating to Ready. Down ("Miscue") counts a miscue. Back ("Discard", "Skip" on flint), labeled beside the physical Back button, discards any result without changing statistics or counts. The auto-keep timeout keeps a valid break and discards an indeterminate one. Up and long Up are reserved. | §5.4, §7.8 |
| BRK-6 | The auto-keep timeout shall be selectable: Never, 1, 5, 10, 15 (default), 30 or 60 s. Any button press restarts it. | §9.1 |
| BRK-7 | Keep and Miscue shall show brief feedback, then return to Standby with the microphone off. Discard shall return directly to Standby. | §7.7 |
| BRK-8 | A session is one app launch and is not saved. The average, high, low and count use kept breaks only; miscues are counted separately. | §7.5, §9.4 |
| BRK-9 | The microphone shall be off during the break result and feedback screens. | §5.7 |
| BRK-10 | An enabled wrist flick on a break result shall keep a valid result (discard an indeterminate one), return, and immediately re-arm through Calibrating to Ready. Ordinary result exits shall not re-arm. | §5.4, §8.3 |
