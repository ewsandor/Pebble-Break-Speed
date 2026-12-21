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

![Settings page](mockups/settings.png)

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
