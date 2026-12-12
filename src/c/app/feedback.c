#include "feedback.h"

#include <pebble.h>

#include "gesture.h"
#include "log.h"
#include "settings.h"

static bool prv_enabled(void) { return settings_get()->vibrate != 0; }

static void prv_long(void) {
  BS_LOG(APP_LOG_LEVEL_INFO, "vibe long");
  gesture_note_vibration();
  vibes_long_pulse();
}

static void prv_double(void) {
  BS_LOG(APP_LOG_LEVEL_INFO, "vibe double");
  gesture_note_vibration();
  vibes_double_pulse();
}

void feedback_started(void) {
  if (prv_enabled()) {
    prv_long();
  }
}

void feedback_stopped(void) {
  if (prv_enabled()) {
    BS_LOG(APP_LOG_LEVEL_INFO, "vibe short");
    gesture_note_vibration();
    vibes_cancel();
    vibes_short_pulse();
  }
}

void feedback_error(void) {
  if (prv_enabled()) {
    prv_double();
  }
}

void feedback_break_detected(bool valid) {
  if (prv_enabled()) {
    if (valid) {
      prv_long();
    } else {
      prv_double();
    }
  }
  BS_LOG(APP_LOG_LEVEL_INFO, "backlight");
  light_enable_interaction();
}
