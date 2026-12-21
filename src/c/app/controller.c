#include "controller.h"

#include <pebble.h>

#include "../core/speed.h"
#include "../ui/ball_window.h"
#include "../ui/stats_window.h"
#include "../ui/table_window.h"
#include "../ui/theme.h"
#include "audio_input.h"
#include "feedback.h"
#include "gesture.h"
#include "l10n.h"
#include "log.h"
#include "session.h"
#include "settings.h"

#define AUTO_STANDBY_S 60
#define FEEDBACK_MS 1000
/* Capture starts this long after the start pulse so the motor is not heard while the noise
 * floor is measured. Provisional, longer than the long pulse; set on hardware (E-13). */
#define START_VIBE_GUARD_MS 700
#define SMALL_SCREEN (PBL_DISPLAY_WIDTH < 180)

typedef enum { ST_STANDBY, ST_CALIBRATING, ST_READY, ST_ERROR } UiState;
typedef enum { ERR_PERMISSION, ERR_BUSY, ERR_UNSUPPORTED } ErrorKind;
typedef enum { REVIEW_OFF, REVIEW_RESULT, REVIEW_FEEDBACK } ReviewPhase;

static const char *const STATE_NAMES[] = {"Standby", "Calibrating", "Ready", "Error"};

static BallWindow *s_status;
static BallWindow *s_result;
static UiState s_state;
static ErrorKind s_error;
static bool s_armed;           /* the user wants to listen; survives focus loss */
static bool s_overlay_open;
static bool s_overlay_was_armed;
static ReviewPhase s_review;
static bool s_result_valid;
static bool s_review_rearm;
static uint32_t s_result_mm_s;
static bool s_redraw_pending;  /* a clock redraw deferred while a break is being timed */
static AppTimer *s_standby_timer;
static AppTimer *s_review_timer;
static AppTimer *s_feedback_timer;
static AppTimer *s_start_timer;  /* pending capture start while the start pulse plays */

static void prv_start(void);
static void prv_toggle(void);

static void prv_keep_or_discard(void);

static void prv_flick(void) {
  if (s_review == REVIEW_RESULT) {
    s_review_rearm = true;
    prv_keep_or_discard();
  } else {
    prv_toggle();
  }
}

/* ------------------------------------------------------------------ text */

static const char *prv_unit(void) {
  return l10n_get(settings_get()->units == UNIT_KMH ? STR_UNIT_KMH : STR_UNIT_MPH);
}

static uint8_t prv_display(uint32_t mm_s) {
  return speed_display(mm_s, (SpeedUnit)settings_get()->units);
}

static void prv_stats(char *buf, size_t len) {
  const SessionStats *s = session_stats();
  buf[0] = '\0';
  if (s->kept) {
    snprintf(buf, len, l10n_get(STR_STATS_SHORT_FMT),
             prv_display(s->mean_mm_s), prv_display(s->high_mm_s), prv_display(s->low_mm_s));
  }
}

static void prv_counts(char *buf, size_t len) {
  const SessionStats *s = session_stats();
  buf[0] = '\0';
  if (!s->kept && !s->miscues) {
    return;
  }
  char breaks[16], miscues[16];
  snprintf(breaks, sizeof(breaks), l10n_get(s->kept == 1 ? STR_BREAK_ONE : STR_BREAK_MANY),
           s->kept);
  snprintf(miscues, sizeof(miscues),
           l10n_get(s->miscues == 1 ? STR_MISCUE_ONE : STR_MISCUE_MANY), s->miscues);
  snprintf(buf, len, "%s%s%s", breaks, l10n_get(STR_COUNT_JOIN), miscues);
}

/* ------------------------------------------------------------------ status window */

/* Includes the pending start: its state is Calibrating. */
static bool prv_listening(void) { return s_state == ST_CALIBRATING || s_state == ST_READY; }

static void prv_update_gesture(void) {
  bool on = settings_get()->flick && !s_overlay_open && s_review != REVIEW_FEEDBACK;
  gesture_set_enabled(on, prv_flick);
}

