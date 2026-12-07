#include "session.h"

static SessionStats s_stats;
static uint64_t s_sum_mm_s;

void session_keep(uint32_t mm_per_s) {
  if (s_stats.kept == 0 || mm_per_s > s_stats.high_mm_s) {
    s_stats.high_mm_s = mm_per_s;
  }
  if (s_stats.kept == 0 || mm_per_s < s_stats.low_mm_s) {
    s_stats.low_mm_s = mm_per_s;
  }
  s_stats.kept++;
  s_sum_mm_s += mm_per_s;
  s_stats.mean_mm_s = (uint32_t)((s_sum_mm_s + s_stats.kept / 2) / s_stats.kept);
  s_stats.last_mm_s = mm_per_s;
}

void session_miscue(void) { s_stats.miscues++; }

const SessionStats *session_stats(void) { return &s_stats; }
