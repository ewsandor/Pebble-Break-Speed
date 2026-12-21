### 2.4 Measurement

| ID | Requirement | Design |
|---|---|---|
| MEA-1 | The microphone shall be used only while the app is in the foreground. There is no background detection. | §3.1, §8.1 |
| MEA-2 | Audio shall be processed on the watch in real time and never recorded, stored, logged or transmitted, including in debug builds. | §8.1 |
| MEA-3 | Impulses shall be detected with high-pass filtering and onset detection. Intervals shall be measured in samples at the fixed capture rate. | §6.2 |
| MEA-4 | The reported speed is the average speed over the travel: travel distance divided by the interval, less the propagation delay for a watch worn by the shooter. The correction shall always be applied; there is no watch-position setting. | §6.1, §6.4 |
| MEA-5 | Corrections smaller than the target accuracy shall be omitted: cloth speed, spin, Doppler shift and air temperature. | §6.4 |
| MEA-6 | The target accuracy is about 1 mph. Consistency within a session takes priority; error from fixed placement steps is accepted. | §6.5 |
| MEA-7 | Implied speeds below 5 mph or above 40 mph shall be ignored without a result. Both limits shall be compile-time constants. | §6.3 |
| MEA-8 | Dropped audio frames shall be detected on a best-effort basis. A break timed across a suspected drop shall be reported as indeterminate. | §3.2, §6.3 |
| MEA-9 | The measurement core shall be portable C99 with no Pebble SDK dependency and no dynamic allocation. Secondary inputs, such as the accelerometer, shall be optional modules; none is used in this version. | §4.3, §6.6 |
