#include "stats_window.h"

#include "../app/l10n.h"
#include "../app/log.h"
#include "../app/session.h"
#include "../app/settings.h"
#include "../core/speed.h"
#include "../core/stats_layout.h"
#include "../core/stats_plot.h"
#include "theme.h"

/* Bitham ink: Bitham 42 Bold starts 13 px into the line and is 29 px tall; Bitham 30 Black 9 and
 * 21 (DESIGN.md §7.2). */
#define B42_H 29
#define B42_TOP 13
#define B30_H 21
#define B30_TOP 9

static Window *s_window;
static Layer *s_canvas;
static AppTimer *s_idle;
static StatsClosedHandler s_on_closed;

/* ------------------------------------------------------------------ drawing */

static GSize prv_text_size(const char *t, GFont f) {
  return graphics_text_layout_get_content_size(t, f, GRect(0, 0, 400, 100),
                                               GTextOverflowModeTrailingEllipsis,
                                               GTextAlignmentLeft);
}

/* Draws text vertically centered on cy. Cap heights sit low in the line box, so nudge up. */
static void prv_text(GContext *ctx, const char *t, const char *font_key, int line_h, int x, int w,
                     int cy, GTextAlignment a, GColor c) {
  graphics_context_set_text_color(ctx, c);
  graphics_draw_text(ctx, t, fonts_get_system_font(font_key),
                     GRect(x, cy - line_h / 2 - line_h / 5, w, line_h + 8),
                     GTextOverflowModeTrailingEllipsis, a, NULL);
}

static void prv_frame(GContext *ctx, const StatsLayout *l, GRect b) {
  graphics_context_set_fill_color(ctx, THEME_CLOTH);
  graphics_fill_rect(ctx, b, 0, GCornerNone);
  if (l->round) {
    graphics_context_set_fill_color(ctx, THEME_WOOD);
    graphics_fill_rect(ctx, b, 0, GCornerNone);
    graphics_context_set_fill_color(ctx, THEME_CLOTH);
    graphics_fill_circle(ctx, GPoint(b.size.w / 2, b.size.h / 2), l->circle_r);
  } else if (l->rail) {
    graphics_context_set_fill_color(ctx, THEME_WOOD);
    graphics_fill_rect(ctx, b, 0, GCornerNone);
    graphics_context_set_fill_color(ctx, THEME_CLOTH);
    graphics_fill_rect(ctx, grect_inset(b, GEdgeInsets(l->rail)), 0, GCornerNone);
    graphics_context_set_fill_color(ctx, GColorBlack);
    for (int i = 0; i < 6; i++) {
      graphics_fill_circle(ctx, GPoint(l->pocket_x[i], l->pocket_y[i]), l->pocket_r);
    }
  }
}

static void prv_x_mark(GContext *ctx, GPoint c, int size, bool color) {
  GPoint a = GPoint(c.x - size / 2, c.y - size / 2);
  GPoint b = GPoint(a.x + size, a.y + size);
  if (color) {  /* a white halo, so red reads on the green cloth */
    graphics_context_set_stroke_color(ctx, GColorWhite);
    graphics_context_set_stroke_width(ctx, 3);
    graphics_draw_line(ctx, a, b);
    graphics_draw_line(ctx, GPoint(b.x, a.y), GPoint(a.x, b.y));
  }
  graphics_context_set_stroke_color(ctx, PBL_IF_COLOR_ELSE(GColorRed, GColorBlack));
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, a, b);
  graphics_draw_line(ctx, GPoint(b.x, a.y), GPoint(a.x, b.y));
}

/* A small downward triangle marks the newest event. */
static void prv_newest_marker(GContext *ctx, int cx, int top, GColor c) {
  graphics_context_set_fill_color(ctx, c);
  for (int r = 0; r < 3; r++) {
    graphics_fill_rect(ctx, GRect(cx - (5 - 2 * r) / 2, top - 6 + r, 5 - 2 * r, 1), 0,
                       GCornerNone);
  }
}