static void prv_refresh_status(void) {
  const SessionStats *stats = session_stats();
  bool flick = settings_get()->flick;
  BallModel m;
  memset(&m, 0, sizeof(m));
  m.up_hint = l10n_get(STR_STATS);
  m.down_hint = l10n_get(STR_TABLE);
  switch (s_state) {
    case ST_STANDBY:
      m.select_hint = l10n_get(STR_BEGIN);
      m.color = THEME_STANDBY;
      strcpy(m.glyph, "S");
      m.label = l10n_get(STR_STANDBY);
      m.label_short = l10n_get(STR_STANDBY_SHORT);
      if (flick) {
        strncpy(m.bottom, l10n_get(STR_FLICK_TO_BEGIN), sizeof(m.bottom) - 1);
      }
      break;
    case ST_CALIBRATING:
      m.select_hint = l10n_get(STR_CANCEL);
      m.color = THEME_CALIBRATING;
      strcpy(m.glyph, "C");
      m.label = l10n_get(STR_CALIBRATING);
      m.label_short = l10n_get(STR_CALIBRATING_SHORT);
      break;
    case ST_READY:
      m.select_hint = l10n_get(STR_CANCEL);
      m.color = THEME_READY;
      strcpy(m.glyph, "R");
      m.label = l10n_get(STR_READY);
      break;
    case ST_ERROR: {
      m.select_hint = l10n_get(STR_RETRY);
      m.color = THEME_ERROR;
      strcpy(m.glyph, "E");
      m.label = l10n_get(STR_ERROR);
      StringId title = s_error == ERR_PERMISSION ? STR_ERR_PERMISSION
                       : s_error == ERR_BUSY     ? STR_ERR_BUSY
                                                 : STR_ERR_UNSUPPORTED;
      StringId help = s_error == ERR_PERMISSION ? STR_ERR_PERMISSION_HELP
                      : s_error == ERR_BUSY     ? (flick ? STR_FLICK_TO_RETRY : STR_SELECT_TO_RETRY)
                                                : STR_ERR_UNSUPPORTED_HELP;
      strncpy(m.info, l10n_get(title), sizeof(m.info) - 1);
      strncpy(m.bottom, l10n_get(help), sizeof(m.bottom) - 1);
      break;
    }
  }
  if (s_state != ST_ERROR && s_state != ST_CALIBRATING && stats->kept) {
    snprintf(m.info, sizeof(m.info), l10n_get(STR_LAST_FMT), prv_display(stats->last_mm_s),
             prv_unit());
  }
  ball_window_set_model(s_status, &m);
}

static void prv_set_state(UiState state) {
  if (state != s_state) {
    BS_LOG(APP_LOG_LEVEL_INFO, "state %s", STATE_NAMES[state]);
  }
  s_state = state;
  prv_refresh_status();
}

/* ------------------------------------------------------------------ listening */

static void prv_cancel(AppTimer **timer) {
  if (*timer) {
    app_timer_cancel(*timer);
    *timer = NULL;
  }
}

static void prv_stop_listening(void) {
  audio_input_stop();
  prv_cancel(&s_standby_timer);
  prv_cancel(&s_start_timer);
}

/* A stop the user or a timeout asked for: disarm, Standby and the short pulse. Capture is
 * already off, so the pulse is never heard (§8.4). */
static void prv_stop_to_standby(void) {
  prv_stop_listening();
  s_armed = false;
  prv_set_state(ST_STANDBY);
  feedback_stopped();
}

static void prv_auto_standby(void *context) {
  s_standby_timer = NULL;
  BS_LOG(APP_LOG_LEVEL_INFO, "auto standby");
  prv_stop_to_standby();
}

static void prv_begin_capture(void);

static void prv_open_review(bool valid, uint32_t mm_s);

static void prv_audio_event(BdEvent event) {
  switch (event.type) {
    case BD_READY:
      prv_set_state(ST_READY);
      s_standby_timer = app_timer_register(AUTO_STANDBY_S * 1000, prv_auto_standby, NULL);
      break;
    case BD_BREAK:
    case BD_INDETERMINATE: {
      prv_stop_listening();
      bool valid = event.type == BD_BREAK;
      BreakGeometry g = geo_compute(settings_table());
      uint32_t interval = (uint32_t)(event.second_onset - event.first_onset);
      uint32_t mm_s = speed_mm_per_s(&g, interval, MIC_CAPTURE_SAMPLE_RATE);
      BS_LOG(APP_LOG_LEVEL_INFO, "break %s interval=%lu samples speed=%lu mm/s",
             valid ? "valid" : "indeterminate", (unsigned long)interval, (unsigned long)mm_s);
      if (valid && (mm_s < speed_mph_to_mm_per_s(SPEED_MIN_MPH) ||
                    mm_s > speed_mph_to_mm_per_s(SPEED_MAX_MPH))) {
        prv_begin_capture();  /* outside the 5-40 mph limits: silently keep listening */
        return;
      }
      feedback_break_detected(valid);
      prv_open_review(valid, mm_s);
      break;
    }
    default:
      break;
  }
}

