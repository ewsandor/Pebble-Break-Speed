#include "session.h"

static SessionStats s_stats;  /* zero-initialized: an empty session */

void session_keep(uint32_t mm_per_s) { session_stats_keep(&s_stats, mm_per_s); }

void session_miscue(void) { session_stats_miscue(&s_stats); }

const SessionStats *session_stats(void) { return &s_stats; }
