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

This file is the index. Each section below is its own file under [docs/design/](docs/design/) and
keeps its section number, so references such as "§7.2" or "DESIGN.md §5.7" name a file here.
Read the section you need, not the whole design. Sections 2, 4, 5, 6 and 7 have a section index
(`NN_00-…`) that links one file per subsection.

1. [Purpose and Scope](#1-purpose-and-scope) (below)
2. [Requirements](docs/design/02_00-requirements.md)
    - [2.1 Basic](docs/design/02_01-basic.md)
    - [2.2 Hardware](docs/design/02_02-hardware.md)
    - [2.3 Dependencies](docs/design/02_03-dependencies.md)
    - [2.4 Measurement](docs/design/02_04-measurement.md)
    - [2.5 Table setup](docs/design/02_05-table-setup.md)
    - [2.6 User interface](docs/design/02_06-user-interface.md)
    - [2.7 Standby and Ready](docs/design/02_07-standby-and-ready.md)
    - [2.8 Break result](docs/design/02_08-break-result.md)
    - [2.9 Table setup screen](docs/design/02_09-table-setup-screen.md)
    - [2.10 Phone](docs/design/02_10-phone.md)
    - [2.10a Stats](docs/design/02_10a-stats.md)
    - [2.11 Artwork](docs/design/02_11-artwork.md)
    - [2.12 Localization](docs/design/02_12-localization.md)
    - [2.13 Infrastructure](docs/design/02_13-infrastructure.md)
3. [Platform Constraints](docs/design/03-platform-constraints.md)
4. [Architecture](docs/design/04_00-architecture.md)
    - [4.1 System context](docs/design/04_01-system-context.md)
    - [4.2 Watch modules](docs/design/04_02-watch-modules.md)
    - [4.3 Core interface (MEA-9)](docs/design/04_03-core-interface.md)
    - [4.4 Source tree](docs/design/04_04-source-tree.md)
    - [4.5 Coding conventions (INF-7)](docs/design/04_05-coding-conventions.md)
5. [Behavior and Sequence Diagrams](docs/design/05_00-behavior-and-sequence-diagrams.md)
    - [5.1 Launch](docs/design/05_01-launch.md)
    - [5.2 Arming and calibration](docs/design/05_02-arming-and-calibration.md)
    - [5.3 Break detection](docs/design/05_03-break-detection.md)
    - [5.4 Review, Keep, Miscue and Discard](docs/design/05_04-review-keep-miscue-and-discard.md)
    - [5.5 Table setup](docs/design/05_05-table-setup.md)
    - [5.5a Stats page](docs/design/05_05a-stats-page.md)
    - [5.6 Focus loss and permission changes](docs/design/05_06-focus-loss-and-permission-changes.md)
    - [5.7 State machine](docs/design/05_07-state-machine.md)
6. [Measurement Method](docs/design/06_00-measurement-method.md)
    - [6.1 Principle (MEA-4)](docs/design/06_01-principle.md)
    - [6.2 Signal chain (MEA-3)](docs/design/06_02-signal-chain.md)
    - [6.3 Rejection and integrity (MEA-7, MEA-8)](docs/design/06_03-rejection-and-integrity.md)
    - [6.4 Geometry (SET-1 … SET-3)](docs/design/06_04-geometry.md)
    - [6.5 Error budget at 25 mph, 8-ft table (MEA-6)](docs/design/06_05-error-budget-at-25-mph-8-ft-table.md)
    - [6.6 Accelerometer](docs/design/06_06-accelerometer.md)
7. [User Interface](docs/design/07_00-user-interface.md)
    - [7.1 Principles and colors (UI-3, UI-5)](docs/design/07_01-principles-and-colors.md)
    - [7.2 Layout (UI-1, UI-3, UI-4, UI-8, HW-4)](docs/design/07_02-layout.md)
    - [7.3 Standby and Ready screen (RDY-5 … RDY-8)](docs/design/07_03-standby-and-ready-screen.md)
    - [7.4 States and errors (RDY-2, RDY-9)](docs/design/07_04-states-and-errors.md)
    - [7.5 Break result screen (BRK-1, BRK-3, BRK-8)](docs/design/07_05-break-result-screen.md)
    - [7.6 Table setup screen (TBL-1 … TBL-4)](docs/design/07_06-table-setup-screen.md)
    - [7.7 Feedback screens (BRK-7)](docs/design/07_07-feedback-screens.md)
    - [7.8 Buttons and animation (RDY-10, BRK-5, TBL-5, UI-6)](docs/design/07_08-buttons-and-animation.md)
    - [7.10 Stats page (STA-1…STA-5)](docs/design/07_10-stats-page.md)
    - [7.9 Mockups](docs/design/07_09-mockups.md)
8. [Sensors, Feedback and Power](docs/design/08-sensors-feedback-and-power.md)
9. [Configuration, Messaging and Persistence](docs/design/09-configuration-messaging-and-persistence.md)
10. [Significant APIs](docs/design/10-significant-apis.md)
11. [Resource Analysis](docs/design/11-resource-analysis.md)
12. [Localization](docs/design/12-localization.md)
13. [Dependencies, Artwork and Attribution](docs/design/13-dependencies-artwork-and-attribution.md)
14. [Verification, Infrastructure and Release](docs/design/14-verification-infrastructure-and-release.md)
15. [Risk Register](docs/design/15-risk-register.md)
16. [Open Items](docs/design/16-open-items.md)
17. [Future Enhancements](docs/design/17-future-enhancements.md)
18. [References](docs/design/18-references.md)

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
