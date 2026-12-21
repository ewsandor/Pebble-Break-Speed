/* Vibration and backlight feedback (RDY-11, BRK-4, DESIGN.md §8.4). Every call honors the
 * Vibrate setting. Callers must have stopped capture first: the microphone hears the motor. */
#pragma once

#include <stdbool.h>

/* Long pulse: recording starts. */
void feedback_started(void);
/* Short pulse: recording stopped without a result; cancels a pulse still playing. */
void feedback_stopped(void);
/* Double pulse: a start failed or recording stopped on an error. */
void feedback_error(void);
/* Long pulse for a valid break, double for an indeterminate one; the backlight turns on
 * either way. */
void feedback_break_detected(bool valid);
