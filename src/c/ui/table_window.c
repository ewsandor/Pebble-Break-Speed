#include "table_window.h"

#include "../app/l10n.h"
#include "../app/log.h"
#include "../app/settings.h"
#include "layout.h"
#include "theme.h"

#define SETUP_IDLE_MS 5000

static Window *s_window;
static Layer *s_canvas;
static AppTimer *s_idle;
static TableClosedHandler s_on_closed;
static bool s_horizontal_reverse;
static bool s_vertical_reverse;

/* ------------------------------------------------------------------ drawing */

static GSize prv_size(const char *t, GFont f) {
  return graphics_text_layout_get_content_size(t, f, GRect(0, 0, 400, 100),
                                               GTextOverflowModeTrailingEllipsis,
                                               GTextAlignmentLeft);
}

/* Largest Gothic Bold from index start that fits w; Gothic 14 Bold when none does. */
static GFont prv_fit(const char *t, int w, int start, int *line_h) {
  static const char *const KEYS[] = {FONT_KEY_GOTHIC_24_BOLD, FONT_KEY_GOTHIC_18_BOLD,
                                     FONT_KEY_GOTHIC_14_BOLD};
  static const int HEIGHTS[] = {24, 18, 14};
  for (int i = start; i < 3; i++) {
    GFont f = fonts_get_system_font(KEYS[i]);
    if (prv_size(t, f).w <= w) {
      *line_h = HEIGHTS[i];
      return f;
    }
  }
  *line_h = 14;
  return fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
}

/* A button label, right-aligned at right and centered on cy (DESIGN.md §7.6). The abbreviation
 * is used when the full word does not fit w. */
static void prv_label(GContext *ctx, StringId full, StringId abbrev, int right, int w, int cy) {
  int lh = 14;
  const char *text = l10n_get(full);
  GFont f = prv_fit(text, w, 1, &lh);
  if (prv_size(text, f).w > w) {
    text = l10n_get(abbrev);
  }
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_draw_text(ctx, text, f, GRect(right - w, cy - lh / 2 - lh / 5, w, lh + 8),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentRight, NULL);
}

/* Ball of diameter d centered on c. Stripes are white with a band, horizontal (angle 0) or
 * vertical (90); 45-degree bands are illegible at this size. */
static void prv_ball(GContext *ctx, GPoint c, int d, GColor col, bool stripe, int angle) {
  int r2 = d * d;  /* half-pixel units: compare (2dx+1)^2 + (2dy+1)^2 with d^2 */
  for (int py = 0; py < d; py++) {
    for (int px = 0; px < d; px++) {
      int dx = 2 * px + 1 - d;
      int dy = 2 * py + 1 - d;
      if (dx * dx + dy * dy > r2) {
        continue;
      }
      GColor pc = col;
      if (stripe) {
#if defined(PBL_COLOR)
        int along = (angle == 90) ? dx : dy;
        pc = (along * along * 100 <= 16 * r2) ? col : GColorWhite;  /* band: 40 % of d */
#else
        pc = GColorWhite;
#endif
      }
      graphics_context_set_stroke_color(ctx, pc);
      graphics_draw_pixel(ctx, GPoint(c.x - d / 2 + px, c.y - d / 2 + py));
    }
  }
#if !defined(PBL_COLOR)
  /* Black and white: solids are filled, stripes are outlined. */
  if (stripe) {
    graphics_context_set_stroke_color(ctx, GColorBlack);
    graphics_context_set_stroke_width(ctx, 1);
    graphics_draw_circle(ctx, c, d / 2);
  }
#endif
}

