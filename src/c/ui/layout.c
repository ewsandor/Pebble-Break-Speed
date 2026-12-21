#include "layout.h"

/* Button centers in display pixels, from the SDK emulator bezel art (DESIGN.md §7.2):
 *   emery  Back and Up y 40, Select 112-114 (center), Down y 188
 *   flint  Back and Up y 23, Select 84-85 (center), Down y 145
 *   gabbro Back and Select on the horizontal center line; Up and Down about 24° above and below
 * Hints are centered on these rows where the clock and the bottom line leave room. */
#define EMERY_UP_CY 40
#define EMERY_DOWN_CY 188
#define FLINT_UP_CY 28    /* button at 23 (firmware icon 33); 28 clears the clock and mirrors Down */
#define FLINT_DOWN_CY 142 /* button at 145; 142 leaves the bottom line room below */

BallLayout layout_ball(GRect full, GRect unobstructed) {
  BallLayout l;
  int w = full.size.w;
  int h = full.size.h;
  l.small = w < 180;
  /* Bitham 42 Bold is the largest system font with capitals. flint keeps Bitham 30 Black: a
   * circle for Bitham 42 would leave too little room for its side labels ("Cancel"). */
  l.big_glyph = !l.small;
#if defined(PBL_ROUND)
  (void)unobstructed;
  /* The whole display is the ball; text stays inside the circle and above the dome. The stripe
   * is 3/8 of the display: the Down hint sits just below it, level with the Down button. */
  int stripe_h = h * 3 / 8;
  l.stripe = GRect(0, (h - stripe_h) / 2, w, stripe_h);
  int stripe_bottom = l.stripe.origin.y + stripe_h;
  l.center = GPoint(w / 2, l.stripe.origin.y + stripe_h / 2);
  l.round = true;
  l.radius = stripe_h / 2 - 4;
  l.margin = 14;
  l.gap = 8;
  l.clock_cy = 26;
  l.top_cy = l.stripe.origin.y - 16;
  l.title_cy = (l.clock_cy + l.top_cy) / 2;
  l.up_cy = l.top_cy;
  l.down_cy = stripe_bottom + 12;
  l.down_right = w - 26;
  l.up_hint_cy = l.stripe.origin.y - 12;  /* mirrors the Down hint about the center line */
  l.up_right = w - 26;
  l.info_cy = l.down_cy + 21;
  l.info_w = 175;
  l.bottom_cy = l.info_cy + 20;
  l.bottom_w = 150;
#else
  /* Half the display height, centered on the display and the Select button, between the Up/Back
   * and Down rows. */
  int stripe_h = h / 2;
  l.stripe = GRect(0, (h - stripe_h) / 2, w, stripe_h);
  l.center = GPoint(w / 2, l.stripe.origin.y + stripe_h / 2);
  l.round = false;
  l.radius = l.small ? 23 : 31;
  l.margin = l.small ? 2 : 4;
  l.gap = l.small ? 2 : 4;
  int reserve = h - unobstructed.size.h;
  int min_reserve = l.small ? LAYOUT_INDICATOR_FLINT : LAYOUT_INDICATOR_EMERY;
  if (reserve < min_reserve) {
    reserve = min_reserve;
  }
  int indicator_y = h - reserve;
  l.clock_cy = l.small ? 10 : 12;
  l.up_cy = l.small ? FLINT_UP_CY : EMERY_UP_CY;
  l.top_cy = l.up_cy;
  l.title_cy = l.up_cy;
  l.info_cy = l.up_cy;
  l.info_w = w - 2 * l.margin;
  l.down_cy = l.small ? FLINT_DOWN_CY : EMERY_DOWN_CY;
  l.down_right = w - l.margin;
  l.up_hint_cy = l.up_cy;
  l.up_right = w - l.margin;
  l.bottom_cy = indicator_y + reserve / 2;
  if (l.bottom_cy < l.down_cy + 18) {
    l.bottom_cy = l.down_cy + 18;
  }
  l.bottom_w = w - 2 * l.margin;
#endif
  return l;
}
