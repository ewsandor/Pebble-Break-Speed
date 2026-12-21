### 2.7 Standby and Ready

| ID | Requirement | Design |
|---|---|---|
| RDY-1 | The app shall start in Standby with the microphone off. | §5.1 |
| RDY-2 | The states are Standby (S), Calibrating (C), Ready (R) and Error (E). The microphone shall be on only in Calibrating and Ready. | §5.7, §7.4 |
| RDY-3 | A short Select press shall start and stop listening. A wrist flick (the SDK shake gesture) shall do the same when enabled; it is enabled by default. | §8.3 |
| RDY-4 | After 1 minute in Ready without a break, the app shall return to Standby. The timer starts each time Ready is entered. | §8.2 |
| RDY-5 | Down shall be labeled "Table" and open table setup. Select shall be labeled "Begin" in Standby, "Cancel" while listening, and "Retry" in Error. Up shall be labeled "Stats" and open the Stats page (STA-1). | §7.3 |
| RDY-6 | A centered clock shall honor the user's 12- or 24-hour preference. | §7.3 |
| RDY-7 | The last kept speed shall be shown below the stripe, and hidden until a break is kept. | §7.3 |
| RDY-8 | In Standby, when the flick is enabled, a line shall read "Flick wrist to begin". When the flick is disabled, that line shall be hidden. Errors show guidance instead. The line is hidden while listening. | §7.3, §7.4 |
| RDY-9 | A missing microphone permission, a busy microphone and an unsupported watch shall each show an error with guidance. | §7.4 |
| RDY-10 | Back in Ready or Calibrating shall stop listening and return to Standby. Back in Standby or Error shall exit the app. | §7.8 |
| RDY-11 | Whenever recording starts, the app shall give a long vibration. Whenever it stops without a result, a short vibration. Whenever a start fails or recording stops on an error, a double vibration. The only exception is a stop caused by focus loss. When Vibrate is off, the app shall not vibrate; the backlight still turns on. | §5.2, §8.4 |