static void prv_draw_rack(GContext *ctx, GPoint apex, bool small) {
  int bd = small ? 7 : 9;
  int pitch = bd + 1;         /* 1 px gap */
  int dy = pitch * 87 / 100;  /* row spacing: pitch * sin 60 */
  /* Legal 8-ball rack, apex on the foot spot: 8 in the center of row 3, a stripe and a solid
   * in the back corners, and the 6 kept away from the 8. Fixed at compile time (TBL-3). */
  static const struct {
    uint8_t num;
    uint8_t angle;
  } RACK[15] = {
      {1, 0},
      {11, 0}, {6, 0},
      {14, 90}, {8, 0}, {3, 0},
      {2, 0}, {13, 90}, {15, 0}, {4, 0},
      {9, 90}, {7, 0}, {12, 0}, {10, 90}, {5, 0},
  };
  /* Wood frame: the triangle of ball centers grown by s on every side. */
  int s = bd / 2 + 3;
  int base_cy = apex.y - 4 * dy;
  GPoint tri[3] = {GPoint(apex.x, apex.y + 2 * s),
                   GPoint(apex.x - 2 * pitch - s * 173 / 100, base_cy - s),
                   GPoint(apex.x + 2 * pitch + s * 173 / 100, base_cy - s)};
  graphics_context_set_stroke_color(ctx, THEME_WOOD);
  graphics_context_set_stroke_width(ctx, small ? 1 : 2);
  for (int i = 0; i < 3; i++) {
    graphics_draw_line(ctx, tri[i], tri[(i + 1) % 3]);
  }
  int idx = 0;
  for (int row = 0; row < 5; row++) {
    for (int k = 0; k <= row; k++, idx++) {
      GPoint p = GPoint(apex.x + ((2 * k - row) * pitch) / 2, apex.y - row * dy);
      prv_ball(ctx, p, bd, theme_rack_ball(RACK[idx].num), RACK[idx].num > 8, RACK[idx].angle);
    }
  }
}

static void prv_direction_hint(GContext *ctx, GPoint c, bool vertical, bool reverse) {
  int direction = reverse ? -1 : 1;
  GPoint tip = vertical ? GPoint(c.x, c.y + 3 * direction)
                        : GPoint(c.x + 3 * direction, c.y);
  GPoint a = vertical ? GPoint(c.x - 3, c.y - 2 * direction)
                      : GPoint(c.x - 2 * direction, c.y - 3);
  GPoint b = vertical ? GPoint(c.x + 3, c.y - 2 * direction)
                      : GPoint(c.x - 2 * direction, c.y + 3);
  graphics_context_set_stroke_color(ctx, PBL_IF_COLOR_ELSE(GColorBlack, GColorWhite));
  graphics_context_set_stroke_width(ctx, 3);
  graphics_draw_line(ctx, a, tip);
  graphics_draw_line(ctx, tip, b);
  graphics_context_set_stroke_color(ctx, PBL_IF_COLOR_ELSE(GColorWhite, GColorBlack));
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, a, tip);
  graphics_draw_line(ctx, tip, b);
}

