#include "stats_layout.h"

#include <string.h>

static StatsRect prv_rect(int x, int y, int w, int h) {
  StatsRect r = {(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h};
  return r;
}

/* A text rect centered on cx, cy. */
static StatsRect prv_centered(int cx, int cy, int w, int h) {
  return prv_rect(cx - w / 2, cy - h / 2, w, h);
}

void stats_layout(int width, int height, bool round, StatsLayout *l) {
  memset(l, 0, sizeof(*l));
  l->width = (int16_t)width;
  l->height = (int16_t)height;
  l->round = round;
  l->small = !round && width < 180;
  int cx = width / 2;

  /* Starting values from the reviewed prototype (issue #13). Fonts: the average in Bitham 42
   * Bold (flint Bitham 30 Black); axis labels, counts and captions Gothic 14; the High/Low line
   * Gothic 18 Bold (flint Gothic 14 Bold). */
  int num_w, num_h, cap_w, unit_w, unit_cy_off;
  int line1_w, line1_h, col_w;
  if (round) {
    l->rail = 10;
    l->circle_r = (int16_t)(width / 2 - l->rail);
    l->num_cy = 54;
    l->plot_left = 68; l->plot_top = 110; l->plot_base = 170;
    l->base_pitch = 5; l->capacity = 24;
    l->label_right = 64; l->avg_x = 192;
    l->line1_cy = 196; l->line2_cy = 218;
    l->cols_cy = 140; l->col_dx = 62;
  } else if (l->small) {
    l->num_cy = 22;
    l->plot_left = 28; l->plot_top = 54; l->plot_base = 112;
    l->base_pitch = 4; l->capacity = 22;
    l->label_right = 25; l->avg_x = 118;
    l->line1_cy = 132; l->line2_cy = 152;
    l->cols_cy = 84; l->col_dx = 44;
  } else {
    l->rail = 12;
    l->pocket_r = (int16_t)(l->rail * 2 / 3 + 1);
    int x0 = l->rail, x1 = width - 1 - l->rail;
    int y0 = l->rail, y1 = height - 1 - l->rail, ym = y0 + (y1 - y0 + 1) / 2;
    int px[6] = {x0, x1, x0, x1, x0, x1};
    int py[6] = {y0, y0, ym, ym, y1, y1};
    for (int i = 0; i < 6; i++) {
      l->pocket_x[i] = (int16_t)px[i];
      l->pocket_y[i] = (int16_t)py[i];
    }
    l->num_cy = 38;
    l->plot_left = 46; l->plot_top = 80; l->plot_base = 148;
    l->base_pitch = 5; l->capacity = 20;
    l->label_right = 42; l->avg_x = 148;
    l->line1_cy = 182; l->line2_cy = 203;
    l->cols_cy = 113; l->col_dx = 48;
  }
  l->counts_cy = (int16_t)(l->line1_cy + 6);

  if (l->small) {
    num_w = 42; num_h = 21; cap_w = 26; unit_w = 32; unit_cy_off = 10 - 5;
    line1_w = 112; line1_h = 14; col_w = 36;
  } else {
    num_w = 50; num_h = 29; cap_w = 26; unit_w = 40; unit_cy_off = 14 - 8;
    line1_w = 140; line1_h = 18; col_w = l->col_dx - 6;
  }

  StatsRect *r = l->rect;
  r[SR_AVG_NUM] = prv_centered(cx, l->num_cy, num_w, num_h);
  r[SR_AVG_CAP] = prv_centered(cx - num_w / 2 - 6 - cap_w / 2, l->num_cy - num_h / 4, cap_w, 12);
  r[SR_UNIT] = prv_rect(cx + num_w / 2 + 4, l->num_cy + unit_cy_off - 6, unit_w, 12);
  r[SR_AXIS_HI] = prv_rect(l->label_right - 18, l->plot_top - 6, 18, 12);
  r[SR_AXIS_LO] = prv_rect(l->label_right - 18, l->plot_base - 6, 18, 12);
  /* The newest marker rises 6 px above the tallest bar. */
  r[SR_PLOT] = prv_rect(l->plot_left - 2, l->plot_top - 6,
                        l->base_pitch * l->capacity + 2, l->plot_base - l->plot_top + 7);
  r[SR_AVG_LABEL] = prv_rect(l->avg_x, l->plot_top - 6, 24, l->plot_base - l->plot_top + 12);
  r[SR_LINE1] = prv_centered(cx, l->line1_cy, line1_w, line1_h);
  r[SR_LINE2] = prv_centered(cx, l->line2_cy, 130, 12);
  for (int i = 0; i < 3; i++) {
    r[SR_COL0 + i] = prv_rect(cx + (i - 1) * l->col_dx - col_w / 2, l->cols_cy - 17, col_w, 41);
  }
  r[SR_COUNTS] = prv_centered(cx, l->counts_cy, 130, 12);
  r[SR_EMPTY] = prv_centered(cx, l->cols_cy, l->small ? 90 : 130, l->small ? 12 : 20);
}
