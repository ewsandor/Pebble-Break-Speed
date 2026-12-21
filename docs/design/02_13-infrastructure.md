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
