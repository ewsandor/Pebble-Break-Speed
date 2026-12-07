#include "feedback.h"

#include <pebble.h>

void feedback_break_detected(void) {
  vibes_short_pulse();
  light_enable_interaction();
}
