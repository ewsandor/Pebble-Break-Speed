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
