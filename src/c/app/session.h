/* Session statistics for one app launch; never persisted (BRK-8). The data and its math are in
 * core/session_stats. */
#pragma once

#include "../core/session_stats.h"

void session_keep(uint32_t mm_per_s);
void session_miscue(void);
const SessionStats *session_stats(void);