static void prv_audio_stopped(MicCaptureStopReason reason) {
  prv_cancel(&s_standby_timer);
  if (reason == MicCaptureStopReasonPermissionRevoked) {
    s_armed = false;
    s_error = ERR_PERMISSION;
    prv_set_state(ST_ERROR);
    feedback_error();
  } else {
    prv_set_state(ST_STANDBY);  /* focus loss or interruption: stay armed (§5.6) */
  }
}

static void prv_begin_capture(void) {
  BreakGeometry g = geo_compute(settings_table());
  MicCaptureStartResult r = audio_input_start(&g, prv_audio_event, prv_audio_stopped);
  if (r == MicCaptureStartOk) {
    s_armed = true;
    prv_set_state(ST_CALIBRATING);
    return;
  }
  s_armed = false;
  switch (r) {
    case MicCaptureStartErrPermissionDenied:
      s_error = ERR_PERMISSION;
      break;
    case MicCaptureStartErrBusy:
    case MicCaptureStartErrNotForeground:
    case MicCaptureStartErrNoMemory:
      s_error = ERR_BUSY;
      break;
    default:
      s_error = ERR_UNSUPPORTED;
      break;
  }
  BS_LOG(APP_LOG_LEVEL_ERROR, "microphone start failed: %d", (int)r);
  prv_set_state(ST_ERROR);
  feedback_error();
}

static void prv_start_guard_done(void *context) {
  s_start_timer = NULL;
  prv_begin_capture();
}

/* The single start path. With Vibrate on, the pulse plays first and capture follows after
 * the guard, while the screen already shows Calibrating. */
static void prv_start(void) {
  if (!settings_get()->vibrate) {
    prv_begin_capture();
    return;
  }
  feedback_started();
  s_armed = true;
  prv_set_state(ST_CALIBRATING);
  s_start_timer = app_timer_register(START_VIBE_GUARD_MS, prv_start_guard_done, NULL);
}

static void prv_toggle(void) {
  if (s_overlay_open || s_review != REVIEW_OFF) {
    return;
  }
  if (prv_listening()) {
    prv_stop_to_standby();
  } else {
    prv_start();
  }
}

/* ------------------------------------------------------------------ overlays */

/* Table setup and Stats are opened from the status screen. The microphone is off while either is
 * open, and listening resumes through Calibrating when it closes (TBL-6, STA-1, STA-5). */
typedef void (*OverlayOpen)(void (*on_closed)(void));

static void prv_overlay_closed(void) {
  s_overlay_open = false;
  prv_update_gesture();
  if (s_overlay_was_armed) {
    prv_start();
  } else {
    prv_refresh_status();
  }
}

static void prv_open_overlay(OverlayOpen show) {
  s_overlay_was_armed = prv_listening();
  if (s_overlay_was_armed) {
    prv_stop_listening();
    prv_set_state(ST_STANDBY);
    feedback_stopped();
  }
  s_overlay_open = true;
  prv_update_gesture();
  show(prv_overlay_closed);
}

static void prv_status_down(ClickRecognizerRef r, void *c) { prv_open_overlay(table_window_open); }
static void prv_status_up(ClickRecognizerRef r, void *c) { prv_open_overlay(stats_window_open); }
static void prv_status_select(ClickRecognizerRef r, void *c) { prv_toggle(); }
static void prv_status_back(ClickRecognizerRef r, void *c) {
  if (prv_listening()) {
    prv_stop_to_standby();
  } else {
    window_stack_pop(true);
  }
}
/* Long Up is reserved on status screens; short Up opens Stats. */
static void prv_reserved(ClickRecognizerRef r, void *c) {}

