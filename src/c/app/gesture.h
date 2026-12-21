/* Wrist flick from the SDK shake events (RDY-3, DESIGN.md §8.3). */
#pragma once

#include <stdbool.h>

typedef void (*GestureHandler)(void);

/* Subscribes while enabled and unsubscribes otherwise; idempotent. */
void gesture_set_enabled(bool enabled, GestureHandler handler);

/* Records that the motor is running; shakes within GESTURE_DEBOUNCE_MS are dropped. */
void gesture_note_vibration(void);