static void prv_update(Layer *layer, GContext *ctx) {
  const TableSetup *t = settings_table();
  GRect full = layer_get_bounds(layer);
  const bool round = PBL_IF_ROUND_ELSE(true, false);
  const bool small = full.size.w < 180;
  /* Button rows and the right edge shared with the ball screens (DESIGN.md §7.2). */
  BallLayout bl = layout_ball(full, full);
  const int label_w = small ? 40 : 52;
  const int label_gap = small ? 4 : 6;
  const int label_right = bl.down_right;
  graphics_context_set_fill_color(ctx, round ? PBL_IF_COLOR_ELSE(GColorDarkGray, GColorWhite)
                                             : GColorBlack);
  graphics_fill_rect(ctx, full, 0, GCornerNone);

  /* Not to scale. Rect: the table takes the left of the display and the labels the right. Round:
   * the table is narrower than the circle is wide, so its corners stay inside it and the labels
   * have room on the right. */
  GRect outer = round ? GRect(42, (full.size.h - 180) / 2, 134, 180)
                      : GRect(0, 0, label_right - label_w - label_gap, full.size.h);
  int rail = small ? 9 : 12;
  GRect cloth = grect_inset(outer, GEdgeInsets(rail));
  int cx0 = cloth.origin.x, cy0 = cloth.origin.y;
  int cx1 = cx0 + cloth.size.w - 1, cy1 = cy0 + cloth.size.h - 1;
  int mid_y = cy0 + cloth.size.h / 2;

  graphics_context_set_fill_color(ctx, THEME_WOOD);
  graphics_fill_rect(ctx, outer, round ? 6 : 0, round ? GCornersAll : GCornerNone);
  graphics_context_set_fill_color(ctx, THEME_CLOTH);
  graphics_fill_rect(ctx, cloth, 0, GCornerNone);

  int pr = rail * 2 / 3 + 1;
  GPoint pockets[6] = {GPoint(cx0, cy0), GPoint(cx1, cy0), GPoint(cx0, mid_y),
                       GPoint(cx1, mid_y), GPoint(cx0, cy1), GPoint(cx1, cy1)};
  for (int i = 0; i < 6; i++) {
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_circle(ctx, pockets[i], pr);
#if !defined(PBL_COLOR)
    graphics_context_set_stroke_color(ctx, GColorWhite);
    graphics_draw_circle(ctx, pockets[i], pr);
#endif
  }

  /* Diamonds: three per half long rail and three per short rail. */
  graphics_context_set_fill_color(ctx, PBL_IF_COLOR_ELSE(GColorPastelYellow, GColorWhite));
  int dr = small ? 1 : 2;
  for (int i = 1; i < 8; i++) {
    if (i == 4) {
      continue;
    }
    int y = cy0 + cloth.size.h * i / 8;
    graphics_fill_circle(ctx, GPoint(outer.origin.x + rail / 2, y), dr);
    graphics_fill_circle(ctx, GPoint(outer.origin.x + outer.size.w - 1 - rail / 2, y), dr);
  }
  for (int i = 1; i < 4; i++) {
    int x = cx0 + cloth.size.w * i / 4;
    graphics_fill_circle(ctx, GPoint(x, outer.origin.y + rail / 2), dr);
    graphics_fill_circle(ctx, GPoint(x, outer.origin.y + outer.size.h - 1 - rail / 2), dr);
  }

  /* Dashed foot and head strings through the second diamonds. */
  GColor line = PBL_IF_COLOR_ELSE(GColorWhite, GColorBlack);
  int foot_y = cy0 + cloth.size.h / 4;
  int head_y = cy0 + cloth.size.h * 3 / 4;
  graphics_context_set_stroke_color(ctx, line);
  graphics_context_set_stroke_width(ctx, 1);
  for (int x = cx0 + pr; x <= cx1 - pr; x++) {
    if (((x - cx0) / 2) % 2 == 0) {
      graphics_draw_pixel(ctx, GPoint(x, head_y));
      graphics_draw_pixel(ctx, GPoint(x, foot_y));
    }
  }

  static const StringId SIZE_LABEL[TABLE_SIZE_COUNT] = {STR_SIZE_7, STR_SIZE_8, STR_SIZE_8_5,
                                                        STR_SIZE_9};
  int lw = cloth.size.w - 2 * (pr + 4);
  int lh = 14;
  GFont f = prv_fit(l10n_get(SIZE_LABEL[t->size]), lw, small ? 1 : 0, &lh);
  graphics_context_set_text_color(ctx, line);
  graphics_draw_text(ctx, l10n_get(SIZE_LABEL[t->size]), f,
                     GRect(cx0 + pr + 4, mid_y - lh / 2 - lh / 5, lw, lh + 8),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);

  prv_draw_rack(ctx, GPoint(cx0 + cloth.size.w / 2, foot_y), small);

  /* The final vertical position touches the head cushion. */
  int ball_r = (small ? 7 : 9) / 2;
  int x0 = cx0 + 3 + ball_r, x1 = cx1 - 3 - ball_r;
  int y0 = head_y, y1 = cy1 - ball_r;
  GPoint cue = GPoint(x0 + (x1 - x0) * t->hpos / (TABLE_HPOS_COUNT - 1),
                     y0 + (y1 - y0) * t->vpos / (TABLE_VPOS_COUNT - 1));
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_circle(ctx, cue, ball_r);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_draw_circle(ctx, cue, ball_r);

  int hint_offset = ball_r + 9;
  int hint_x = cue.x + (s_horizontal_reverse ? -hint_offset : hint_offset);
  int hint_y = cue.y + (s_vertical_reverse ? -hint_offset : hint_offset);
  int min_x = outer.origin.x + 4, max_x = outer.origin.x + outer.size.w - 5;
  int min_y = outer.origin.y + 4, max_y = outer.origin.y + outer.size.h - 5;
  if (hint_x < min_x) {
    hint_x = min_x;
  } else if (hint_x > max_x) {
    hint_x = max_x;
  }
  if (hint_y < min_y) {
    hint_y = min_y;
  } else if (hint_y > max_y) {
    hint_y = max_y;
  }
  prv_direction_hint(ctx, GPoint(hint_x, cue.y), false, s_horizontal_reverse);
  prv_direction_hint(ctx, GPoint(cue.x, hint_y), true, s_vertical_reverse);

  /* Each label names the direction its button moves the cue ball now (Select: horizontal,
   * Down: vertical). Up changes the table length. */
  prv_label(ctx, STR_LENGTH, STR_LENGTH_SHORT, label_right, label_w, bl.up_hint_cy);
  prv_label(ctx, s_horizontal_reverse ? STR_LEFT : STR_RIGHT, s_horizontal_reverse ? STR_LEFT : STR_RIGHT,
            label_right, label_w, bl.center.y);
  prv_label(ctx, s_vertical_reverse ? STR_FORWARD : STR_BACK_MOVE,
            s_vertical_reverse ? STR_FORWARD_SHORT : STR_BACK_MOVE, label_right, label_w, bl.down_cy);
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
  prv_close();
}

