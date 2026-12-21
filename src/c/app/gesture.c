#include "gesture.h"

#include <pebble.h>

#include "log.h"

/* Shakes within this window of an accepted flick or of a vibration are dropped, in case the
 * motor reads as a shake. Provisional, longer than the long pulse; set on hardware (E-13). */
#define GESTURE_DEBOUNCE_MS 800

static GestureHandler s_handler;
static bool s_subscribed;
static AppTimer *s_window;

static void prv_window_end(void *context) { s_window = NULL; }

/* An app timer, not the wall clock: the emulator's seconds and milliseconds are not in step. */
static void prv_open_window(void) {
  if (s_window) {
    app_timer_reschedule(s_window, GESTURE_DEBOUNCE_MS);
  } else {
    s_window = app_timer_register(GESTURE_DEBOUNCE_MS, prv_window_end, NULL);
  }
}

static void prv_tap(AccelAxisType axis, int32_t direction) {
  if (s_window) {
    BS_LOG(APP_LOG_LEVEL_DEBUG, "flick ignored axis=%d", (int)axis);
    return;
  }
  BS_LOG(APP_LOG_LEVEL_DEBUG, "flick axis=%d", (int)axis);
  if (s_handler) {
    prv_open_window();
    s_handler();
  }
}

void gesture_note_vibration(void) { prv_open_window(); }

void gesture_set_enabled(bool enabled, GestureHandler handler) {
  s_handler = handler;
  if (enabled && !s_subscribed) {
    accel_tap_service_subscribe(prv_tap);
  } else if (!enabled && s_subscribed) {
    accel_tap_service_unsubscribe();
  }
  s_subscribed = enabled;
}
