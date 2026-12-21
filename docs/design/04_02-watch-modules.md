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
    sst["session_stats.c<br/>totals, history"]
    spl["stats_plot.c<br/>bars, axis"]
    sly["stats_layout.c<br/>page geometry"]
  end
  main --> ctl
  ctl --> audio
  ctl --> gest
  ctl --> fb
  ctl --> set
  ctl --> ses
  ctl --> ball
  ctl --> table
  ctl --> stw
  audio --> det
  ctl --> geo
  ctl --> spd
  ball --> layout
  ball --> theme
  ball --> l10n
  table --> layout
  table --> theme
  table --> l10n
  stw --> layout
  stw --> theme
  stw --> l10n
  stw --> ses
  stw --> spl
  stw --> sly
  ses --> sst
  ses --> spd
```
