#include "gesture.h"

#include <pebble.h>

#include "log.h"

static GestureHandler s_handler;
static bool s_subscribed;

static void prv_tap(AccelAxisType axis, int32_t direction) {
  BS_LOG(APP_LOG_LEVEL_DEBUG, "flick axis=%d", (int)axis);
  if (s_handler) {
    s_handler();
  }
}

void gesture_set_enabled(bool enabled, GestureHandler handler) {
  s_handler = handler;
  if (enabled && !s_subscribed) {
    accel_tap_service_subscribe(prv_tap);
  } else if (!enabled && s_subscribed) {
    accel_tap_service_unsubscribe();
  }
  s_subscribed = enabled;
}
