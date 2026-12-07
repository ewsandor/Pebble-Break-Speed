#include "audio_input.h"

#include "../core/speed.h"
#include "log.h"

/* A drop shows as wall-clock time running ahead of the sample count by more than one frame
 * plus jitter. The jitter allowance is provisional (E-2). */
#define FRAME_MS 20
#define GUARD_JITTER_MS 12

static BdDetector s_detector;
static AudioEventHandler s_on_event;
static AudioStoppedHandler s_on_stopped;
static bool s_active;
static uint64_t s_samples;
static int64_t s_elapsed_ms;
static time_t s_last_s;
static uint16_t s_last_ms;
static int32_t s_min_lag_ms;

/* Runs on the app task for every 20 ms frame; keeps nothing beyond this frame (MEA-2). */
static void prv_data(const int16_t *samples, size_t count, void *context) {
  if (!s_active) {
    return;
  }
  time_t now_s;
  uint16_t now_ms;
  time_ms(&now_s, &now_ms);
  bool first = s_samples == 0;
  bool drop = false;
  if (!first) {
    /* Frames arrive well under a second apart, so the millisecond field alone gives the
     * elapsed time. It also tolerates clocks whose seconds and milliseconds are not in step,
     * as in the emulator. A gap of two or more seconds is always a drop. */
    s_elapsed_ms += (now_ms + 1000 - s_last_ms) % 1000;
    drop = now_s - s_last_s >= 2;
  }
  s_last_s = now_s;
  s_last_ms = now_ms;
  s_samples += count;
  int32_t lag = (int32_t)(s_elapsed_ms - (int64_t)((s_samples - count) * 1000 /
                                                  MIC_CAPTURE_SAMPLE_RATE));
  if (first || lag < s_min_lag_ms) {
    s_min_lag_ms = lag;
  } else if (drop || lag - s_min_lag_ms > FRAME_MS + GUARD_JITTER_MS) {
    BS_LOG(APP_LOG_LEVEL_WARNING, "frame drop suspected, lag %d ms", (int)(lag - s_min_lag_ms));
    bd_mark_discontinuity(&s_detector);
    s_min_lag_ms = lag;
  }

  BdEvent event = bd_process(&s_detector, samples, count);
  if (event.type != BD_NONE && s_on_event) {
    s_on_event(event);
  }
}

static void prv_stopped(MicCaptureStopReason reason, void *context) {
  BS_LOG(APP_LOG_LEVEL_INFO, "capture stopped, reason %d", (int)reason);
  s_active = false;
  if (s_on_stopped) {
    s_on_stopped(reason);
  }
}

MicCaptureStartResult audio_input_start(const BreakGeometry *geometry, AudioEventHandler on_event,
                                        AudioStoppedHandler on_stopped) {
  BdConfig cfg = {MIC_CAPTURE_SAMPLE_RATE, bd_default_tuning()};
  bd_init(&s_detector, &cfg);
  uint32_t lo, hi;
  speed_window(geometry, MIC_CAPTURE_SAMPLE_RATE, &lo, &hi);
  bd_set_window(&s_detector, lo, hi);
  s_on_event = on_event;
  s_on_stopped = on_stopped;
  s_samples = 0;
  s_elapsed_ms = 0;
  s_min_lag_ms = 0;
  MicCaptureStartResult result = mic_capture_start(
      (MicCaptureHandlers){.data = prv_data, .stopped = prv_stopped}, NULL);
  s_active = result == MicCaptureStartOk;
  BS_LOG(APP_LOG_LEVEL_INFO, "capture start %d, window %lu-%lu samples", (int)result,
         (unsigned long)lo, (unsigned long)hi);
  return result;
}

void audio_input_stop(void) {
  if (s_active) {
    s_active = false;
    mic_capture_stop();
  }
}

bool audio_input_active(void) { return s_active; }

bool audio_input_timing(void) { return s_active && bd_is_timing(&s_detector); }
