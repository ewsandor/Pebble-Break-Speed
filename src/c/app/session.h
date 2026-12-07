/* Session statistics for one app launch; never persisted (BRK-8). */
#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  uint16_t kept;
  uint16_t miscues;
  uint32_t last_mm_s;
  uint32_t high_mm_s;
  uint32_t low_mm_s;
  uint32_t mean_mm_s;
} SessionStats;

void session_keep(uint32_t mm_per_s);
void session_miscue(void);
const SessionStats *session_stats(void);
