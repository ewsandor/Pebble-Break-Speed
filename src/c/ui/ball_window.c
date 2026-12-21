#include "ball_window.h"

#include "layout.h"
#include "theme.h"

/* Measured ink offset and height of digits and capitals inside each font's line box, so the
 * glyph is centered on its ink rather than the line box (DESIGN.md §7.2). */
#define B42_TOP 13
#define B42_H 29
#define B30_TOP 9
#define B30_H 21

struct BallWindow {
  Window *window;
  Layer *canvas;
  BallModel model;
  ClickConfigProvider clicks;
  void *context;
};

static char s_clock[12];

void ball_window_update_clock(void) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  if (clock_is_24h_style()) {
    strftime(s_clock, sizeof(s_clock), "%H:%M", t);
  } else {
    strftime(s_clock, sizeof(s_clock), "%l:%M %p", t);
  }
  /* %l pads single-digit hours with a space. */
  if (s_clock[0] == ' ') {
    memmove(s_clock, s_clock + 1, strlen(s_clock));
  }
}

/* ------------------------------------------------------------------ text helpers */

static GSize prv_text_size(const char *t, GFont f) {
  return graphics_text_layout_get_content_size(t, f, GRect(0, 0, 400, 100),
                                               GTextOverflowModeTrailingEllipsis,
                                               GTextAlignmentLeft);
}

/* Draws text vertically centered on cy. Cap heights sit low in the line box, so nudge up. */
static void prv_text(GContext *ctx, const char *t, GFont f, int x, int w, int cy, int line_h,
                     GTextAlignment a, GColor c) {
  graphics_context_set_text_color(ctx, c);
  graphics_draw_text(ctx, t, f, GRect(x, cy - line_h / 2 - line_h / 5, w, line_h + 8),
                     GTextOverflowModeTrailingEllipsis, a, NULL);
}

/* Secondary text in Gothic 18 if it fits width fit_w, else Gothic 14, centered on cy with the
 * chosen font's own line height. */
static void prv_secondary(GContext *ctx, const char *t, int fit_w, int x, int w, int cy,
                          GTextAlignment a, GColor c) {
  GFont f18 = fonts_get_system_font(FONT_KEY_GOTHIC_18);
  if (prv_text_size(t, f18).w <= fit_w) {
    prv_text(ctx, t, f18, x, w, cy, 18, a, c);
  } else {
    prv_text(ctx, t, fonts_get_system_font(FONT_KEY_GOTHIC_14), x, w, cy, 14, a, c);
  }
}

/* Side labels: Gothic 18 Bold, then 14 Bold, then the abbreviation. */
static void prv_side_label(GContext *ctx, const char *t, const char *short_t, int x, int w,
                           int cy, GTextAlignment a, GColor c) {
  static const char *const KEYS[] = {FONT_KEY_GOTHIC_18_BOLD, FONT_KEY_GOTHIC_14_BOLD};
  for (int i = 0; i < 2; i++) {
    GFont f = fonts_get_system_font(KEYS[i]);
    if (prv_text_size(t, f).w <= w) {
      prv_text(ctx, t, f, x, w, cy, i == 0 ? 18 : 14, a, c);
      return;
    }
  }
  prv_text(ctx, short_t ? short_t : t, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD), x, w, cy,
           14, a, c);
}

static void prv_draw_check(GContext *ctx, GPoint c, int r, GColor col) {
  graphics_context_set_stroke_color(ctx, col);
  graphics_context_set_stroke_width(ctx, r > 30 ? 7 : 5);
  GPoint a = GPoint(c.x - r / 2, c.y);
  GPoint b = GPoint(c.x - r / 8, c.y + r * 2 / 5);
  GPoint d = GPoint(c.x + r / 2, c.y - r * 2 / 5);
  graphics_draw_line(ctx, a, b);
  graphics_draw_line(ctx, b, d);
}

/* ------------------------------------------------------------------ drawing */

