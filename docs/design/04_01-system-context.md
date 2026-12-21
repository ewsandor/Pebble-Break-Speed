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
