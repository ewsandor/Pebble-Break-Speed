/* Logging (DESIGN.md §4.5). Release builds log errors only; debug builds log every level.
 * Never log audio sample values (MEA-2). */
#pragma once

#include <pebble.h>

#if defined(BREAKSPEED_DEBUG)
#define BS_LOG(level, ...) APP_LOG(level, __VA_ARGS__)
#else
#define BS_LOG(level, ...)                                  \
  do {                                                      \
    if ((level) == APP_LOG_LEVEL_ERROR) {                   \
      APP_LOG(level, __VA_ARGS__);                          \
    }                                                       \
  } while (0)
#endif
