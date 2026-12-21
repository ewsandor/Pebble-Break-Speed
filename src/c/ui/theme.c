#include "theme.h"

#if defined(PBL_COLOR)
static const uint8_t BALL_ARGB[8] = {
    GColorYellowARGB8, GColorBlueARGB8,   GColorRedARGB8,           GColorPurpleARGB8,
    GColorOrangeARGB8, GColorIslamicGreenARGB8, GColorBulgarianRoseARGB8, GColorBlackARGB8,
};
#endif

GColor theme_ball(uint8_t ball, bool *solid) {
#if defined(PBL_COLOR)
  if (ball < 1 || ball > 15) {
    *solid = false;
    return GColorBlack;
  }
  *solid = ball <= 8;
  return (GColor){.argb = BALL_ARGB[(ball - 1) % 8]};
#else
  (void)ball;
  *solid = false;
  return GColorBlack;
#endif
}

GColor theme_rack_ball(uint8_t ball) {
#if defined(PBL_COLOR)
  if (ball == 6 || ball == 14) {
    return GColorDarkGreen;
  }
  bool solid;
  return theme_ball(ball, &solid);
#else
  (void)ball;
  return GColorBlack;
#endif
}

GColor theme_band(GoalBand band) {
  switch (band) {
    case BAND_EXCELLENT:
      return PBL_IF_COLOR_ELSE(GColorIslamicGreen, GColorBlack);
    case BAND_FAIR:
      return PBL_IF_COLOR_ELSE(GColorYellow, GColorBlack);
    case BAND_POOR:
      return PBL_IF_COLOR_ELSE(GColorBulgarianRose, GColorBlack);
    default:
      return GColorBlack;
  }
}

GColor theme_stats_bar(GoalBand band) {
#if defined(PBL_COLOR)
  switch (band) {
    case BAND_AVERAGE:
      return GColorMintGreen;
    case BAND_FAIR:
      return GColorYellow;
    case BAND_POOR:
      return GColorRed;
    default:
      return GColorWhite;  /* Excellent, and no goals */
  }
#else
  (void)band;
  return GColorBlack;
#endif
}

GColor theme_on(GColor color) {
#if defined(PBL_COLOR)
  if (gcolor_equal(color, GColorYellow) || gcolor_equal(color, GColorOrange)) {
    return GColorBlack;
  }
#endif
  (void)color;
  return GColorWhite;
}