static void prv_draw_ball(GContext *ctx, const BallLayout *l, const BallModel *m) {
  GColor on_color = theme_on(m->color);
  GColor ink = m->solid ? on_color : GColorBlack;
  GPoint c = l->center;
  int r = l->radius;

  graphics_fill_circle(ctx, c, r);
  if (m->check) {
    prv_draw_check(ctx, c, r, PBL_IF_COLOR_ELSE(m->color, GColorBlack));
  } else if (m->glyph[0]) {
    bool big = l->big_glyph;
    GFont f = fonts_get_system_font(big ? FONT_KEY_BITHAM_42_BOLD : FONT_KEY_BITHAM_30_BLACK);
    int y = c.y - (big ? B42_H : B30_H) / 2 - (big ? B42_TOP : B30_TOP);
    graphics_context_set_text_color(ctx, GColorBlack);
    graphics_draw_text(ctx, m->glyph, f, GRect(c.x - r - 8, y, 2 * r + 16, 60),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }

  int w = l->stripe.size.w;
  int side_w = c.x - r - l->margin - l->gap;
  GFont bold = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  /* Round: Back is level with the circle, so its hint takes the left of the circle and the
   * result's quality label moves above the stripe. */
  bool back_beside = l->round && m->back_hint;
  if (back_beside) {
    prv_side_label(ctx, m->back_hint, NULL, l->margin, side_w, c.y, GTextAlignmentCenter,
                   on_color);
    if (m->label) {
      prv_text(ctx, m->label, bold, 0, w, l->title_cy, 18, GTextAlignmentCenter, ink);
    }
  } else if (m->label) {
    prv_side_label(ctx, m->label, m->label_short, l->margin, side_w, c.y, GTextAlignmentCenter,
                   on_color);
  }
  int rx = c.x + r + l->gap;
  if (m->select_hint) {
    /* Small screens lift the hint so it clears the unit. */
    int cy = (m->unit && l->small) ? c.y - l->stripe.size.h / 8 : c.y;
    prv_side_label(ctx, m->select_hint, NULL, rx, w - l->margin - rx, cy, GTextAlignmentRight,
                   on_color);
  }
  if (m->unit) {
    prv_text(ctx, m->unit, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD), rx, 40, c.y + r - 7,
             14, GTextAlignmentLeft, on_color);
  }

  prv_text(ctx, s_clock, bold, 0, w, l->clock_cy, 18, GTextAlignmentCenter, ink);
  const char *below = NULL;
  const char *bottom = m->bottom[0] ? m->bottom : NULL;
  if (l->round) {
    if (m->top[0]) {
      int width = w - 2 * l->margin;
      prv_secondary(ctx, m->top, width, 0, w, l->top_cy, GTextAlignmentCenter, ink);
    }
    /* Round shows the last speed or error below the stripe; results show the count there. */
    below = m->info[0] ? m->info : (m->top[0] ? bottom : NULL);
    if (below == bottom) {
      bottom = NULL;
    }
    if (below) {
      prv_secondary(ctx, below, l->info_w, 0, w, l->info_cy, GTextAlignmentCenter, ink);
    }
  } else {
    /* Rect: the Back hint sits left on the Up/Back row; the info line shares the row,
     * right-aligned beside the Back hint, otherwise left-aligned. */
    int info_x = l->margin;
    if (m->back_hint) {
      int back_width = prv_text_size(m->back_hint, bold).w;
      prv_text(ctx, m->back_hint, bold, l->margin, back_width, l->up_cy, 18, GTextAlignmentLeft,
               ink);
      info_x += back_width + l->gap;
    }
    int info_w = w - l->margin - info_x;
    if (m->up_hint) {
      info_w -= prv_text_size(m->up_hint, bold).w + l->gap;  /* the Up hint takes the right */
    }
    const char *info = m->top[0] ? m->top : (m->info[0] ? m->info : NULL);
    if (info) {
      prv_secondary(ctx, info, info_w, info_x, info_w, l->info_cy,
                    m->back_hint ? GTextAlignmentRight : GTextAlignmentLeft, ink);
    }
  }
  if (m->up_hint) {
    prv_text(ctx, m->up_hint, bold, 0, l->up_right, l->up_hint_cy, 18, GTextAlignmentRight, ink);
  }
  if (m->down_hint) {
    prv_text(ctx, m->down_hint, bold, 0, l->down_right, l->down_cy, 18, GTextAlignmentRight, ink);
  }
  if (bottom) {
    prv_secondary(ctx, bottom, l->bottom_w, 0, w, l->bottom_cy, GTextAlignmentCenter, ink);
  }
}

static void prv_update(Layer *layer, GContext *ctx) {
  BallWindow *bw = *(BallWindow **)layer_get_data(layer);
  const BallModel *m = &bw->model;
  GRect full = layer_get_bounds(layer);
  BallLayout l = layout_ball(full, layer_get_unobstructed_bounds(layer));

  graphics_context_set_fill_color(ctx, m->solid ? m->color : GColorWhite);
  graphics_fill_rect(ctx, full, 0, GCornerNone);
  graphics_context_set_fill_color(ctx, m->color);
  graphics_fill_rect(ctx, l.stripe, 0, GCornerNone);
  graphics_context_set_fill_color(ctx, GColorWhite);
  prv_draw_ball(ctx, &l, m);
}

/* ------------------------------------------------------------------ window */

static void prv_load(Window *window) {
  BallWindow *bw = window_get_user_data(window);
  Layer *root = window_get_root_layer(window);
  bw->canvas = layer_create_with_data(layer_get_bounds(root), sizeof(BallWindow *));
  *(BallWindow **)layer_get_data(bw->canvas) = bw;
  layer_set_update_proc(bw->canvas, prv_update);
  layer_add_child(root, bw->canvas);
}

static void prv_unload(Window *window) {
  BallWindow *bw = window_get_user_data(window);
  layer_destroy(bw->canvas);
  bw->canvas = NULL;
}

BallWindow *ball_window_create(ClickConfigProvider clicks, void *context) {
  BallWindow *bw = calloc(1, sizeof(BallWindow));
  if (!bw) {
    return NULL;
  }
  bw->window = window_create();
  bw->clicks = clicks;
  bw->context = context;
  bw->model.color = GColorBlack;
  window_set_user_data(bw->window, bw);
  window_set_background_color(bw->window, GColorWhite);
  window_set_click_config_provider_with_context(bw->window, clicks, context);
  window_set_window_handlers(bw->window, (WindowHandlers){.load = prv_load, .unload = prv_unload});
  return bw;
}

void ball_window_destroy(BallWindow *bw) {
  if (bw) {
    window_destroy(bw->window);
    free(bw);
  }
}

Window *ball_window_get_window(BallWindow *bw) { return bw->window; }

void ball_window_set_model(BallWindow *bw, const BallModel *model) {
  bw->model = *model;
  ball_window_redraw(bw);
}

BallModel *ball_window_model(BallWindow *bw) { return &bw->model; }

void ball_window_redraw(BallWindow *bw) {
  if (bw->canvas) {
    layer_mark_dirty(bw->canvas);
  }
}
