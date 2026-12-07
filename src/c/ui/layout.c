#include "layout.h"

BallLayout layout_ball(GRect full, GRect unobstructed) {
  BallLayout l;
  int w = full.size.w;
  int h = full.size.h;
  l.small = w < 180;
  /* The stripe is 3/8 of the display height, centered on the display and the Select button. */
  int stripe_h = h * 3 / 8;
  l.stripe = GRect(0, (h - stripe_h) / 2, w, stripe_h);
  int stripe_bottom = l.stripe.origin.y + stripe_h;
  l.center = GPoint(w / 2, l.stripe.origin.y + stripe_h / 2);
#if defined(PBL_ROUND)
  (void)unobstructed;
  /* The whole display is the ball; text stays inside the circle and above the dome. */
  l.round = true;
  l.radius = stripe_h / 2 - 4;
  l.margin = 14;
  l.gap = 8;
  int top_h = l.stripe.origin.y;
  l.clock_cy = 26;
  l.top_cy = top_h - 16;
  l.up_cy = top_h * 2 / 3;
  l.up_right = w - 34;
  l.info_cy = stripe_bottom + 12;
  l.down_cy = l.info_cy + 20;
  l.down_right = w - 40;
  l.bottom_cy = l.down_cy + 20;
  l.bottom_w = w - 2 * l.margin - 40;
#else
  l.round = false;
  l.radius = stripe_h * 3 / 8;
  l.margin = l.small ? 2 : 4;
  l.gap = l.small ? 2 : 4;
  int reserve = h - unobstructed.size.h;
  int min_reserve = l.small ? LAYOUT_INDICATOR_FLINT : LAYOUT_INDICATOR_EMERY;
  if (reserve < min_reserve) {
    reserve = min_reserve;
  }
  int indicator_y = h - reserve;
  l.clock_cy = l.small ? 10 : 12;
  l.up_cy = l.stripe.origin.y - (l.small ? 15 : 20);
  l.up_right = w - l.margin;
  l.top_cy = l.up_cy;
  l.info_cy = l.up_cy;
  l.down_cy = (stripe_bottom + indicator_y) / 2;
  l.down_right = w - l.margin;
  l.bottom_cy = indicator_y + reserve / 2;
  l.bottom_w = w - 2 * l.margin;
#endif
  return l;
}
