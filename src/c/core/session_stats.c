#include "session_stats.h"

#include <string.h>

static void prv_push(SessionStats *s, uint16_t event) {
  s->events[s->head] = event;
  s->head = (uint8_t)((s->head + 1) % STATS_HISTORY);
  if (s->count < STATS_HISTORY) {
    s->count++;
  }
}

void session_stats_init(SessionStats *s) { memset(s, 0, sizeof(*s)); }

void session_stats_keep(SessionStats *s, uint32_t mm_per_s) {
  if (s->kept == 0 || mm_per_s > s->high_mm_s) {
    s->high_mm_s = mm_per_s;
  }
  if (s->kept == 0 || mm_per_s < s->low_mm_s) {
    s->low_mm_s = mm_per_s;
  }
  s->kept++;
  s->sum_mm_s += mm_per_s;
  s->mean_mm_s = (uint32_t)((s->sum_mm_s + s->kept / 2) / s->kept);
  s->last_mm_s = mm_per_s;
  /* 0 marks a miscue in the history; kept speeds are 5 to 40 mph, far below 65535 mm/s. */
  prv_push(s, mm_per_s == 0 ? 1 : (mm_per_s > 0xFFFF ? 0xFFFF : (uint16_t)mm_per_s));
}

void session_stats_miscue(SessionStats *s) {
  s->miscues++;
  prv_push(s, 0);
}

uint16_t session_stats_event(const SessionStats *s, uint8_t i) {
  if (i >= s->count) {
    return 0;
  }
  uint8_t oldest = (uint8_t)((s->head + STATS_HISTORY - s->count) % STATS_HISTORY);
  return s->events[(oldest + i) % STATS_HISTORY];
}
