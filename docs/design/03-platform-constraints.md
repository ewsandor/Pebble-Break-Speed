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