static void prv_activity(void) {
  if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
  if (s_idle) {
    app_timer_reschedule(s_idle, SETUP_IDLE_MS);
  } else {
    s_idle = app_timer_register(SETUP_IDLE_MS, prv_idle, NULL);
  }
}

static void prv_apply(TableChange change, bool previous_size) {
  TableSetup t = *settings_table();
  switch (change) {
    case TABLE_CHANGE_SIZE:
      t.size = (t.size + (previous_size ? TABLE_SIZE_COUNT - 1 : 1)) % TABLE_SIZE_COUNT;
      break;
    case TABLE_CHANGE_HORIZONTAL:
      t.hpos = (t.hpos + (s_horizontal_reverse ? TABLE_HPOS_COUNT - 1 : 1)) % TABLE_HPOS_COUNT;
      break;
    case TABLE_CHANGE_VERTICAL:
      t.vpos = (t.vpos + (s_vertical_reverse ? TABLE_VPOS_COUNT - 1 : 1)) % TABLE_VPOS_COUNT;
      break;
  }
  settings_set_table(&t);
  settings_save_table();
  BS_LOG(APP_LOG_LEVEL_INFO, "setup size=%d h=%d v=%d", t.size, t.hpos, t.vpos);
  prv_activity();
}

static void prv_up(ClickRecognizerRef r, void *c) { prv_apply(TABLE_CHANGE_SIZE, false); }
static void prv_select(ClickRecognizerRef r, void *c) { prv_apply(TABLE_CHANGE_HORIZONTAL, false); }
static void prv_down(ClickRecognizerRef r, void *c) { prv_apply(TABLE_CHANGE_VERTICAL, false); }
static void prv_back(ClickRecognizerRef r, void *c) { prv_close(); }
static void prv_long_up(ClickRecognizerRef r, void *c) { prv_apply(TABLE_CHANGE_SIZE, true); }
static void prv_long_select(ClickRecognizerRef r, void *c) {
  s_horizontal_reverse = !s_horizontal_reverse;
  BS_LOG(APP_LOG_LEVEL_INFO, "setup horizontal direction=%d", s_horizontal_reverse ? -1 : 1);
  prv_activity();
}
static void prv_long_down(ClickRecognizerRef r, void *c) {
  s_vertical_reverse = !s_vertical_reverse;
  BS_LOG(APP_LOG_LEVEL_INFO, "setup vertical direction=%d", s_vertical_reverse ? -1 : 1);
  prv_activity();
}

static void prv_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_UP, prv_up);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_down);
  window_single_click_subscribe(BUTTON_ID_BACK, prv_back);
  window_long_click_subscribe(BUTTON_ID_UP, 0, prv_long_up, NULL);
  window_long_click_subscribe(BUTTON_ID_SELECT, 0, prv_long_select, NULL);
  window_long_click_subscribe(BUTTON_ID_DOWN, 0, prv_long_down, NULL);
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
  settings_save_table();
  if (s_on_closed) {
    s_on_closed();
  }
}

void table_window_open(TableClosedHandler on_closed) {
  if (s_window) {
    return;
  }
  s_on_closed = on_closed;
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_click_config_provider(s_window, prv_clicks);
  window_set_window_handlers(s_window, (WindowHandlers){.load = prv_load, .unload = prv_unload});
  window_stack_push(s_window, true);
  const TableSetup *t = settings_table();
  BS_LOG(APP_LOG_LEVEL_INFO, "setup opened size=%d h=%d v=%d", t->size, t->hpos, t->vpos);
  prv_activity();
}
