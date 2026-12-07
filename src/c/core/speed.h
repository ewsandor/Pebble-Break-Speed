/* Speed conversion, goals and ball colors (DESIGN.md §6.1, §6.3, §7.5). C99, no Pebble SDK. */
#pragma once

#include <stdint.h>

#include "table_geometry.h"

/* Results outside this range are ignored without a result (MEA-7). */
#define SPEED_MIN_MPH 5u
#define SPEED_MAX_MPH 40u
#define SPEED_DISPLAY_CAP 99u

typedef enum { UNIT_MPH = 0, UNIT_KMH = 1 } SpeedUnit;

/* Goals in whole display units; 0 means not set. */
typedef struct {
  uint8_t excellent;  /* at or above */
  uint8_t fair;       /* below */
  uint8_t poor;       /* below */
} Goals;

typedef enum { BAND_NONE, BAND_EXCELLENT, BAND_AVERAGE, BAND_FAIR, BAND_POOR } GoalBand;

uint32_t speed_mph_to_mm_per_s(uint32_t mph);
/* Accepted onset interval for the geometry and speed limits, in samples. */
void speed_window(const BreakGeometry *g, uint32_t rate_hz, uint32_t *min_interval,
                  uint32_t *max_interval);
/* Average speed over the travel; 0 if the interval is not longer than the propagation delay. */
uint32_t speed_mm_per_s(const BreakGeometry *g, uint32_t interval_samples, uint32_t rate_hz);
/* Rounds to whole units and caps at 99. */
uint8_t speed_display(uint32_t mm_per_s, SpeedUnit unit);
/* Compares the displayed number, so the color always agrees with it. */
GoalBand speed_band(uint8_t displayed, const Goals *goals);
/* Pool ball 1..15 for the displayed number, repeating from 16; 0 for 0. */
uint8_t speed_ball(uint8_t displayed);
