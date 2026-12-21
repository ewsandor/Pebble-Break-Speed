/* Stats window (DESIGN.md §7.x, STA-1 … STA-6): session statistics and a trend plot. */
#pragma once

#include <pebble.h>

typedef void (*StatsClosedHandler)(void);

/* Pushes the Stats window. It returns after STATS_IDLE_MS without a press, or on Back, and then
 * calls on_closed. The data is read once on opening: the microphone is off, so no break can
 * arrive. */
void stats_window_open(StatsClosedHandler on_closed);

#define STATS_IDLE_MS 10000
