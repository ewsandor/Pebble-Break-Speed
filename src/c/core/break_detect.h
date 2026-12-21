/* Portable impulse-pair detector (DESIGN.md §6.2, §6.3). C99, no Pebble SDK, no allocation.
 *
 * Feed consecutive blocks of 16-bit mono PCM to bd_process(). Times are sample indices counted
 * from bd_reset(). The detector first calibrates its noise floor (BD_READY), then reports the
 * first pair of impulses whose interval lies inside the window set with bd_set_window()
 * (BD_BREAK), or BD_INDETERMINATE when a suspected frame drop falls inside the pair. After a
 * BD_BREAK or BD_INDETERMINATE event the detector is idle until bd_reset(). */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Signal-chain parameters. The defaults are provisional starting values; they are set from
 * labeled recordings (DESIGN.md E-1) and calibration time from E-4. */
typedef struct {
  uint16_t hpf_coeff_q15;       /* first-order high-pass pole, Q15 (exp(-2*pi*fc/fs)) */
  uint8_t attack_shift;         /* envelope rise: env += (mag - env) >> attack_shift */
  uint8_t release_shift;        /* envelope fall: env -= env >> release_shift */
  uint8_t floor_shift;          /* noise-floor tracking rate while quiet */
  uint8_t threshold_multiple;   /* onset when the envelope exceeds this times the floor */
  uint16_t threshold_min;       /* absolute minimum onset threshold, filtered units */
  uint8_t rise_ratio;           /* onset when the envelope exceeds this times its recent minimum */
  uint8_t low_shift;            /* recent-minimum tracker: how slowly it rises */
  uint16_t holdoff_ms;          /* ring-down ignored after an onset */
  uint16_t calibration_min_ms;  /* shortest Calibrating period */
  uint16_t calibration_max_ms;  /* Calibrating ends by this time even if the floor still moves */
} BdTuning;

typedef struct {
  uint32_t sample_rate_hz;  /* 16000 on Pebble */
  BdTuning tuning;
} BdConfig;

typedef enum { BD_NONE, BD_READY, BD_BREAK, BD_INDETERMINATE } BdEventType;

typedef struct {
  BdEventType type;
  uint64_t first_onset;   /* sample index of the cue strike */
  uint64_t second_onset;  /* sample index of the rack impact */
} BdEvent;

typedef enum { BD_PHASE_CALIBRATING, BD_PHASE_LISTENING, BD_PHASE_DONE } BdPhase;

typedef struct {
  BdConfig cfg;
  uint32_t min_interval;      /* samples */
  uint32_t max_interval;      /* samples */
  uint32_t holdoff;           /* samples */
  uint32_t candidate_max;     /* samples a first crossing may precede the envelope onset */
  uint32_t calibration_min;   /* samples */
  uint32_t calibration_max;   /* samples */
  BdPhase phase;
  uint64_t index;             /* samples processed since reset */
  int32_t hpf_prev_in;
  int32_t hpf_prev_out;
  int32_t env;                /* envelope, filtered units */
  int32_t floor_q4;           /* noise floor, filtered units << 4 */
  int32_t low;                /* recent envelope minimum: falls at once, rises slowly */
  int32_t floor_at_block;     /* floor at the start of the previous block, for settling */
  bool impulse_active;
  uint64_t impulse_end;       /* hold-off end of the current impulse */
  bool candidate_valid;
  uint64_t candidate;         /* first sample over threshold since the envelope was quiet */
  bool first_valid;
  uint64_t first_onset;
  bool first_tainted;         /* a discontinuity happened after the first onset */
} BdDetector;

/* Provisional defaults (E-1, E-4). */
BdTuning bd_default_tuning(void);

void bd_init(BdDetector *d, const BdConfig *cfg);
/* Accepted interval between onsets, in samples, inclusive. */
void bd_set_window(BdDetector *d, uint32_t min_interval, uint32_t max_interval);
BdEvent bd_process(BdDetector *d, const int16_t *samples, size_t count);
/* Call before the next block when a frame drop is suspected. */
void bd_mark_discontinuity(BdDetector *d);
/* Restarts calibration and clears all state except the configuration and window. */
void bd_reset(BdDetector *d);
/* True while a cue strike waits for its rack impact; the app avoids drawing then. */
bool bd_is_timing(const BdDetector *d);
BdPhase bd_phase(const BdDetector *d);
