/* Microphone capture, frame-continuity guard and detector feed (DESIGN.md §6.3, §8.1). */
#pragma once

#include <pebble.h>

#include "../core/break_detect.h"
#include "../core/table_geometry.h"

typedef void (*AudioEventHandler)(BdEvent event);
typedef void (*AudioStoppedHandler)(MicCaptureStopReason reason);

/* Starts capture and calibration for the given geometry. */
MicCaptureStartResult audio_input_start(const BreakGeometry *geometry, AudioEventHandler on_event,
                                        AudioStoppedHandler on_stopped);
void audio_input_stop(void);
bool audio_input_active(void);
/* True while a cue strike waits for its rack impact. */
bool audio_input_timing(void);