/* Pixels x0 .. x1 - 1 of a horizontal dashed line (3 on, 3 off, counted from origin). */
static void prv_dashes(GContext *ctx, int origin, int x0, int x1, int y, GColor c) {
  graphics_context_set_stroke_color(ctx, c);
  for (int x = x0; x < x1; x++) {
    if (((x - origin) / 3) % 2 == 0) {
      graphics_draw_pixel(ctx, GPoint(x, y));
    }
  }
}

static void prv_plot(GContext *ctx, const StatsLayout *l, const SessionStats *st,
                     const uint8_t *vals, uint8_t n, uint8_t avg, GColor fg) {
  const bool color = PBL_IF_COLOR_ELSE(true, false);
  StatsPlot p;
  stats_plot_compute(vals, n, avg, (uint8_t)l->capacity, (uint8_t)l->base_pitch, &p);
  const int ph = l->plot_base - l->plot_top;
  const int bar_w = p.pitch - 1;
  const int plot_w = l->base_pitch * l->capacity;
  const Goals *goals = &settings_get()->goals;
  char buf[24];

  /* The axis range ends are the labels; the baseline shows where the bars start. */
  snprintf(buf, sizeof(buf), "%d", p.ax_hi);
  prv_text(ctx, buf, FONT_KEY_GOTHIC_14, 14, 0, l->label_right, l->plot_top,
           GTextAlignmentRight, fg);
  snprintf(buf, sizeof(buf), "%d", p.ax_lo);
  prv_text(ctx, buf, FONT_KEY_GOTHIC_14, 14, 0, l->label_right, l->plot_base,
           GTextAlignmentRight, fg);
  graphics_context_set_stroke_color(ctx, fg);
  graphics_draw_line(ctx, GPoint(l->plot_left - 2, l->plot_base),
                     GPoint(l->plot_left + plot_w, l->plot_base));

  int level = stats_plot_level(&p, avg, ph);
  int ay = l->plot_base - level;
  int newest_cx = l->plot_left;
  int newest_top = l->plot_base;
  for (uint8_t i = 0; i < p.shown; i++) {
    uint8_t v = vals[p.first + i];
    int x = l->plot_left + p.x[i];
    if (v) {
      int h = stats_plot_bar_h(&p, v, ph);
      graphics_context_set_fill_color(
          ctx, color ? theme_stats_bar(speed_band(v, goals)) : GColorBlack);
      graphics_fill_rect(ctx, GRect(x, l->plot_base - h, bar_w, h), 0, GCornerNone);
      if (i == p.shown - 1) {
        newest_cx = x + bar_w / 2;
        newest_top = l->plot_base - h;
      }
    } else if (i == p.shown - 1) {
      int size;
      stats_plot_miscue_x(&p, i, &newest_cx, &size);
      newest_cx += l->plot_left;
      newest_top = l->plot_base - 2 - size;
    }
  }

  /* The average line is dashed, with the dashes tied to the x position. It is drawn across the
   * plot in the light color, then once over each bar that reaches it in the dark one. */
  GColor light = color ? GColorYellow : GColorBlack;
  GColor dark = color ? GColorBlack : GColorWhite;
  prv_dashes(ctx, l->plot_left, l->plot_left - 2, l->plot_left + plot_w, ay, light);
  for (uint8_t i = 0; i < p.shown; i++) {
    uint8_t v = vals[p.first + i];
    if (v && stats_plot_bar_h(&p, v, ph) >= level) {
      int x = l->plot_left + p.x[i];
      prv_dashes(ctx, l->plot_left, x, x + bar_w, ay, dark);
    }
  }
  prv_text(ctx, l10n_get(STR_STATS_AVG_LINE), FONT_KEY_GOTHIC_14_BOLD, 14, l->avg_x, 30, ay,
           GTextAlignmentLeft, color ? GColorYellow : fg);

  /* Miscue Xs last, so no bar can clip them. */
  for (uint8_t i = 0; i < p.shown; i++) {
    if (!vals[p.first + i]) {
      int cx, size;
      stats_plot_miscue_x(&p, i, &cx, &size);
      prv_x_mark(ctx, GPoint(l->plot_left + cx, l->plot_base - 2 - size / 2), size, color);
    }
  }
  prv_newest_marker(ctx, newest_cx, newest_top, fg);

  snprintf(buf, sizeof(buf), l10n_get(STR_STATS_HILO_FMT),
           speed_display(st->high_mm_s, (SpeedUnit)settings_get()->units),
           speed_display(st->low_mm_s, (SpeedUnit)settings_get()->units));
  prv_text(ctx, buf, l->small ? FONT_KEY_GOTHIC_14_BOLD : FONT_KEY_GOTHIC_18_BOLD,
           l->small ? 14 : 18, 0, l->width, l->line1_cy, GTextAlignmentCenter, fg);
}

