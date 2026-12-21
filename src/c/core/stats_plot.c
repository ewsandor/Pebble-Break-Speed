#include "stats_plot.h"

void stats_plot_compute(const uint8_t *vals, uint8_t n, uint8_t avg, uint8_t capacity_units,
                        uint8_t base_pitch, StatsPlot *out) {
  uint8_t first = n;
  unsigned units = 0;
  while (first > 0) {
    unsigned u = vals[first - 1] ? 1u : STATS_MISCUE_UNITS;
    if (units + u > capacity_units) {
      break;
    }
    units += u;
    first--;
  }
  out->first = first;
  out->shown = (uint8_t)(n - first);
  out->units = (uint8_t)units;

  unsigned pitch = base_pitch;
  if (units) {
    pitch = (unsigned)capacity_units * base_pitch / units;
  }
  if (pitch > STATS_MAX_PITCH) {
    pitch = STATS_MAX_PITCH;
  }
  if (pitch < base_pitch) {
    pitch = base_pitch;
  }
  out->pitch = (uint8_t)pitch;

  unsigned x = 0;
  int lo = avg, hi = avg;
  for (uint8_t i = 0; i < out->shown; i++) {
    uint8_t v = vals[first + i];
    out->x[i] = (uint8_t)x;
    x += (v ? 1u : STATS_MISCUE_UNITS) * pitch;
    if (v) {
      if (v < lo) {
        lo = v;
      }
      if (v > hi) {
        hi = v;
      }
    }
  }
  out->ax_lo = (int16_t)(((lo > 0 ? lo - 1 : 0) / 2) * 2);
  out->ax_hi = (int16_t)(((hi + 2) / 2) * 2);
  if (out->ax_hi - out->ax_lo < STATS_AXIS_MIN_RANGE) {
    out->ax_hi = (int16_t)(out->ax_lo + STATS_AXIS_MIN_RANGE);
  }
}

int stats_plot_level(const StatsPlot *p, int v, int plot_h) {
  int h = (v - p->ax_lo) * plot_h / (p->ax_hi - p->ax_lo);
  if (h < 0) {
    h = 0;
  }
  return h > plot_h ? plot_h : h;
}

int stats_plot_bar_h(const StatsPlot *p, uint8_t v, int plot_h) {
  int h = stats_plot_level(p, v, plot_h);
  return h < 1 ? 1 : h;
}

void stats_plot_miscue_x(const StatsPlot *p, uint8_t i, int *center, int *size) {
  int slot = STATS_MISCUE_UNITS * p->pitch;
  *center = p->x[i] + slot / 2 - 1;
  int sz = (slot - 4) & ~1;
  *size = sz > 8 ? 8 : sz;
}
