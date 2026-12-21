/* Color roles (DESIGN.md §7.1). Black-and-white displays use black stripes with white text. */
#pragma once

#include <pebble.h>

#include "../core/speed.h"

#define THEME_STANDBY PBL_IF_COLOR_ELSE(GColorCobaltBlue, GColorBlack)
#define THEME_CALIBRATING PBL_IF_COLOR_ELSE(GColorYellow, GColorBlack)
#define THEME_READY PBL_IF_COLOR_ELSE(GColorIslamicGreen, GColorBlack)
#define THEME_ERROR PBL_IF_COLOR_ELSE(GColorRed, GColorBlack)
#define THEME_KEPT THEME_READY
#define THEME_MISCUE THEME_ERROR
#define THEME_INDETERMINATE GColorBlack
#define THEME_CLOTH PBL_IF_COLOR_ELSE(GColorIslamicGreen, GColorWhite)
#define THEME_WOOD PBL_IF_COLOR_ELSE(GColorWindsorTan, GColorBlack)

/* Pool ball 1..15: color, and whether it is a solid. Always a stripe on black and white. */
GColor theme_ball(uint8_t ball, bool *solid);
/* Rack color for ball 1..15; the 6 and 14 use dark green to stand out from the cloth. */
GColor theme_rack_ball(uint8_t ball);
/* Goal color for a band other than BAND_NONE and BAND_AVERAGE. */
GColor theme_band(GoalBand band);
/* Bar color on the Stats trend plot (STA-4). Not the result screen's palette: maroon is nearly
 * black on the cloth, so Poor is bright red here, and Excellent is white because green is invisible
 * on the green cloth. BAND_NONE (no goals) is white. Black on black-and-white displays. */
GColor theme_stats_bar(GoalBand band);
/* Text color on a stripe or solid of this color. */
GColor theme_on(GColor color);