static void prv_status_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_UP, prv_status_up);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_status_select);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_status_down);
  window_single_click_subscribe(BUTTON_ID_BACK, prv_status_back);
  window_long_click_subscribe(BUTTON_ID_UP, 0, prv_reserved, NULL);
}

/* ------------------------------------------------------------------ review */

static void prv_refresh_result(void) {
  BallModel m;
  memset(&m, 0, sizeof(m));
  if (s_review == REVIEW_FEEDBACK) {
    return;
  }
  if (s_result_valid) {
    uint8_t shown = prv_display(s_result_mm_s);
    GoalBand band = speed_band(shown, &settings_get()->goals);
    m.color = theme_ball(speed_ball(shown), &m.solid);
    if (band == BAND_EXCELLENT || band == BAND_FAIR || band == BAND_POOR) {
      m.color = theme_band(band);
    }
    snprintf(m.glyph, sizeof(m.glyph), "%u", shown);
    m.unit = prv_unit();
    switch (band) {
      case BAND_EXCELLENT:
        m.label = l10n_get(STR_EXCELLENT);
        m.label_short = l10n_get(STR_EXCELLENT_SHORT);
        break;
      case BAND_AVERAGE:
        m.label = l10n_get(STR_AVERAGE);
        m.label_short = l10n_get(STR_AVERAGE_SHORT);
        break;
      case BAND_FAIR:
        m.label = l10n_get(STR_FAIR);
        break;
      case BAND_POOR:
        m.label = l10n_get(STR_POOR);
        break;
      default:
        break;
    }
    m.select_hint = l10n_get(STR_KEEP);
  } else {
    m.color = THEME_INDETERMINATE;
    strcpy(m.glyph, "--");
    m.label = l10n_get(STR_NO_READING);
    m.label_short = l10n_get(STR_NO_READING_SHORT);
    m.select_hint = l10n_get(STR_RETRY);
  }
  m.back_hint = l10n_get(SMALL_SCREEN ? STR_DISCARD_SHORT : STR_DISCARD);
  m.down_hint = l10n_get(STR_MISCUE);
  prv_stats(m.top, sizeof(m.top));
  prv_counts(m.bottom, sizeof(m.bottom));
  ball_window_set_model(s_result, &m);
}

static void prv_finish_review(void) {
  prv_cancel(&s_review_timer);
  prv_cancel(&s_feedback_timer);
  bool rearm = s_review_rearm;
  s_review_rearm = false;
  s_armed = false;
  prv_set_state(ST_STANDBY);
  s_review = REVIEW_OFF;
  window_stack_remove(ball_window_get_window(s_result), true);
  prv_update_gesture();
  if (rearm) {
    prv_start();
  }
  BS_LOG(APP_LOG_LEVEL_INFO, "review closed %s", rearm ? "rearm" : "standby");
}

static void prv_feedback_done(void *context) {
  s_feedback_timer = NULL;
  prv_finish_review();
}

static void prv_show_feedback(bool kept) {
  prv_cancel(&s_review_timer);
  s_review = REVIEW_FEEDBACK;
  prv_update_gesture();
  BallModel m;
  memset(&m, 0, sizeof(m));
  if (kept) {
    m.color = THEME_KEPT;
    m.check = true;
    m.label = l10n_get(STR_KEPT);
  } else {
    m.color = THEME_MISCUE;
    strcpy(m.glyph, "X");
    m.label = l10n_get(STR_MISCUE);
  }
  prv_stats(m.top, sizeof(m.top));
  prv_counts(m.bottom, sizeof(m.bottom));
  ball_window_set_model(s_result, &m);
  s_feedback_timer = app_timer_register(FEEDBACK_MS, prv_feedback_done, NULL);
}

/* Keep a valid break; discard an indeterminate one without feedback (BRK-5). */
static void prv_keep_or_discard(void) {
  if (s_result_valid) {
    session_keep(s_result_mm_s);
    BS_LOG(APP_LOG_LEVEL_INFO, "kept %lu mm/s", (unsigned long)s_result_mm_s);
    prv_show_feedback(true);
  } else {
    BS_LOG(APP_LOG_LEVEL_INFO, "discarded");
    prv_finish_review();
  }
}

static void prv_review_timeout(void *context) {
  s_review_timer = NULL;
  BS_LOG(APP_LOG_LEVEL_INFO, "auto keep");
  prv_keep_or_discard();
}