static void prv_counts(GContext *ctx, const StatsLayout *l, const SessionStats *st, int cy,
                       GColor fg) {
  char breaks[16], miscues[16], buf[40];
  snprintf(miscues, sizeof(miscues),
           l10n_get(st->miscues == 1 ? STR_MISCUE_ONE : STR_MISCUE_MANY), st->miscues);
  if (st->kept) {
    snprintf(breaks, sizeof(breaks), l10n_get(st->kept == 1 ? STR_BREAK_ONE : STR_BREAK_MANY),
             st->kept);
    snprintf(buf, sizeof(buf), "%s%s%s", breaks, l10n_get(STR_COUNT_JOIN), miscues);
  } else if (st->miscues) {
    snprintf(buf, sizeof(buf), "%s", miscues);
  } else {
    return;
  }
  prv_text(ctx, buf, FONT_KEY_GOTHIC_14, 14, 0, l->width, cy, GTextAlignmentCenter, fg);
}

static void prv_update(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  StatsLayout l;
  stats_layout(b.size.w, b.size.h, PBL_IF_ROUND_ELSE(true, false), &l);
  const SessionStats *st = session_stats();
  const SpeedUnit unit = (SpeedUnit)settings_get()->units;
  const GColor fg = PBL_IF_COLOR_ELSE(GColorWhite, GColorBlack);
  const int cx = b.size.w / 2;
  prv_frame(ctx, &l, b);

  /* The average, the dominant element: "AVG 22 MPH". */
  char buf[24];
  if (st->kept) {
    snprintf(buf, sizeof(buf), "%u", speed_display(st->mean_mm_s, unit));
  } else {
    snprintf(buf, sizeof(buf), "--");
  }
  GFont nf = fonts_get_system_font(l.small ? FONT_KEY_BITHAM_30_BLACK : FONT_KEY_BITHAM_42_BOLD);
  const int ink_h = l.small ? B30_H : B42_H, ink_top = l.small ? B30_TOP : B42_TOP;
  GSize ns = prv_text_size(buf, nf);
  int nx = cx - ns.w / 2;
  graphics_context_set_text_color(ctx, fg);
  graphics_draw_text(ctx, buf, nf, GRect(nx - 10, l.num_cy - ink_h / 2 - ink_top, ns.w + 20, 60),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
  if (st->kept) {
    prv_text(ctx, l10n_get(STR_STATS_AVG), FONT_KEY_GOTHIC_14_BOLD, 14, 0, nx - 6,
             l.num_cy - ink_h / 4, GTextAlignmentRight, fg);
    prv_text(ctx, l10n_get(unit == UNIT_KMH ? STR_UNIT_KMH : STR_UNIT_MPH),
             l.small ? FONT_KEY_GOTHIC_14_BOLD : FONT_KEY_GOTHIC_18_BOLD, l.small ? 14 : 18,
             nx + ns.w + 4, 50, l.num_cy + ink_h / 2 - (l.small ? 5 : 8), GTextAlignmentLeft, fg);
  }

  if (st->kept >= STATS_PLOT_MIN) {
    uint8_t vals[STATS_HISTORY];
    for (uint8_t i = 0; i < st->count; i++) {
      uint16_t e = session_stats_event(st, i);
      uint8_t d = e ? speed_display(e, unit) : 0;
      vals[i] = (e && !d) ? 1 : d;
    }
    prv_plot(ctx, &l, st, vals, st->count, speed_display(st->mean_mm_s, unit), fg);
    prv_counts(ctx, &l, st, l.line2_cy, fg);
  } else if (st->kept) {
    const StringId cap[3] = {STR_STATS_HIGH, STR_STATS_LOW, STR_STATS_LAST};
    const uint32_t val[3] = {st->high_mm_s, st->low_mm_s, st->last_mm_s};
    for (int i = 0; i < 3; i++) {
      int x = cx + (i - 1) * l.col_dx;
      snprintf(buf, sizeof(buf), "%u", speed_display(val[i], unit));
      prv_text(ctx, buf, l.small ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_28_BOLD,
               l.small ? 24 : 28, x - 30, 60, l.cols_cy - 6, GTextAlignmentCenter, fg);
      prv_text(ctx, l10n_get(cap[i]), FONT_KEY_GOTHIC_14, 14, x - 30, 60, l.cols_cy + 18,
               GTextAlignmentCenter, fg);
    }
    prv_counts(ctx, &l, st, l.counts_cy, fg);
  } else {
    prv_text(ctx, l10n_get(STR_NO_BREAKS), l.small ? FONT_KEY_GOTHIC_14_BOLD
                                                   : FONT_KEY_GOTHIC_24_BOLD,
             l.small ? 14 : 24, 0, b.size.w, l.cols_cy, GTextAlignmentCenter, fg);
    prv_counts(ctx, &l, st, l.counts_cy, fg);
  }
}

/* ------------------------------------------------------------------ behavior */

static void prv_close(void) {
  if (s_idle) {
    app_timer_cancel(s_idle);
    s_idle = NULL;
  }
  window_stack_remove(s_window, true);
}

static void prv_idle(void *context) {
  s_idle = NULL;
  BS_LOG(APP_LOG_LEVEL_INFO, "stats idle close");
  prv_close();
}

static void prv_activity(void) {
  if (s_idle) {
    app_timer_reschedule(s_idle, STATS_IDLE_MS);
  } else {
    s_idle = app_timer_register(STATS_IDLE_MS, prv_idle, NULL);
  }
}

static void prv_press(ClickRecognizerRef r, void *c) { prv_activity(); }
static void prv_back(ClickRecognizerRef r, void *c) { prv_close(); }

static void prv_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_UP, prv_press);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_press);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_press);
  window_single_click_subscribe(BUTTON_ID_BACK, prv_back);
  window_long_click_subscribe(BUTTON_ID_UP, 0, prv_press, NULL);
  window_long_click_subscribe(BUTTON_ID_SELECT, 0, prv_press, NULL);
  window_long_click_subscribe(BUTTON_ID_DOWN, 0, prv_press, NULL);
}

static void prv_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, prv_update);
  layer_add_child(root, s_canvas);
}

static void prv_unload(Window *window) {
  if (s_idle) {
    app_timer_cancel(s_idle);
    s_idle = NULL;
  }
  layer_destroy(s_canvas);
  s_canvas = NULL;
  window_destroy(s_window);
  s_window = NULL;
  BS_LOG(APP_LOG_LEVEL_INFO, "stats closed");
  if (s_on_closed) {
    s_on_closed();
  }
}

void stats_window_open(StatsClosedHandler on_closed) {
  if (s_window) {
    return;
  }
  s_on_closed = on_closed;
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_click_config_provider(s_window, prv_clicks);
  window_set_window_handlers(s_window, (WindowHandlers){.load = prv_load, .unload = prv_unload});
  window_stack_push(s_window, true);
  const SessionStats *st = session_stats();
  BS_LOG(APP_LOG_LEVEL_INFO, "stats opened kept=%u miscues=%u", st->kept, st->miscues);
  prv_activity();
}
