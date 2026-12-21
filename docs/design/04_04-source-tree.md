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