static void prv_restart_review_timer(void) {
  prv_cancel(&s_review_timer);
  uint8_t seconds = settings_get()->review_s;
  if (seconds) {
    s_review_timer = app_timer_register(seconds * 1000, prv_review_timeout, NULL);
  }
}

static void prv_result_select(ClickRecognizerRef r, void *c) {
  if (s_review == REVIEW_RESULT) {
    /* With "--", Back discards; Select retries: discard and re-arm, as a flick does. */
    s_review_rearm = !s_result_valid;
    prv_keep_or_discard();
  }
}

static void prv_result_down(ClickRecognizerRef r, void *c) {
  if (s_review == REVIEW_RESULT) {
    session_miscue();
    BS_LOG(APP_LOG_LEVEL_INFO, "miscue");
    prv_show_feedback(false);
  }
}

static void prv_result_back(ClickRecognizerRef r, void *c) {
  if (s_review == REVIEW_RESULT) {
    BS_LOG(APP_LOG_LEVEL_INFO, "discarded");
    prv_finish_review();
  }
}

static void prv_result_up(ClickRecognizerRef r, void *c) {
  if (s_review == REVIEW_RESULT) {
    prv_restart_review_timer();
  }
}

static void prv_result_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_UP, prv_result_up);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_result_select);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_result_down);
  window_single_click_subscribe(BUTTON_ID_BACK, prv_result_back);
  window_long_click_subscribe(BUTTON_ID_UP, 0, prv_result_up, NULL);
}

static void prv_open_review(bool valid, uint32_t mm_s) {
  s_review = REVIEW_RESULT;
  s_review_rearm = false;
  s_armed = false;
  s_result_valid = valid;
  s_result_mm_s = mm_s;
  prv_update_gesture();
  prv_set_state(ST_STANDBY);
  prv_refresh_result();
  window_stack_push(ball_window_get_window(s_result), true);
  prv_restart_review_timer();
  BS_LOG(APP_LOG_LEVEL_INFO, "result %s %u", valid ? "speed" : "--",
         valid ? prv_display(mm_s) : 0);
}

/* ------------------------------------------------------------------ system events */

static void prv_redraw(void) {
  ball_window_redraw(s_status);
  ball_window_redraw(s_result);
}

static void prv_tick(struct tm *t, TimeUnits changed) {
  ball_window_update_clock();
  /* No drawing while a break is being timed (§3.2); catch up after the next frame event. */
  if (audio_input_timing()) {
    s_redraw_pending = true;
    return;
  }
  s_redraw_pending = false;
  prv_redraw();
}

static void prv_focus(bool in_focus) {
  BS_LOG(APP_LOG_LEVEL_DEBUG, "focus %d", in_focus);
  if (!in_focus) {
    if (prv_listening()) {
      prv_stop_listening();
      prv_set_state(ST_STANDBY);
    }
  } else if (s_armed && s_state == ST_STANDBY && !s_overlay_open && s_review == REVIEW_OFF) {
    prv_start();
  }
  if (s_redraw_pending && !audio_input_timing()) {
    s_redraw_pending = false;
    prv_redraw();
  }
}

void controller_settings_changed(void) {
  prv_update_gesture();
  prv_refresh_status();
  prv_refresh_result();
}

void controller_init(void) {
  ball_window_update_clock();
  s_status = ball_window_create(prv_status_clicks, NULL);
  s_result = ball_window_create(prv_result_clicks, NULL);
  s_state = ST_STANDBY;
  prv_refresh_status();
  window_stack_push(ball_window_get_window(s_status), true);
  prv_update_gesture();
  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick);
  app_focus_service_subscribe_handlers((AppFocusHandlers){.did_focus = prv_focus});
  const TableSetup *t = settings_table();
  BS_LOG(APP_LOG_LEVEL_INFO, "table size=%d h=%d v=%d", t->size, t->hpos, t->vpos);
  BS_LOG(APP_LOG_LEVEL_INFO, "state %s", STATE_NAMES[s_state]);
}

void controller_deinit(void) {
  prv_stop_listening();
  gesture_set_enabled(false, NULL);
  tick_timer_service_unsubscribe();
  app_focus_service_unsubscribe();
  ball_window_destroy(s_result);
  ball_window_destroy(s_status);
}
