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

/* First of two fonts that fits width w. */
static GFont prv_fit(const char *t, int w, const char *k1, const char *k2) {
  GFont f1 = fonts_get_system_font(k1);
  return prv_text_size(t, f1).w <= w ? f1 : fonts_get_system_font(k2);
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
    bool big = !l->small;
    GFont f = fonts_get_system_font(big ? FONT_KEY_BITHAM_42_BOLD : FONT_KEY_BITHAM_30_BLACK);
    int y = c.y - (big ? B42_H : B30_H) / 2 - (big ? B42_TOP : B30_TOP);
    graphics_context_set_text_color(ctx, GColorBlack);
    graphics_draw_text(ctx, m->glyph, f, GRect(c.x - r - 8, y, 2 * r + 16, 60),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }

  if (m->label) {
    if (!m->back_hint) {
      prv_side_label(ctx, m->label, m->label_short, l->margin,
                     c.x - r - l->margin - l->gap, c.y, GTextAlignmentCenter, on_color);
    }
  }
  int rx = c.x + r + l->gap;
  int w = l->stripe.size.w;
  if (m->select_hint) {
    prv_side_label(ctx, m->select_hint, NULL, rx, w - l->margin - rx, c.y,
                   GTextAlignmentRight, on_color);
  }
  if (m->unit) {
    prv_text(ctx, m->unit, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD), rx, 40, c.y + r - 7,
             14, GTextAlignmentLeft, on_color);
  }

  GFont bold = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  prv_text(ctx, s_clock, bold, 0, w, l->clock_cy, 18, GTextAlignmentCenter, ink);
  int text_w = w - 2 * l->margin;
  int result_label_width = 0;
  if (m->back_hint && m->label) {
    GFont label_font = bold;
    result_label_width = prv_text_size(m->label, label_font).w;
    if (result_label_width > text_w / 3) {
      label_font = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
      result_label_width = prv_text_size(m->label, label_font).w;
    }
    if (result_label_width > text_w / 3 && m->label_short) {
      result_label_width = prv_text_size(m->label_short, label_font).w;
    }
    if (result_label_width > text_w / 3) {
      result_label_width = text_w / 3;
    }
    prv_side_label(ctx, m->label, m->label_short, l->margin, result_label_width,
                   l->round ? l->top_cy : l->info_cy, GTextAlignmentLeft, ink);
  }
  if (m->back_hint) {
    int back_w = c.x - r - l->margin - l->gap;
    prv_side_label(ctx, m->back_hint, NULL, l->margin, back_w, c.y, GTextAlignmentCenter,
                   on_color);
  }
  const char *below = NULL;
  const char *bottom = m->bottom[0] ? m->bottom : NULL;
  if (l->round) {
    if (m->top[0]) {
      int x = 0;
      int width = w;
      if (result_label_width) {
        x = l->margin + result_label_width + l->gap;
        width = l->up_right - x;
      }
      prv_text(ctx, m->top, prv_fit(m->top, width, FONT_KEY_GOTHIC_18, FONT_KEY_GOTHIC_14),
               x, width, l->top_cy, 18, m->back_hint ? GTextAlignmentRight : GTextAlignmentCenter,
               ink);
    }
    if (m->up_hint) {
      prv_text(ctx, m->up_hint, bold, 0, l->up_right, l->up_cy, 18, GTextAlignmentRight, ink);
    }
    /* Round shows the last speed or error below the stripe; results show the count there. */
    below = m->info[0] ? m->info : (m->top[0] ? bottom : NULL);
    if (below == bottom) {
      bottom = NULL;
    }
    if (below) {
      prv_text(ctx, below, prv_fit(below, text_w, FONT_KEY_GOTHIC_18, FONT_KEY_GOTHIC_14), 0, w,
               l->info_cy, 18, GTextAlignmentCenter, ink);
    }
  } else {
    /* Rect: the info line sits above the stripe, sharing the row with Up or the result label. */
    int info_x = l->margin;
    int info_w = w - 2 * l->margin;
    if (m->up_hint) {
      prv_text(ctx, m->up_hint, bold, 0, l->up_right, l->up_cy, 18, GTextAlignmentRight, ink);
      info_w -= prv_text_size(m->up_hint, bold).w + 2 * l->gap;
      info_x += prv_text_size(m->up_hint, bold).w + 2 * l->gap;
    }
    const char *info = m->top[0] ? m->top : (m->info[0] ? m->info : NULL);
    if (info) {
      if (result_label_width) {
        info_x = l->margin + result_label_width + l->gap;
        info_w = w - l->margin - info_x;
      }
      prv_text(ctx, info, prv_fit(info, info_w, FONT_KEY_GOTHIC_18, FONT_KEY_GOTHIC_14), info_x,
               info_w, l->info_cy, 18,
               m->back_hint ? GTextAlignmentRight : GTextAlignmentLeft, ink);
    }
  }
  if (m->down_hint) {
    prv_text(ctx, m->down_hint, bold, 0, l->down_right, l->down_cy, 18, GTextAlignmentRight, ink);
  }
  if (bottom) {
    prv_text(ctx, bottom, prv_fit(bottom, l->bottom_w, FONT_KEY_GOTHIC_18, FONT_KEY_GOTHIC_14), 0,
             w, l->bottom_cy, 18, GTextAlignmentCenter, ink);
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
