/* Stats screen geometry, one layout per display (DESIGN.md §7.x). All Stats layout numbers
 * live here, as plain integers, so the host tests can check that nothing overlaps.
 * C99, no Pebble SDK. */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  int16_t x, y, w, h;
} StatsRect;

/* Nominal ink rectangles of the elements, for the overlap checks. Text widths are for the
 * longest English strings; heights are the ink of the font used. */
typedef enum {
  SR_AVG_NUM,    /* the average, Bitham */
  SR_AVG_CAP,    /* "AVG", right-aligned against the number */
  SR_UNIT,       /* "MPH" or "km/h", beside the number */
  SR_AXIS_HI,    /* plot: top axis label */
  SR_AXIS_LO,    /* plot: bottom axis label */
  SR_PLOT,       /* plot: baseline and bars, including the newest marker above the tallest */
  SR_AVG_LABEL,  /* plot: "avg", at the height of the average line anywhere in the plot band */
  SR_LINE1,      /* plot: High and Low */
  SR_LINE2,      /* plot: counts */
  SR_COL0,       /* few breaks: High, Low and Last columns */
  SR_COL1,
  SR_COL2,
  SR_COUNTS,     /* few breaks and none: counts */
  SR_EMPTY,      /* none: "No breaks yet" */
  SR_COUNT
} StatsRectId;

typedef struct {
  bool round;      /* gabbro */
  bool small;      /* flint */
  int16_t width, height;
  int16_t rail;        /* emery wood rails; gabbro wood ring; 0 on flint */
  int16_t circle_r;    /* gabbro: radius of the cloth circle */
  int16_t pocket_r;    /* emery: six pockets on the cloth edge; 0 elsewhere */
  int16_t pocket_x[6], pocket_y[6];
  int16_t num_cy;      /* ink center of the average */
  int16_t plot_left, plot_top, plot_base;
  int16_t base_pitch;  /* px per bar and its gap */
  int16_t capacity;    /* plot width in units at base_pitch */
  int16_t label_right; /* right edge of the axis labels */
  int16_t avg_x;       /* left edge of the "avg" label */
  int16_t line1_cy, line2_cy, counts_cy;
  int16_t cols_cy, col_dx;
  StatsRect rect[SR_COUNT];
} StatsLayout;

void stats_layout(int width, int height, bool round, StatsLayout *out);
