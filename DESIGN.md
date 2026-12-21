# Pebble Break Speed — Design Document

| | |
|---|---|
| **Status** | Implemented on emery, flint and gabbro and tested in the emulator. Detection parameters are provisional until hardware data is available (§16). |
| **Version** | 1.2 |
| **Author** | Edward Sandor |
| **License** | MIT ([LICENSE](LICENSE)). Third-party acknowledgements: §13 and [CREDITS.md](CREDITS.md) |
| **Supersedes** | [docs/historical/REQUIREMENTS.md](docs/historical/REQUIREMENTS.md) |

This document is the authority for the Break Speed watchapp. §2 states the requirements, which
supersede the original requirements document. The remaining sections describe how the
requirements are met, as built. Items that need measurement on hardware are listed in §16.

The design reuses patterns from the author's
[Pebble PushTo Tool](https://github.com/ewsandor/Pebble-PushTo-Tool) and
[Pebble Chess Viewer](https://github.com/ewsandor/Pebble-Chess-Viewer): document format, build
variants, CI workflows, the Clay settings page, the localization string table, and a visual
language of system fonts, solid state colors and a centered clock.

---

## Table of Contents

1. [Purpose and Scope](#1-purpose-and-scope)
2. [Requirements](#2-requirements)
3. [Platform Constraints](#3-platform-constraints)
4. [Architecture](#4-architecture)
5. [Behavior and Sequence Diagrams](#5-behavior-and-sequence-diagrams)
6. [Measurement Method](#6-measurement-method)
7. [User Interface](#7-user-interface)
8. [Sensors, Feedback and Power](#8-sensors-feedback-and-power)
9. [Configuration, Messaging and Persistence](#9-configuration-messaging-and-persistence)
10. [Significant APIs](#10-significant-apis)
11. [Resource Analysis](#11-resource-analysis)
12. [Localization](#12-localization)
13. [Dependencies, Artwork and Attribution](#13-dependencies-artwork-and-attribution)
14. [Verification, Infrastructure and Release](#14-verification-infrastructure-and-release)
15. [Risk Register](#15-risk-register)
16. [Open Items](#16-open-items)
17. [Future Enhancements](#17-future-enhancements)
18. [References](#18-references)

---

## 1. Purpose and Scope

Break Speed is a billiards **training aid**. While the app is listening, the watch microphone
hears two sharp sounds during a break: the cue tip striking the cue ball, and the cue ball
striking the rack. The app times the interval between them. From the configured table size
and cue ball position it derives the travel distance, and shows the speed in MPH or km/h.

The application:
- processes audio on the watch only, in real time, and never stores or transmits it;
- needs no phone connection to measure; the phone is used only for settings;
- is not a measuring instrument. No accuracy figure is published until the physical protocol
  in §14.2 has been run.

### 1.1 Glossary

| Term | Meaning |
|---|---|
| Break | The opening shot: the cue ball is driven from the kitchen into the rack. |
| Cue strike | The cue tip hitting the cue ball; the first timed impulse. |
| Rack impact | The cue ball hitting the apex ball of the rack; the second timed impulse. |
| Foot spot, foot string | The spot and line one quarter of the playing length from the foot cushion. The rack's apex ball sits on the foot spot. |
| Head string, kitchen | The line one quarter of the playing length from the head cushion, and the area behind it, from which the cue ball is broken. |
| Diamond | Sight marker on the rails, at eighths of the length and quarters of the width. |
| Onset | The first sample of an impulse that exceeds the detection threshold. |
| Frame | One 20 ms block of 320 microphone samples. |
| Listening indicator | The OS banner or dome shown while the microphone is on. It reserves part of the screen. |
| Goal | An optional user-set speed threshold that colors the break result. |
| Session | The breaks kept since the app was launched. |
| Clay | `@rebble/clay`, the standard Pebble settings-page framework. |
| PKJS | PebbleKit JS, the app's JavaScript component in the Pebble mobile app. |

---

## 2. Requirements

These requirements supersede [docs/historical/REQUIREMENTS.md](docs/historical/REQUIREMENTS.md).
"Shall" is mandatory. Each requirement names the section that implements it.

### 2.1 Basic

| ID | Requirement | Design |
|---|---|---|
| BAS-1 | The app shall be MIT-licensed, copyright Edward Sandor. The store developer name is Sandor Laboratories. | [LICENSE](LICENSE) |
| BAS-2 | Every dependency, reused asset and reference shall be credited, with its license notice, in CREDITS.md and in the settings page About and Credits sections. | §9.1, §13 |
| BAS-3 | The app shall comply with all dependency licenses, follow Pebble ecosystem conventions and use only documented APIs. | §3, §10 |
| BAS-4 | The app and its documentation shall describe it as a training aid. No accuracy figure shall be published without the physical verification in §14.2. | §1, §14.2 |

### 2.2 Hardware

| ID | Requirement | Design |
|---|---|---|
| HW-1 | emery and gabbro shall be fully supported. flint shall be supported, with abbreviations where space requires. | §3, §7.2 |
| HW-2 | aplite, basalt, chalk and diorite are not supported; they lack the local microphone API. | §3 |
| HW-3 | Firmware 4.44.3 or later is required; older firmware shall show a "not supported" error. | §3.1, §7.4 |
| HW-4 | Round displays may rearrange elements; small displays may abbreviate or omit secondary information. | §7.2 |

### 2.3 Dependencies

| ID | Requirement | Design |
|---|---|---|
| DEP-1 | The Pebble SDK is the core library. Dependencies shall be minimal, well maintained and preferably free and open source. No third-party runtime library is used on the watch; Clay is the only phone-side dependency. | §13.1 |
| DEP-2 | Dependencies shall use standard Pebble build procedures (npm packages; submodules if ever needed). | §13.3 |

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

### 2.5 Table setup

| ID | Requirement | Design |
|---|---|---|
| SET-1 | Table sizes shall be 7, 8 (default), 8½ and 9 ft, using BCA playing-surface dimensions. | §6.4 |
| SET-2 | The cue ball shall have 17 horizontal positions on quarter-diamond lines, including both rails and the center (default), matching the physical spacing of the vertical steps. | §6.4 |
| SET-3 | The cue ball shall have 9 vertical positions in quarter-diamond steps from the head string (default) to the head rail. | §6.4 |
| SET-4 | The table setup shall persist across launches. | §9.4 |

### 2.6 User interface

| ID | Requirement | Design |
|---|---|---|
| UI-1 | The interface shall adapt to each supported display. | §7.2 |
| UI-2 | The primary screens are Standby/Ready, Break result and Table setup. Kept and Miscue feedback and error states use the Standby/Ready layout. | §7.3–§7.7 |
| UI-3 | Standby/Ready, Break result and feedback screens shall use a billiard-ball style: a colored stripe centered vertically on the display and the Select button, with white above and below. The stripe fills the space between the Up/Back and Down hint rows: 1/2 of the display height on rectangular displays, 3/8 on round. On round displays the whole screen is the ball. A break result may be a solid ball instead (BRK-3). Only the large letter or number is inside the center circle, in Bitham 42 Bold (Bitham 30 Black on flint). | §7.1, §7.2 |
| UI-4 | While the microphone is on, only the Down hint may sit in the Listening-indicator region: the full-width banner may cover it until the banner shrinks, and no content shall sit under the corner icon or the round dome. The stripe does not move when the microphone starts or stops. | §3.3, §7.2 |
| UI-5 | Colors shall come from the pool-ball palette, with the roles in §7.1. Black-and-white displays use a black stripe. | §7.1 |
| UI-6 | A detected break shall slide in from the right. Every return to Standby/Ready shall slide in from the left. | §7.8 |
| UI-7 | System fonts and Pebble system iconography shall be used where appropriate. | §7.2, §13.2 |
| UI-8 | Each button hint shall be level with its physical button, within the display shape and the other content. On round displays the Back and Select hints sit on the horizontal center line, either side of the circle. | §7.2 |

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

### 2.9 Table setup screen

| ID | Requirement | Design |
|---|---|---|
| TBL-1 | Table setup shall show a top-down American pool table: full screen on rectangular displays, inside the circle on a neutral background on round displays, and simplified on black-and-white displays. | §7.6 |
| TBL-2 | It shall show wood rails, six pockets, diamonds, and dashed head and foot strings, using simple shapes, with a size label such as "8-Foot". The cloth is traditional green. | §7.6 |
| TBL-3 | A static, legal 8-ball rack shall sit at the foot spot: the 8 ball in the center, a stripe and a solid in the back corners, inside a wood frame. The arrangement and stripe orientations are fixed at compile time. | §7.6 |
| TBL-4 | The cue ball shall be drawn at its configured position in the kitchen, touching the head cushion at the final vertical position. | §7.6 |
| TBL-5 | A short Down press ("Table") on Standby/Ready shall open table setup without changing it. In setup, short Up shall cycle to the next size and long Up to the previous size. Short Select and Down shall step the horizontal and vertical positions. Holding Select or Down shall reverse that axis's direction without moving; subsequent short presses shall use the remembered direction, shown by small arrows on the corresponding side of the cue ball. | §5.5, §7.8 |
| TBL-6 | The microphone shall be off during table setup. Setup shall return after 5 s without a press, or on Back. | §5.5 |

### 2.10 Phone

| ID | Requirement | Design |
|---|---|---|
| PH-1 | A Clay settings page shall provide units, goals, the wrist flick, vibration, the auto-keep timeout, About and Credits. It shall be short and self-explanatory. | §9.1 |
| PH-2 | The phone shall send settings only when they are saved. | §9.3 |

### 2.10a Stats

| ID | Requirement | Design |
|---|---|---|
| STA-1 | Short Up on Standby, Ready and Error shall open a Stats page and, if listening, stop listening; closing it re-arms through Calibrating when listening was active. The page closes on Back or after 10 s without a press; any other press restarts the timer. | §7.10 |
| STA-2 | The page shall show the session average (or "--"), the high and low of kept breaks, and the kept and miscue counts. With fewer than 5 kept breaks it shall show High, Low and Last instead of a plot; with none it shall say "No breaks yet". | §7.10 |
| STA-3 | From 5 kept breaks it shall plot a trend of the last 64 events: one bar per kept break, oldest to newest, a dashed average line, a mark on the newest, and a red X (black on flint) per miscue in sequence. Bars use goal colors on color displays. No standard deviation shall be shown. | §7.10 |
| STA-4 | Nothing on the page shall overlap or be clipped by the display shape, pockets or the Listening indicator. Emery and gabbro reuse the table colors (rails and pockets; brown ring around a green circle); flint is plain. | §7.10 |
| STA-5 | Session statistics shall remain in memory only and shall be lost on exit. | §9.4 |

### 2.11 Artwork

| ID | Requirement | Design |
|---|---|---|
| ART-1 | New artwork shall follow the Pebble Iconography Style Guide, with SVG and full-resolution PNG for publishing. | §13.2 |
| ART-2 | The app icon shall be a legal 8-ball rack, apex down, on traditional green felt for the store. The menu icon shall be black and white on a transparent background; a simplified rack is allowed at small sizes. | §13.2 |
| ART-3 | Reused artwork shall be Creative Commons licensed and credited. | §13.2 |

### 2.12 Localization

| ID | Requirement | Design |
|---|---|---|
| L10N-1 | The app shall ship in US English with a string-table framework for later languages. | §12 |
| L10N-2 | Text shall use Pebble terminology for watch operations and BCA terminology and dimensions for billiards (APA where BCA is silent), in a formal, professional tone. | §12 |

### 2.13 Infrastructure

| ID | Requirement | Design |
|---|---|---|
| INF-1 | GitHub workflows shall build, test and publish. Pull requests shall be gated on a build and sanity tests; tag-based releases on build, sanity and comprehensive tests. | §14.3 |
| INF-2 | Publishing shall generate store screenshots for every supported platform from a fixed app state. | §14.3 |
| INF-3 | Tests shall be deterministic and run in CI and locally on Linux without AI tools, including host-compiled unit tests and emulator interface tests. | §14.1 |
| INF-4 | A debug build variant with its own UUID shall install beside the release build. | §14.4 |
| INF-5 | The app shall use manifest v2 and declare `WatchMicrophone`. | §9.5 |
| INF-6 | README.md (users), DESIGN.md (developers) and AGENTS.md (AI-assisted development) shall be maintained. | §14.5 |
| INF-7 | Code shall be documented, modular, in Pebble SDK style, and no larger than the requirements need. | §4.5 |

---

## 3. Platform Constraints

Constraints come from the SDK 4.44 documentation and headers, and from measurements with a
design prototype on the SDK emulators (§7.9).

| Platform | Model | Display | Color | App RAM | Local mic capture | Listening indicator (measured) |
|---|---|---|---|---|---|---|
| **emery** | Pebble Time 2 | 200×228 rect | 64 colors | 128 KB | ✓ | Bottom bar, 38 px |
| **gabbro** | Pebble Round 2 | 260×260 round | 64 colors | 128 KB | ✓ | Red dome, about 36 px |
| **flint** | Pebble 2 Duo | 144×168 rect | B&W | 64 KB | ✓ | Bottom bar, 30 px |
| basalt, chalk, diorite | — | — | — | — | Dictation only | — |
| aplite | — | — | — | — | No microphone | — |

### 3.1 Microphone API

- `mic_capture_start()` delivers 16 kHz, signed 16-bit mono PCM to the app task in 320-sample
  (20 ms) frames. The sample pointer is valid only during the callback.
- It requires SDK 4.44, firmware 4.44.3 or later, a foreground watchapp and the
  `WatchMicrophone` permission in a manifest v2 app.
- Only one microphone user at a time. The app does not use dictation, but the system can take
  the microphone; a start then returns `MicCaptureStartErrBusy`.
- Capture stops when the app loses focus, when the system takes the microphone, or when the
  permission is revoked. The `stopped` handler gives the reason; restarting is up to the app.
- The user must allow the microphone on the app's page in the Pebble mobile app; an automatic
  approval policy is not enough. Without it, the start returns
  `MicCaptureStartErrPermissionDenied`. Once synced, the grant works without a phone
  connection.
- `PBL_MICROPHONE` is also defined on dictation-only platforms. Support is tested with
  `defined(PBL_MICROPHONE) && !defined(PBL_SDK_FROZEN)` or by the start result.

### 3.2 No frame timestamps; frames can be dropped

Frames carry no timestamp or sequence number. If the app is slow, frames are dropped once the
two-frame kernel queue is full. One dropped frame removes 20 ms from an interval: at 25 mph on
an 8-ft table, a true 25 mph would read about 20.6 mph. The app therefore processes every frame
locally in bounded time, avoids drawing and flash writes while timing, and cross-checks sample
counts against arrival times (§6.3).

### 3.3 Listening indicator

While the microphone is on, the OS reserves the bottom of the screen. On rectangular displays a
"Listening..." bar shrinks to a corner square after 3 s, but the reserved height does not
change. The square sits at the bottom left (38×38 px on emery, 30×30 px on flint). On gabbro a
red dome stays at the bottom center. The app cannot cover or dismiss the indicator. Only the
right-aligned Down hint sits in the reserved band, so the banner covers it for 3 s and the
square never does (UI-4).

### 3.4 No hardware floating point

The SDK compiles every platform as Cortex-M3 with soft-float. Per-sample processing uses integer
and fixed-point arithmetic.

### 3.5 Accelerometer

- The wrist flick uses the SDK tap service (`accel_tap_service_subscribe()`). It delivers the
  shake events detected by the accelerometer driver and firmware, the same detection that drives
  the OS motion backlight. The app runs no gesture algorithm of its own. A cue stroke is a wrist
  slide rather than a twist, so false triggers are not expected; this is checked in the field
  (E-10).
- Data sampling runs at most 100 Hz, far too coarse to time impacts. Accelerometer data is not
  used in this version.

### 3.6 Emulator

- `pebble emu-mic --file <wav>` feeds audio into the emulated microphone in real time.
  `pebble emu-permission WatchMicrophone --deny|--grant|--reset` simulates refusal and
  revocation.
- The emulator does not model the watch microphone's acoustics, so emulator results are never
  accuracy evidence.

### 3.7 Other limits

- Persistent storage allows at most 256 B per key; writes go to flash and are minimized.
- The resource pack allows at most 256 resources; the app needs fewer than 10.

---

## 4. Architecture

### 4.1 System context

```mermaid
flowchart LR
  subgraph Table["Pool table"]
    CUE["Cue strike"]
    RACK["Rack impact"]
  end
  subgraph Watch["Pebble watch: emery, flint, gabbro"]
    MIC["Microphone<br/>16 kHz PCM, 20 ms frames"]
    ACC["Accelerometer<br/>shake events"]
    APP["Break Speed watchapp, C"]
    PS[("persist<br/>settings, table setup")]
    UI["Display, vibration, backlight"]
  end
  subgraph Phone["Phone: Pebble mobile app"]
    PERM["App permissions<br/>WatchMicrophone"]
    CLAY["Clay settings page"]
    PKJS["PKJS index.js"]
  end
  CUE -. sound .-> MIC
  RACK -. sound .-> MIC
  MIC --> APP
  ACC --> APP
  APP --- PS
  APP --> UI
  PERM -->|grant synced to the watch| APP
  CLAY -->|webviewclosed| PKJS
  PKJS -->|SETTINGS, once per save| APP
```

The watch does all sensing, signal processing, geometry, user interface and statistics. The phone
hosts the settings page and the microphone grant, and is not needed to measure.

### 4.2 Watch modules

```mermaid
flowchart TB
  main["main.c<br/>init and deinit"]
  subgraph App["app"]
    ctl["controller.c<br/>state machine"]
    audio["audio_input.c<br/>capture, frame guard"]
    gest["gesture.c<br/>SDK shake events"]
    fb["feedback.c<br/>vibration, backlight"]
    set["settings.c<br/>persist, AppMessage"]
    ses["session.c<br/>statistics"]
    l10n["l10n.c<br/>string table"]
  end
  subgraph UI["ui"]
    ball["ball_window.c<br/>standby, ready, result, feedback"]
    table["table_window.c<br/>setup"]
    stw["stats_window.c<br/>stats page"]
    theme["theme.c<br/>color roles"]
    layout["layout.c<br/>sections, button rows, round"]
  end
  subgraph Core["core: portable C99"]
    det["break_detect.c<br/>filter, onsets, pairing"]
    geo["table_geometry.c<br/>travel, propagation"]
    spd["speed.c<br/>units, goals"]
  end
  main --> ctl
  ctl --> audio
  ctl --> gest
  ctl --> fb
  ctl --> set
  ctl --> ses
  ctl --> ball
  ctl --> table
  audio --> det
  ctl --> geo
  ctl --> spd
  ball --> layout
  ball --> theme
  ball --> l10n
  table --> layout
  table --> theme
  table --> l10n
  ses --> spd
```

### 4.3 Core interface (MEA-9)

The core has no Pebble dependency and no dynamic allocation. Times are in samples, distances in
millimeters and speeds in mm/s, all integers.

```c
/* break_detect.h: portable impulse-pair detector */
typedef struct {
  uint32_t sample_rate_hz;       /* 16000 on Pebble */
  BdTuning tuning;               /* filter, threshold and hold-off parameters (E-1) */
} BdConfig;

typedef enum { BD_NONE, BD_READY, BD_BREAK, BD_INDETERMINATE } BdEventType;

typedef struct {
  BdEventType type;
  uint64_t first_onset;          /* sample index of the cue strike */
  uint64_t second_onset;         /* sample index of the rack impact */
} BdEvent;

void bd_init(BdDetector *d, const BdConfig *cfg);
void bd_set_window(BdDetector *d, uint32_t min_interval, uint32_t max_interval); /* samples */
BdEvent bd_process(BdDetector *d, const int16_t *samples, size_t count);
void bd_mark_discontinuity(BdDetector *d);   /* a frame drop is suspected */
void bd_reset(BdDetector *d);

/* table_geometry.h */
typedef struct { uint8_t size; uint8_t hpos; uint8_t vpos; } TableSetup; /* h 0..16, v 0..8 */
typedef struct { uint32_t travel_mm; uint32_t propagation_us; } BreakGeometry;
BreakGeometry geo_compute(const TableSetup *setup);

/* speed.h */
uint32_t speed_mm_per_s(const BreakGeometry *g, uint32_t interval_samples, uint32_t rate_hz);
uint8_t speed_display(uint32_t mm_per_s, SpeedUnit unit);   /* rounds, caps at 99 */
GoalBand speed_band(uint8_t displayed, const Goals *goals);  /* compares the shown number */
uint8_t speed_ball(uint8_t displayed);  /* pool ball 1..15 for the shown number, repeating */
```

The headers add small helpers used by the app and tests: `bd_default_tuning()`,
`bd_is_timing()` and `bd_phase()`; `geo_default_setup()`, `geo_validate()`; `speed_window()` (the
pairing window in samples) and `speed_mph_to_mm_per_s()`. Geometry is computed in 1/3200 in, so
the 16ths of the width and 32nds of the length are exact.

### 4.4 Source tree

```
src/c/main.c              Entry point
src/c/app/                controller, audio_input, gesture, feedback, settings, session, l10n, log.h
src/c/ui/                 ball_window, table_window, stats_window, theme, layout
src/c/core/               break_detect, table_geometry, speed, session_stats, stats_plot, stats_layout (portable C99)
src/pkjs/index.js         Clay setup and settings forwarding
src/pkjs/config.js        Clay page definition, About and Credits
src/pkjs/custom-clay.js   Goal units and order on the page
src/pkjs/settings.js      Page values to the SETTINGS message
resources/images/         Menu icon and store icons (generated)
resources/source/         SVG sources
tools/                    Artwork build, Clay page preview, bezel screenshot preview
test/host/                Host C unit tests and the audio regression runner (gcc, no SDK)
test/audio/               Synthetic WAV fixture generator
test/pkjs/                Node and headless-browser tests for the phone side
test/emulator/            Emulator sanity, comprehensive, store-screenshot and layout-review scripts
docs/design/mockups/      Design mockups
docs/historical/          Superseded documents
.github/                  Workflows and setup action
.agents/skills/           Project AI skills
```

Platform differences are confined to `ui/layout.c` and `ui/theme.c`, using `PBL_ROUND`,
`PBL_COLOR` and `PBL_BW`.

### 4.5 Coding conventions (INF-7)

- Pebble SDK C style: `prv_` prefix for static functions, `snake_case`, and one module per header
  with a documented public interface.
- No dynamic allocation in the audio path; the core uses caller-owned structs.
- Comments explain intent and platform constraints, not trivial code.
- Logging uses a `BS_LOG` macro: errors only in release, all levels in debug. Audio sample values
  are never logged (MEA-2).
- No abstractions beyond the core/app boundary.

---

## 5. Behavior and Sequence Diagrams

### 5.1 Launch

```mermaid
sequenceDiagram
  autonumber
  participant W as Watch app
  participant S as Persist
  participant P as PKJS
  W->>S: Load settings and table setup
  W->>W: Show Standby
  W->>W: Open AppMessage for settings
  W->>W: Subscribe to shake events if the flick is enabled
  P-->>P: Ready event, nothing to send
```

### 5.2 Arming and calibration

```mermaid
sequenceDiagram
  autonumber
  actor User
  participant C as Controller
  participant A as Audio input
  participant D as Detector
  participant U as Ball window
  User->>C: Wrist flick or Select
  C->>U: Show Calibrating in yellow
  opt Vibrate on
    C->>User: Long pulse
    C->>C: Wait START_VIBE_GUARD_MS
  end
  C->>A: Start capture
  alt Start succeeded
    loop Every 20 ms frame
      A->>D: Process samples
    end
    D-->>C: Noise floor settled
    C->>U: Show Ready in green
    C->>C: Start the one minute auto standby timer
  else Permission denied
    C->>U: Show the permission error
    C->>User: Double pulse
  else Busy or unavailable
    C->>U: Show the error with its reason
    C->>User: Double pulse
  end
```

The motor is audible to the microphone, so capture never runs while a pulse plays. With
Vibrate on, every start gives the long pulse first, shows Calibrating at once and starts
capture after `START_VIBE_GUARD_MS` (provisional, 700 ms, E-13); the 0.5 s Calibrating minimum
counts from the capture start. A stop during that delay cancels the pending start, gives the
short pulse (which cancels the long one) and returns to Standby. A start error found after the
delay gives the double pulse. With Vibrate off, capture starts immediately.

Calibrating lasts at least 0.5 s and at most 2 s, ending when the noise floor moves less than
1/16 over a frame. These values are provisional (E-4).

### 5.3 Break detection

```mermaid
sequenceDiagram
  autonumber
  participant A as Audio input
  participant D as Detector
  participant C as Controller
  participant G as Geometry and speed
  participant F as Feedback
  participant U as Ball window
  loop Every 20 ms frame
    A->>A: Compare sample count with arrival time
    opt Drop suspected
      A->>D: Mark discontinuity
    end
    A->>D: Process samples
  end
  D-->>C: Impulse pair found
  C->>A: Stop capture
  C->>G: Speed from interval and table setup
  C->>F: Long vibration (valid) or double (indeterminate), and backlight
  C->>U: Slide in the break result from the right
```

The detector only reports pairs inside the 5–40 mph window (§6.3). A pair spoiled by a suspected
drop is shown as "--". A pair outside 5–40 mph is ignored silently: capture restarts without a
pulse and listening continues.

### 5.4 Review, Keep, Miscue and Discard

```mermaid
sequenceDiagram
  autonumber
  actor User
  participant U as Ball window
  participant S as Session
  participant C as Controller
  U->>U: Start the auto keep timer
  alt Select Keep, flick, or timeout with a speed
    U->>S: Add the break to the statistics
    U->>U: Show Kept briefly
  else Down Miscue
    U->>S: Count a miscue
    U->>U: Show Miscue briefly
  else Back Discard, or Select Retry, flick or timeout with no reading
    U->>U: Discard
  end
  U->>C: Review finished
  C->>U: Slide in Standby from the left
  opt Review ended with a wrist flick or Retry
    C->>C: Long pulse, then restart capture through Calibrating (§5.2)
  end
```

### 5.5 Table setup

```mermaid
sequenceDiagram
  autonumber
  actor User
  participant B as Ball window
  participant C as Controller
  participant T as Table window
  participant S as Persist
  User->>B: Down Table
  B->>C: Setup requested
  C->>C: Stop capture if listening
  C->>T: Push the table window without changing setup
  loop While buttons are pressed
    User->>T: Short press steps, hold reverses axis or selects previous size
    T->>S: Save changed size or placement
    T->>T: Redraw and restart the idle timer
  end
  User->>T: Back, or 5 s idle
  T->>C: Pop the window, status slides in from the left
  C->>C: Restart capture if the user had armed it
```

### 5.6 Focus loss and permission changes

```mermaid
sequenceDiagram
  autonumber
  participant OS as PebbleOS
  participant A as Audio input
  participant C as Controller
  participant U as Ball window
  OS-->>A: Stopped by focus loss or interruption
  A->>C: Capture lost
  C->>U: Show Standby and remember the armed state, no pulse
  OS-->>C: Focus regained
  C->>C: Long pulse, then start capture again if still armed (§5.2)
  OS-->>A: Stopped because the permission was revoked
  A->>C: Permission revoked
  C->>U: Show the permission error and give the double pulse
```

Focus loss gives no pulse: the OS alert is already vibrating. Table setup or the Stats page
opening while listening stops capture with the short pulse; closing it re-arms with the long pulse.

### 5.7 State machine

```mermaid
stateDiagram-v2
  [*] --> Standby
  Standby --> Calibrating: flick or Select
  Standby --> Error: start failed
  Error --> Calibrating: flick or Select
  Calibrating --> Ready: noise floor settled
  Calibrating --> Standby: flick or Select
  Ready --> Standby: Back or flick or Select or one minute idle
  Ready --> Review: break detected
  Ready --> Error: permission revoked
  Review --> Feedback: Keep or Miscue or timeout
  Review --> Standby: Discard, or timeout with no reading
  Review --> Calibrating: flick or Retry with no reading
  Feedback --> Standby: after ordinary review
  Feedback --> Calibrating: after flick Keep feedback
  Ready --> Setup: Down Table
  Standby --> Setup: Down Table
  Setup --> Calibrating: Back or idle, was armed
  Setup --> Standby: Back or idle, was not armed
  Standby --> [*]: Back
  Error --> [*]: Back
```

The microphone is on only in Calibrating and Ready, and with Vibrate on only after the start
pulse and `START_VIBE_GUARD_MS` (the screen shows Calibrating during that delay). Every
transition into Calibrating gives the long pulse. Every transition from Calibrating or Ready to
Standby gives the short pulse, except focus loss (none) and a break (§8.4); a transition to
Error gives the double pulse. Focus loss returns to Standby and remembers
the armed state (§5.6). An indeterminate result that is discarded skips Feedback.

---

## 6. Measurement Method

### 6.1 Principle (MEA-4)

```
speed = travel / (interval − propagation delay)
```

- **Interval**: second onset minus first onset, in samples (62.5 µs each).
- **Travel**: from the cue ball's center at its start position to contact with the apex ball,
  that is, the center-to-center distance minus one ball diameter.
- **Propagation delay**: for a watch on the shooter, the rack impact is farther away than the cue
  strike, so its sound arrives later. Uncorrected, readings are low.

The result is the average speed over the travel.

### 6.2 Signal chain (MEA-3)

```mermaid
flowchart LR
  pcm["PCM 16 kHz<br/>int16"] --> hpf["High-pass filter<br/>first-order IIR, Q15"]
  hpf --> env["Envelope<br/>rectify and smooth"]
  env --> nf["Noise floor<br/>slow tracker while quiet"]
  env --> det["Onset detector<br/>envelope over k times floor"]
  nf --> det
  det --> ref["Onset refinement<br/>first sample over threshold"]
  ref --> pair["Pairing<br/>window from geometry"]
  pair --> out["BdEvent"]
```

1. **High-pass filter**: removes DC, handling noise and low-frequency rumble. One
   multiply-accumulate per sample in Q15.
2. **Envelope**: rectified signal with a short attack and longer release.
3. **Noise floor**: tracked slowly while no impulse is active. Calibrating lasts until this
   estimate settles (E-4).
4. **Onset detection**: an impulse starts when the envelope exceeds a multiple of the noise
   floor and an absolute minimum. A hold-off ignores the ring-down.
5. **Onset refinement**: the onset is the first sample whose filtered magnitude crossed the
   threshold since the envelope was last below half of it, so the envelope's rise time does not
   delay the onset.
6. **Pairing**: after a cue strike, a rack impact is accepted only inside the window derived from
   the travel distance and the 5–40 mph limits (§6.3). An impulse sooner than the window is
   ignored and the cue strike kept; once the window has passed, the next impulse becomes the
   new cue strike.

The threshold is computed once per frame from the noise floor. The parameters are provisional
starting values in `bd_default_tuning()`, to be replaced from labeled recordings (E-1):

| Parameter | Provisional value |
|---|---|
| High-pass cutoff | About 1 kHz (pole 22124 in Q15) |
| Envelope attack, release | Shift 1; shift 6 (about 4 ms) |
| Noise-floor tracking | Shift 11 (about 128 ms) |
| Threshold | 8 × noise floor, at least 1000 (filtered units) |
| Hold-off | 20 ms |
| Calibration | 0.5 s minimum, 2 s maximum (E-4) |

On the synthetic fixtures (§14.1) every expected break is found, with onset errors up to
0.3 ms. This checks the software only; it is not accuracy evidence.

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

### 6.5 Error budget at 25 mph, 8-ft table (MEA-6)

At 25 mph, 1 mph is about 3.8 ms of interval, or 4 % of the distance.

| Source | Magnitude | Treatment |
|---|---|---|
| Sample resolution | 0.06 ms | Negligible |
| Onset jitter (two onsets) | Unknown | Must stay well below 1 ms (E-1, E-3) |
| Propagation delay | 3.1 ms (0.8 mph) | Corrected |
| Ball halfway between vertical steps | up to ±0.8 mph | Accepted; consistent within a session |
| Ball halfway between horizontal steps, near a rail | up to ±0.5 mph | As above |
| Table-to-table variation in one nominal size | up to about ±3 % | Systematic for a given table |
| Dropped frame | −4.4 mph | Reported as "--" when detected |
| Cloth speed, spin | ≤ 0.2 mph | Omitted |

Results are consistent within a session when the cue ball is on or near a marked position and no
frame is dropped. Absolute accuracy near 1 mph also needs onset jitter under about 1 ms.

### 6.6 Accelerometer

Not used. A later optional module could classify the watch position or confirm a stroke without
changing the detector (§17).

---

## 7. User Interface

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

### 7.3 Standby and Ready screen (RDY-5 … RDY-8)

| Element | Content |
|---|---|
| Circle | `S`, `C`, `R` or `E` |
| Left of the circle | State label |
| Select hint | "Begin" in Standby, "Cancel" while listening, "Retry" in Error |
| Up hint | "Stats" |
| Down hint | "Table" |
| Info line | "Last 24 MPH", hidden until a break is kept |
| Bottom line, microphone off | "Flick wrist to begin" when enabled; otherwise blank; error guidance in the Error state |
| Clock | "21:34" or "9:34 PM", from `clock_is_24h_style()` |

### 7.4 States and errors (RDY-2, RDY-9)

| State | Letter | Stripe | Info line | Bottom line |
|---|---|---|---|---|
| Standby | S | Blue | Last speed | "Flick wrist to begin" when enabled; otherwise blank |
| Calibrating | C | Yellow | — | OS indicator |
| Ready | R | Green | Last speed | OS indicator |
| Error: permission | E | Red | "Microphone not allowed" | "Allow it in the Pebble app" |
| Error: busy | E | Red | "Microphone busy" | "Flick wrist to retry" / "Press Select to retry" |
| Error: not supported | E | Red | "Not supported" | "Update the watch firmware" |

### 7.5 Break result screen (BRK-1, BRK-3, BRK-8)

| Element | Content |
|---|---|
| Circle | "9", "27", "99" (cap) or "--" |
| Unit | "MPH" or "km/h", bottom-right of the circle; hidden with "--" |
| Quality label | Excellent, Average, Fair or Poor; empty without goals; "No reading" with "--". Left of the circle; on gabbro above the stripe, where the Back hint takes its place |
| Ball | Color and solid or striped style of the ball with that number; goal color when a goal applies; black stripe with "--"; always a black stripe on flint |
| Select hint | "Keep"; "Retry" with "--" |
| Back hint | "Discard" ("Skip" on flint), level with Back: top left on rectangular displays, left of the circle on gabbro |
| Down hint | "Miscue" |
| Info line | "Avg 22  Hi 27  Lo 14", beside the Back hint; on gabbro under the clock, below the quality label |
| Bottom line | "12 breaks · 1 miscue" |

The ball and goal are chosen from the displayed whole number, so the color always agrees with the
number shown. For example, without goals 9 is a yellow stripe and 19 a purple solid; with goals a
Poor 9 is a maroon stripe and an Average 20 an orange solid.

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

### 7.7 Feedback screens (BRK-7)

- **Kept**: green stripe, check mark in the circle, "Kept", updated statistics.
- **Miscue**: red stripe, "X" in the circle, "Miscue", updated miscue count.

Each shows for 1 s, then Standby slides in from the left. A flick Keep then starts calibration.

### 7.8 Buttons and animation (RDY-10, BRK-5, TBL-5, UI-6)

| Screen | Up | Select | Down | Back |
|---|---|---|---|---|
| Standby, Ready, Error | Stats | Begin / Cancel listening; Retry in Error | Table: open setup unchanged | Stop listening; otherwise exit |
| Table setup | Next size; hold: previous | Step horizontal; hold: reverse direction | Step vertical; hold: reverse direction | Return |
| Break result | Reserved | Keep (Retry with "--": discard and re-arm) | Miscue | Discard |
| Feedback | — | — | — | — |

Long Up is reserved outside table setup. Stats ignores Up. A detected break slides in from the right; every return to
Standby/Ready slides in from the left; table setup opens with the standard window push. No
animation runs while a break is being timed.

### 7.10 Stats page (STA-1…STA-5)

Opened by Up from Standby, Ready or Error (`ui/stats_window.c`). Geometry comes from the portable
`core/stats_layout.c` and is unit-tested for overlaps, the display shape and the pockets;
`core/stats_plot.c` computes the bars. The session history is `core/session_stats.c`: totals plus a
ring of the last 64 events (a `uint16_t` speed in mm/s per kept break, 0 for a miscue; about
130 B).

- **Frame.** Emery: green cloth with wood rails and six pockets, no separators. Gabbro: a 10 px
  brown ring around the green circle. Flint: plain black or white.
- **Plot.** Axis range from the low and high (rounded to even values, minimum span 4, average
  included). A bar is one unit wide, a miscue two; the pitch grows to 8 px for few events. Bars:
  Excellent white, Average mint green, Fair yellow, Poor bright red (this page only; the result
  screen keeps maroon); white when no goals apply; black on flint. The average line is yellow and
  dashed, drawn dark where it crosses a bar (one pass over the bars). The newest event has a small
  marker below the axis. A miscue is a red X (flint: black, 1 px) with a white halo, centered in
  its slot and drawn after the bars so neighbors never clip it.
- **Fewer than 5 kept breaks:** High, Low and Last columns; no breaks: "No breaks yet".
- **Buttons.** Back closes; every other press restarts the 10 s timer.

Physical colors and flint X legibility are checked on hardware (§16).

### 7.9 Mockups

Rendered at 2× on the SDK 4.44 emulators by a non-functional prototype with static data. They
define layout and color roles; the prototype is not in the repository. The implemented screens
retain that visual baseline, with the v1.2 Discard and direction hints described above. The
stripe height and the hint rows of §7.2 supersede the mockups' geometry.
`test/emulator/run.py` captures the real screens on every platform, and
`test/emulator/layout_review.py` places every ball screen in the watch bezel.
- Ready and Calibrating show the real OS Listening indicator.
- The emery emulator applies display-color correction, so yellow looks pale and orange
  salmon-colored (E-8).
- The ½ and ¾ characters render in the system Gothic fonts on all three platforms.

**Emery**

![Emery status screens](docs/design/mockups/emery-status.png)
![Emery break result screens](docs/design/mockups/emery-break.png)
![Emery table setup screens](docs/design/mockups/emery-table.png)

**Gabbro**

![Gabbro status screens](docs/design/mockups/gabbro-status.png)
![Gabbro break result screens](docs/design/mockups/gabbro-break.png)
![Gabbro table setup screens](docs/design/mockups/gabbro-table.png)

**Flint**

![Flint status screens](docs/design/mockups/flint-status.png)
![Flint break result screens](docs/design/mockups/flint-break.png)
![Flint table setup screens](docs/design/mockups/flint-table.png)

The settings page is in §9.1.

---

## 8. Sensors, Feedback and Power

### 8.1 Microphone lifecycle and privacy (MEA-1, MEA-2)

- Capture runs only in Calibrating and Ready. It stops for setup, review, Standby, errors and exit.
- `audio_input` keeps nothing beyond the current frame. The detector keeps only filter state,
  envelope, noise floor and onset indices.

### 8.2 Restart and auto-standby (RDY-4)

- After focus loss or an interruption, the app keeps the armed state and restarts capture when
  focus returns (`app_focus_service`).
- After the permission is revoked, it shows the permission error and does not retry by itself.
- After 1 minute in Ready without a break, capture stops and the app returns to Standby. The
  timer starts each time Ready is entered. `AUTO_STANDBY_S` is a compile-time constant. The
  stop gives the short pulse.
- Every start goes through one path in the controller that gives the long pulse and, with
  Vibrate on, starts capture after `START_VIBE_GUARD_MS` (§5.2).

### 8.3 Wrist flick (RDY-3)

`gesture.c` subscribes to shake events while the flick is enabled and a Standby, Calibrating,
Ready, Error or Break result screen is shown. Status-screen events toggle listening; result-screen
events keep and re-arm. Events during setup and feedback are ignored, without a pulse. If
field use shows false triggers from cue strokes (E-10), the setting's default becomes Off.

The motor might read as a shake and toggle listening in a loop. Shakes within
`GESTURE_DEBOUNCE_MS` (provisional, 800 ms, longer than the long pulse; E-13) of the last
accepted flick or of the last vibration are dropped.

### 8.4 Vibration and detection feedback (RDY-11, BRK-4)

Standard SDK patterns only, no custom `VibePattern`. `feedback.c` has one entry point per
meaning and honors the Vibrate setting (`VIBRATE`, default on); it logs one line per pulse
(`vibe long`, `vibe short`, `vibe double`).

| Pattern | Call | Meaning | Events |
|---|---|---|---|
| Long | `vibes_long_pulse()` | Recording started, or a valid break | Start by flick or Select; re-arm after a result (flick or Retry); restart after table setup or Stats closes or focus returns while armed; valid break |
| Short | `vibes_short_pulse()` | Recording stopped normally | Stop by flick, Select or Back; 1-minute auto-standby; table setup or Stats opened while listening |
| Double | `vibes_double_pulse()` | Failure | A start fails; permission revoked while listening; indeterminate result ("--") |

No pulse: a stop caused by focus loss, flicks the app ignores (setup, feedback, flick off),
speeds outside 5–40 mph (ignored, listening continues) and leaving the app from Standby or
Error. `light_enable_interaction()` runs on every detection, honoring the user's backlight
settings, even when Vibrate is off.

The app never vibrates while capture runs: the microphone hears the motor. Stops, breaks and
errors turn capture off first. For starts see §5.2: pulse, then `START_VIBE_GUARD_MS`
(provisional, 700 ms; the SDK does not publish the pattern lengths), then capture. The short
pulse calls `vibes_cancel()` first, so a stop during the delay is the latest thing felt.

### 8.5 Power

- The microphone is the main consumer. It runs only while listening, and auto-standby limits idle
  listening to 1 minute. Measured drain is E-5.
- Shake events are cheap; no accelerometer data stream is used.
- The display is redrawn only on state changes, the minute tick and animations, never per frame.

---

## 9. Configuration, Messaging and Persistence

### 9.1 Settings page (PH-1, BRK-2, BRK-3, BRK-6)

| Section | Control | Key | Default |
|---|---|---|---|
| Intro | "Settings are saved on your watch. Measuring needs no phone connection." | — | — |
| Measurement | Units: Miles per hour (MPH), Kilometers per hour (km/h) | `UNITS` | MPH |
| Goals | Intro: "Optional. Leave a goal blank to skip it." | — | — |
| | Excellent at or above (MPH): "Green" | `GOAL_EXC` | Blank |
| | Fair below (MPH): "Yellow" | `GOAL_FAIR` | Blank |
| | Poor below (MPH): "Maroon" | `GOAL_POOR` | Blank |
| Controls | Flick wrist to start and stop listening: "Pressing Select always works." | `FLICK` | On |
| | Vibrate: "Buzz when listening starts or stops and when a break is detected." | `VIBRATE` | On |
| | Keep a result automatically after: Never, 1, 5, 10, 15, 30 seconds, 1 minute | `REVIEW_S` | 15 seconds |
| About | Version, MIT license, © Edward Sandor, repository link, privacy note, "a training aid, not a measuring instrument" | — | — |
| Credits | Libraries, artwork and references (§13) | — | — |

- Goal labels show the selected unit. Changing Units converts the goal values on the page at
  once, rounded to whole units, through a small Clay custom function.
- Goals are whole numbers from 1 to 60. Among the goals that are set, Poor < Fair < Excellent.
- The page is bundled with no remote assets.

The page as built, rendered with Clay 1.1.0 by `tools/clay_preview.js`:

![Settings page](docs/design/mockups/settings.png)

### 9.2 AppMessage keys

| Key | Type | Description |
|---|---|---|
| `UNITS` | uint8 | 0 MPH, 1 km/h |
| `GOAL_EXC`, `GOAL_FAIR`, `GOAL_POOR` | uint8 | Whole units in the selected unit; 0 = not set |
| `FLICK` | uint8 | 0 off, 1 on |
| `REVIEW_S` | uint8 | Auto-keep seconds; 0 = never |
| `VIBRATE` | uint8 | 0 off, 1 on |

One message, SETTINGS, goes from the phone to the watch. The watch sends nothing.

### 9.3 Transfer policy (PH-2)

PKJS sends SETTINGS only on `webviewclosed` after a save. Nothing is sent at launch; the watch
uses its persisted copy.

### 9.4 Persistent storage (SET-4, BRK-8)

| Key | Size | Content | Written |
|---|---|---|---|
| 1 `PERSIST_VERSION` | 1 B | Schema version | First run or migration |
| 2 `PERSIST_SETTINGS` | ≤ 8 B | Settings (§9.2) | On SETTINGS, if changed |
| 3 `PERSIST_TABLE_LEGACY` | 3 B | Previous 9-position horizontal grid | Read only for upgrade |
| 4 `PERSIST_TABLE` | 3 B | Size, horizontal, vertical | After each setup change |

When key 4 is absent, valid legacy positions from key 3 are loaded with the horizontal index
doubled, preserving the physical placement. Key 4 takes precedence on subsequent launches.
Failed table reads and writes are logged; a failed write is not treated as saved.

`vibrate` is the last field of the settings struct. A blob written before it existed is
shorter; the defaults are loaded first, so the field stays on and the other settings are kept.
`PERSIST_VERSION` is therefore unchanged.

Audio, results and statistics are never persisted.

### 9.5 Manifest and permission (INF-5)

```json
"pebble": {
  "usesPermissions": ["WatchMicrophone"]
}
```

Manifest v2 is the SDK default; `manifestVersion` 1 is never set, because the phone never allows
the microphone for it. Denial and revocation are reported by the API and shown as the permission
error. `package.json` declares the permission.

---

## 10. Significant APIs

| API | Use |
|---|---|
| `mic_capture_start/stop/is_active` | Audio capture (§3.1) |
| `layer_get_unobstructed_bounds` | Listening-indicator layout (§7.2) |
| `accel_tap_service_subscribe` | Wrist flick (§8.3) |
| `app_focus_service_subscribe_handlers` | Restart after focus loss (§8.2) |
| `vibes_long_pulse`, `vibes_short_pulse`, `vibes_double_pulse`, `vibes_cancel`, `light_enable_interaction` | Vibration and detection feedback (§8.4) |
| `app_timer_register` | Start guard delay (§5.2) and flick debounce (§8.3) |
| `clock_is_24h_style`, `tick_timer_service_subscribe` | Clock |
| `window_long_click_subscribe` | Long Select |
| `PropertyAnimation`, `window_stack_push` | Slides (§7.8) |
| `persist_*` | Settings and table setup (§9.4) |
| `app_message_*` | SETTINGS (§9.2) |
| `i18n_get_system_locale` | String table (§12) |
| `time_ms` | Frame-continuity guard (§6.3) |
| PKJS: Clay, `Pebble.sendAppMessage` | Settings page and forwarding |

---

## 11. Resource Analysis

### 11.1 Memory

| Item | Measured (SDK 4.44 emulators) |
|---|---|
| Code | Release text: 14,568 B emery, 14,476 B flint, 14,540 B gabbro (`arm-none-eabi-size`, v1.2) |
| Static data | 248 B data, 304 B bss; detector state under 256 B |
| Frame buffer | None; frames are processed in the callback |
| Heap | Under 2 KB peak, including two ball windows and the table window |
| Microphone service | About 644 B of the app heap, held from the first capture until exit |

flint (64 KB for code and heap) is the binding constraint. Per-frame CPU and hardware figures
remain E-9.

### 11.2 CPU per frame

A 320-sample frame needs about one multiply-accumulate, one rectify-and-smooth and one compare
per sample: a few thousand cycles, far below 1 % of the 20 ms frame period (E-9). While a pair
is being timed, the app avoids drawing and flash writes (§3.2).

### 11.3 Power

See §8.5.

---

## 12. Localization (L10N-1, L10N-2)

- Watch strings live in a `l10n.c` table keyed by string ID and selected with
  `i18n_get_system_locale()`. US English is the only language. flint abbreviations are separate
  entries.
- Pebble terms: Select, Back, Up, Down, Pebble app.
- BCA billiards terms: head string, foot spot, kitchen, rack, miscue, diamond.
- Clay page strings live in `config.js`.

---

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

---

## 14. Verification, Infrastructure and Release

### 14.1 Tests (INF-3)

| Level | Tooling | Scope | Status |
|---|---|---|---|
| Host unit (C) | `make -C test/host`; gcc, no SDK | Detector on synthetic signals (impulse pairs, noise, clipping, discontinuities, re-triggers, calibration); geometry against §6.4; units, rounding, 99 cap; goal bands; ball sequence | Implemented |
| Audio regression | `make -C test/host corpus` | Detection rate, onset error and reading on labeled WAVs: 15 synthetic fixtures now; recordings with E-1 (`LABELS=`) | Implemented |
| Phone side | `node test/pkjs/settings.test.js`; `python3 test/pkjs/clay_selftest.py` | SETTINGS conversion and validation (including `VIBRATE`); the Vibrate toggle on the page; goal unit conversion and order on the Clay page | Implemented |
| Emulator sanity | `python3 test/emulator/run.py`; `--release-smoke` | Launch; Up opens Stats and Back returns; Up while listening stops listening and resumes after Back; Select arms and cancels; Calibrating to Ready; synthetic breaks show the expected speed; Keep, Miscue, Back Discard and auto-keep return to Standby; result flick keeps and re-arms; 5–40 mph limits; Table opens unchanged, holds reverse axes or select previous size, arrows swap sides, cue ball touches the head rail, edits survive relaunch; wrist flick; one vibration of the right kind for each start and stop path (Select, flick, Back, setup open and close, result re-arm, valid break, permission denied and revoked), none for focus loss, ignored flicks, out-of-range speeds and leaving from Standby; capture starts only after the start pulse and guard delay; Select during the delay cancels the start; two flicks inside the debounce window toggle once; permission denied and revoked; Back stops listening or exits Standby/Error; screenshot colors on all platforms; release build launch and arm | Implemented |
| Emulator comprehensive | `run.py --tier comprehensive` | Plus Stats timeout and trend plot, goals and solid balls, km/h, every table size at the default and two corner positions, focus loss, flick off, Vibrate off (no pulses, immediate capture, backlight on). Auto-standby's short pulse is not covered: the timeout is 60 s and is not shortened for tests | Implemented |
| Store screenshots | `python3 test/emulator/store_screenshots.py` | Four screens per platform from a fixed state | Implemented |
| Layout review | `python3 test/emulator/layout_review.py [--guides]`; Pillow | Every ball screen per platform, placed in the watch bezel art with the button centers marked (§7.2); reviewed by eye, not a gate | Implemented |

- **Audio sources.** Synthetic WAV fixtures from a committed generator with fixed seeds;
  Creative Commons break recordings as references, credited in CREDITS.md; and, once a prototype
  exists, real breaks recorded by the developer on a physical table.
- **Recordings** are made with a separate recorder, never by the app, with the consent of
  everyone audible, and stored with their license. Whether they are committed is decided with E-1.
- The emulator suites drive the debug build, whose screens equal release, through buttons,
  `emu-tap`, `emu-mic`, `emu-permission`, AppMessage and the REPL, and check its log and
  screenshot colors. Emulator frame timing jitters more than hardware, so a break that reads
  "--" is replayed once.
- The emulator reads the drop fixture as a valid break, so the double pulse for "--" and the Retry re-arm are not covered there. The emulator cannot feel or hear the motor. The vibration tests check the software path (log
  order and kind) only, not pickup by the microphone (E-13).
- No AI tool is part of any test, gate or runtime path.

### 14.2 Physical verification (BAS-4)

Accuracy figures require this protocol on hardware:
1. A reference interval from an independent method: high-speed video (≥ 240 fps) of the cue ball
   crossing marked lines, or two microphones at the cue ball and the rack.
2. Each table size, representative positions, the watch on the shooter, and at least three
   players across the speed range.
3. Records of the watch reading, the reference, the room, the cloth, and firmware and app
   versions.
4. A published summary of mean error, spread, and detection and false-trigger rates.

### 14.3 GitHub workflows (INF-1, INF-2)

| Workflow | Trigger | Jobs | Status |
|---|---|---|---|
| `build.yml` | Pull request, push, `v*` tag, manual | Build release and debug; verify package identities and the microphone permission; host and phone-side tests; emulator sanity and release smoke per platform; a stable `sanity` gate | Implemented |
| `build.yml`, tags | `v*` tag | GitHub release; comprehensive emulator tests per platform; release gate; store screenshots per platform; App Store publication through OIDC (`vars.APPSTORE_APP_ID`, environment "Pebble Appstore"), with a manual-publishing issue on failure | Implemented, not yet run in CI |
| `copilot-setup-steps.yml` | Manual, or on change | Provision the SDK for cloud agents | Implemented |

Manual runs (`workflow_dispatch`) are a test tool. The inputs are `sanity` (default on), `comprehensive` (default off) and `platforms` (comma or space separated, empty or `all` for every `targetPlatforms` entry); `tools/ci_matrix.py` turns them and the event into the job matrices, and `test/tools/test_ci_matrix.py` tests it. A manual run never reaches `release`, `store-screenshots` or `publish`. When sanity is off or platforms are narrowed, the summary job reports as `sanity (partial)`, so it cannot satisfy the required `sanity` check. Manual runs use their own concurrency group (the run ID is appended), so several can run side by side.

Workflows pin pebble-tool 5.2.0 and SDK 4.44 through `tools/setup_env.sh`, which `.github/actions/setup-pebble` runs.

### 14.4 Build variants (INF-4)

```bash
pebble build                    # release: build/break-speed.pbw
pebble build -- --mode=debug    # debug:   build/break-speed-debug.pbw
```

| Aspect | Release | Debug |
|---|---|---|
| UUID | From `package.json` | `ca45738d-d925-4a21-926a-4f23dd10ba4d` (in `wscript`) |
| Display name | Pool Break Speed | Pool Break Speed Debug |
| Define | — | `BREAKSPEED_DEBUG=1` |
| Optimization | SDK default (`-Os`) | `-Og -g` |
| Logging | Errors | All levels, never audio samples |
| Distribution | Published | Local only |

No separate store-capture mode is needed: store screenshots use the debug build, whose screens
equal release, with a fixed clock and default settings (§14.3). The result screenshots show
synthetic 12 and 17 MPH breaks, with goals unset.

### 14.5 Documentation (INF-6)

- `README.md`: overview, permission setup, use, privacy, accuracy and observer notes.
- `DESIGN.md`: this document, kept as an as-built record.
- `CREDITS.md`, `LICENSE`: attribution and license.
- `AGENTS.md`, `.agents/skills/`: procedures for AI-assisted development: local testing and
  debugging, emulator management, detector tuning and calibration, the Clay page, artwork,
  design refinement and version bumps.
- `docs/historical/`: superseded documents.

---

## 15. Risk Register

| ID | Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|---|
| R-1 | Dropped frames corrupt an interval undetected | Medium | High | Local bounded processing; no drawing while timing; frame guard; "--" when suspected (E-2) |
| R-2 | Microphone response, gain control or clipping blurs onsets | Unknown | High | Hardware characterization (E-3); first threshold crossing, not the peak |
| R-3 | The cue strike is too quiet against room noise | Medium | High | High-pass filter; adaptive floor; field data (E-6) |
| R-4 | A cue stroke triggers the shake gesture | Low | Medium | Gesture only on status screens; field check (E-10); default Off if needed |
| R-5 | Neighboring tables produce false pairs | Medium | Medium | 5–40 mph window; Standby; Miscue; documented limitation for loud rooms (E-6) |
| R-6 | Microphone drain is too high | Medium | Medium | Standby at launch; 1-minute auto-standby (E-5) |
| R-7 | The user does not allow the microphone on the app's page | Medium | High | Error text; README setup step |
| R-8 | Firmware older than 4.44.3 | Medium | High | "Not supported" error with an update hint |
| R-9 | The motor is heard by the microphone during calibration | Medium | High | Capture starts only after the start pulse and `START_VIBE_GUARD_MS`; other pulses play with capture off (E-13) |
| R-10 | The motor reads as a shake and re-triggers the flick | Medium | Medium | `GESTURE_DEBOUNCE_MS` window after each flick and vibration (E-13) |

---

## 16. Open Items

No product decisions are open. These items need measurement or data:

| ID | Item | Affects |
|---|---|---|
| E-1 | Collect labeled recordings; choose the filter, threshold and hold-off parameters; decide whether recordings are committed | §6.2, §14.1 |
| E-2 | Show on hardware that the frame guard detects drops; measure the drop rate | §6.3, R-1 |
| E-3 | Characterize the watch microphone and the onset jitter of cue strikes and rack impacts | §6.5, R-2 |
| E-4 | Noise-floor settling time, which sets the Calibrating duration | §5.2 |
| E-5 | Microphone power draw on each platform; confirm the 1-minute auto-standby | §8.5, R-6 |
| E-6 | False-trigger and missed-break rates in a busy pool hall; revisit the 5 mph minimum | R-3, R-5 |
| E-7 | Verify table dimensions against the current BCA equipment specification | §6.4 |
| E-8 | Tune stripe, cloth and text colors on hardware | §7.1 |
| E-9 | Measure per-frame CPU and heap on flint hardware (emulator sizes are in §11.1) | §11 |
| E-10 | Shake-gesture false triggers during cue strokes; confirm the flick default | §8.3, R-4 |
| E-11 | Confirm the Listening-indicator heights on hardware (emulator: 38, 30, about 36 px) | §3, §7.2 |
| E-12 | Confirm the button rows on hardware, for example from a photo of each watch showing a test pattern (emulator art: emery 40/112/188, flint 23/85/145, gabbro Up and Down about 24° from the center line) | §7.2 |
| E-13 | On hardware: set `START_VIBE_GUARD_MS` (provisional 700 ms) and `GESTURE_DEBOUNCE_MS` (provisional 800 ms); confirm the Calibrating noise floor is unchanged by the start pulse and that the motor does not re-trigger the flick; confirm the three patterns are easy to tell apart on the wrist while holding a cue | §5.2, §8.3, §8.4, R-9, R-10 |
| E-14 | Check the Stats page on hardware: bar and X colors (bright red Poor, mint, yellow), flint 1 px X legibility, 10 s timeout feel, Up while listening | §7.10 |

---

## 17. Future Enhancements

| Enhancement | Extension point |
|---|---|
| Snooker, carom and regional tables | Table dimensions in `table_geometry`; rack drawing per game |
| Long-term statistics and export | `session.c` persistence; a phone-side history |
| Multiple players or coach mode | Session keyed by player; requires a new navigation design |
| Watch-position detection from the accelerometer | Optional core module (§6.6) |
| Configurable auto-standby | One Clay select and one SETTINGS key |
| Other devices | The portable core (§4.3) |

---

## 18. References

1. Pebble developer documentation, Microphone — https://developer.repebble.com/guides/events-and-services/microphone/
2. PebbleOS reference, Local microphone capture — https://developer.repebble.com/pebbleos/docs/reference/local-microphone/
3. Pebble developer documentation: Accelerometer, Unobstructed Area, AppMessage — https://developer.repebble.com
4. Pebble Iconography Style Guide — https://github.com/pebble-dev/iconography/blob/master/STYLE-GUIDE.md
5. Billiard Congress of America, equipment specifications — https://bca-pool.com
6. D. G. Alciatore, technical proofs on ball–cloth friction — https://billiards.colostate.edu
7. `@rebble/clay` — https://github.com/pebble-dev/clay
8. Pebble PushTo Tool — https://github.com/ewsandor/Pebble-PushTo-Tool
9. Pebble Chess Viewer — https://github.com/ewsandor/Pebble-Chess-Viewer
10. PebbleOS — https://github.com/coredevices/pebbleos (`pebble/emscripten/shell.html` emulator frames and buttons; `pebble/applib/ui/action_bar_layer.c` action bar icon positions)
