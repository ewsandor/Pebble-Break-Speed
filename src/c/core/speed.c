#include "speed.h"

/* 1 mph = 447.04 mm/s; 1 km/h = 277.78 mm/s. */
uint32_t speed_mph_to_mm_per_s(uint32_t mph) { return (mph * 44704u + 50u) / 100u; }

static uint32_t prv_interval_samples(const BreakGeometry *g, uint32_t rate_hz, uint32_t mm_per_s,
                                     int round_up) {
  /* samples = (travel / speed + propagation) * rate */
  uint64_t num = (uint64_t)g->travel_mm * 1000000u + (uint64_t)g->propagation_us * mm_per_s;
  uint64_t den = (uint64_t)mm_per_s * 1000000u;
  num *= rate_hz;
  return (uint32_t)(round_up ? (num + den - 1) / den : num / den);
}

void speed_window(const BreakGeometry *g, uint32_t rate_hz, uint32_t *min_interval,
                  uint32_t *max_interval) {
  *min_interval = prv_interval_samples(g, rate_hz, speed_mph_to_mm_per_s(SPEED_MAX_MPH), 0);
  *max_interval = prv_interval_samples(g, rate_hz, speed_mph_to_mm_per_s(SPEED_MIN_MPH), 1);
}

uint32_t speed_mm_per_s(const BreakGeometry *g, uint32_t interval_samples, uint32_t rate_hz) {
  /* mm/s = travel / (samples / rate - propagation) */
  uint64_t interval_scaled = (uint64_t)interval_samples * 1000000u;
  uint64_t propagation_scaled = (uint64_t)g->propagation_us * rate_hz;
  if (rate_hz == 0 || interval_scaled <= propagation_scaled) {
    return 0;
  }
  uint64_t den = interval_scaled - propagation_scaled;
  uint64_t num = (uint64_t)g->travel_mm * rate_hz * 1000000u;
  return (uint32_t)((num + den / 2) / den);
}

uint8_t speed_display(uint32_t mm_per_s, SpeedUnit unit) {
  uint64_t v = mm_per_s;
  uint64_t value = unit == UNIT_KMH ? (v * 36u + 5000u) / 10000u : (v * 100u + 22352u) / 44704u;
  return (uint8_t)(value > SPEED_DISPLAY_CAP ? SPEED_DISPLAY_CAP : value);
}

GoalBand speed_band(uint8_t displayed, const Goals *goals) {
  if (goals->excellent && displayed >= goals->excellent) {
    return BAND_EXCELLENT;
  }
  if (goals->poor && displayed < goals->poor) {
    return BAND_POOR;
  }
  if (goals->fair && displayed < goals->fair) {
    return BAND_FAIR;
  }
  if (goals->excellent || goals->fair || goals->poor) {
    return BAND_AVERAGE;
  }
  return BAND_NONE;
}

uint8_t speed_ball(uint8_t displayed) {
  return displayed == 0 ? 0 : (uint8_t)((displayed - 1) % 15 + 1);
}
