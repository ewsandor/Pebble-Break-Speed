#include "break_detect.h"

BdTuning bd_default_tuning(void) {
  /* Provisional until set from recordings (DESIGN.md E-1, E-4). */
  return (BdTuning){
      .hpf_coeff_q15 = 22124,  /* about 1 kHz at 16 kHz */
      .attack_shift = 1,
      .release_shift = 6,      /* about 4 ms */
      .floor_shift = 11,       /* about 128 ms */
      .threshold_multiple = 8,
      .threshold_min = 1000,
      .rise_ratio = 6,
      .low_shift = 10,
      .holdoff_ms = 20,
      .calibration_min_ms = 500,
      .calibration_max_ms = 2000,
  };
}

static uint32_t prv_ms_to_samples(const BdDetector *d, uint32_t ms) {
  return (uint32_t)(((uint64_t)ms * d->cfg.sample_rate_hz) / 1000u);
}

void bd_init(BdDetector *d, const BdConfig *cfg) {
  d->cfg = *cfg;
  d->holdoff = prv_ms_to_samples(d, cfg->tuning.holdoff_ms);
  d->calibration_min = prv_ms_to_samples(d, cfg->tuning.calibration_min_ms);
  d->calibration_max = prv_ms_to_samples(d, cfg->tuning.calibration_max_ms);
  d->candidate_max = prv_ms_to_samples(d, 2);
  d->min_interval = 0;
  d->max_interval = 0;
  bd_reset(d);
}

void bd_set_window(BdDetector *d, uint32_t min_interval, uint32_t max_interval) {
  d->min_interval = min_interval;
  d->max_interval = max_interval;
}

void bd_reset(BdDetector *d) {
  d->phase = BD_PHASE_CALIBRATING;
  d->index = 0;
  d->hpf_prev_in = 0;
  d->hpf_prev_out = 0;
  d->env = 0;
  d->floor_q4 = 0;
  d->low = 0;
  d->floor_at_block = 0;
  d->impulse_active = false;
  d->impulse_end = 0;
  d->candidate_valid = false;
  d->candidate = 0;
  d->first_valid = false;
  d->first_onset = 0;
  d->first_tainted = false;
}

void bd_mark_discontinuity(BdDetector *d) {
  if (d->first_valid) {
    d->first_tainted = true;
  }
}

bool bd_is_timing(const BdDetector *d) {
  return d->phase == BD_PHASE_LISTENING && d->first_valid;
}

BdPhase bd_phase(const BdDetector *d) { return d->phase; }

/* Pairs an onset with the pending cue strike. Returns BD_NONE until a pair is complete. */
static BdEventType prv_onset(BdDetector *d, uint64_t onset) {
  if (!d->first_valid) {
    d->first_valid = true;
    d->first_onset = onset;
    d->first_tainted = false;
    return BD_NONE;
  }
  uint64_t interval = onset - d->first_onset;
  if (interval < d->min_interval) {
    return BD_NONE;  /* too fast for a break: clatter or a double hit, keep the cue strike */
  }
  if (interval <= d->max_interval) {
    return d->first_tainted ? BD_INDETERMINATE : BD_BREAK;
  }
  d->first_onset = onset;
  d->first_tainted = false;
  return BD_NONE;
}

BdEvent bd_process(BdDetector *d, const int16_t *samples, size_t count) {
  BdEvent event = {BD_NONE, 0, 0};
  const BdTuning *t = &d->cfg.tuning;
  int32_t floor = d->floor_q4 >> 4;
  int32_t thr = floor * t->threshold_multiple;
  if (thr < t->threshold_min) {
    thr = t->threshold_min;
  }

  for (size_t i = 0; i < count; i++) {
    int32_t x = samples[i];
    int64_t acc = (int64_t)t->hpf_coeff_q15 * (d->hpf_prev_out + x - d->hpf_prev_in);
    int32_t y = (int32_t)(acc >> 15);
    d->hpf_prev_in = x;
    d->hpf_prev_out = y;
    int32_t mag = y < 0 ? -y : y;
    if (mag > d->env) {
      d->env += (mag - d->env) >> t->attack_shift;
    } else {
      d->env -= d->env >> t->release_shift;
    }
    int32_t env = d->env;
    uint64_t idx = d->index + i;

    if (env < d->low) {
      d->low = env;
    } else {
      d->low += (env - d->low) >> t->low_shift;
    }
    if (d->phase == BD_PHASE_CALIBRATING) {
      d->floor_q4 += ((env << 4) - d->floor_q4) >> t->floor_shift;
      continue;
    }
    if (d->phase != BD_PHASE_LISTENING) {
      continue;
    }
    if (d->first_valid && idx > d->first_onset + d->max_interval) {
      d->first_valid = false;
      d->first_tainted = false;
    }
    if (d->impulse_active) {
      if (idx >= d->impulse_end) {
        d->impulse_active = false;
        d->candidate_valid = false;
      }
      continue;
    }
    /* An onset must also rise well above the recent envelope minimum, so the ring-down of a
     * loud strike (hundreds of ms) cannot pass for the next impulse. */
    int32_t rise = d->low * (int32_t)t->rise_ratio;
    int32_t onset_thr = rise > thr ? rise : thr;
    if (mag >= onset_thr && !d->candidate_valid) {
      d->candidate_valid = true;
      d->candidate = idx;
    }
    if (env >= onset_thr) {
      uint64_t onset = d->candidate_valid ? d->candidate : idx;
      d->impulse_active = true;
      d->impulse_end = onset + d->holdoff;
      BdEventType type = prv_onset(d, onset);
      if (type != BD_NONE) {
        event = (BdEvent){type, d->first_onset, onset};
        d->phase = BD_PHASE_DONE;
      }
      continue;
    }
    if (d->candidate_valid && (env < onset_thr / 2 || idx - d->candidate > d->candidate_max)) {
      d->candidate_valid = false;
    }
    if (env < thr) {
      d->floor_q4 += ((env << 4) - d->floor_q4) >> t->floor_shift;
    }
  }
  d->index += count;

  if (d->phase == BD_PHASE_CALIBRATING && d->index >= d->calibration_min) {
    int32_t now = d->floor_q4 >> 4;
    int32_t change = now - d->floor_at_block;
    if (change < 0) {
      change = -change;
    }
    /* Settled when the floor moved less than 1/16 over the last block. */
    if (change * 16 <= now || d->index >= d->calibration_max) {
      d->phase = BD_PHASE_LISTENING;
      event.type = BD_READY;
    }
  }
  d->floor_at_block = d->floor_q4 >> 4;
  return event;
}
