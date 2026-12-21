/* Session statistics and event history for one app launch; never persisted (BRK-8, STA-6).
 * C99, no Pebble SDK, no dynamic allocation. */
#pragma once

#include <stdint.h>

/* Kept breaks and miscues remembered, oldest dropped first. */
#define STATS_HISTORY 64

typedef struct {
  uint16_t kept;
  uint16_t miscues;
  uint32_t last_mm_s;
  uint32_t high_mm_s;
  uint32_t low_mm_s;
  uint32_t mean_mm_s;
  uint64_t sum_mm_s;
  uint16_t events[STATS_HISTORY];  /* ring buffer: kept speed in mm/s, 0 for a miscue */
  uint8_t head;                    /* next write position */
  uint8_t count;                   /* events stored, at most STATS_HISTORY */
} SessionStats;

void session_stats_init(SessionStats *s);
/* A kept break. The average, high and low use kept breaks only (BRK-8). */
void session_stats_keep(SessionStats *s, uint32_t mm_per_s);
void session_stats_miscue(SessionStats *s);
/* Event i counted from the oldest stored (0) to the newest (count - 1): the kept speed in mm/s,
 * or 0 for a miscue. 0 when i is out of range. */
uint16_t session_stats_event(const SessionStats *s, uint8_t i);
