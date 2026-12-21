/* Trend plot geometry for the Stats screen (DESIGN.md §7.x, STA-4). Pure integer functions in
 * display units; C99, no Pebble SDK. */
#pragma once

#include <stdint.h>

#include "session_stats.h"

/* Kept breaks needed before the plot replaces the High/Low/Last columns. */
#define STATS_PLOT_MIN 5
/* A bar takes one unit of width, a miscue two, so its X has room. */
#define STATS_MISCUE_UNITS 2
#define STATS_MAX_PITCH 8
/* The axis spans at least this many display units. */
#define STATS_AXIS_MIN_RANGE 4

typedef struct {
  uint8_t first;   /* index of the oldest event shown */
  uint8_t shown;   /* events shown, the newest that fit */
  uint8_t units;   /* width used, in units */
  uint8_t pitch;   /* pixels per unit; the bar is pitch - 1 wide, leaving a 1 px gap */
  int16_t ax_lo;   /* axis range, even display units: the bottom label and the top label */
  int16_t ax_hi;
  uint8_t x[STATS_HISTORY];  /* left edge of each shown event, from the plot's left edge */
} StatsPlot;

/* vals[0..n-1], oldest first, are display units with 0 for a miscue. avg is the session average
 * in display units; it is included in the axis range. capacity_units is the plot width in units
 * at base_pitch; fewer events get wider bars, up to STATS_MAX_PITCH. */
void stats_plot_compute(const uint8_t *vals, uint8_t n, uint8_t avg, uint8_t capacity_units,
                        uint8_t base_pitch, StatsPlot *out);
/* Height in pixels of a bar for kept value v, at least 1 and at most plot_h. */
int stats_plot_bar_h(const StatsPlot *p, uint8_t v, int plot_h);
/* Height of the line for value v (the average), clamped to the plot. */
int stats_plot_level(const StatsPlot *p, int v, int plot_h);
/* A miscue's X: the pixel column of its center, from the plot's left edge, and its size, in
 * pixels, so the X spans size + 1 pixels. It is centered on the empty pixels between the
 * neighboring bars, from the previous bar's gap to this slot's own gap. */
void stats_plot_miscue_x(const StatsPlot *p, uint8_t i, int *center, int *size);
