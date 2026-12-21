/* Host unit tests for src/c/core (DESIGN.md §14.1). Deterministic; gcc only, no Pebble SDK. */
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "break_detect.h"
#include "session_stats.h"
#include "speed.h"
#include "stats_layout.h"
#include "stats_plot.h"
#include "table_geometry.h"

static int s_failures;
static int s_checks;

#define CHECK(cond, ...)                                                   \
  do {                                                                     \
    s_checks++;                                                            \
    if (!(cond)) {                                                         \
      s_failures++;                                                        \
      printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #cond);               \
      printf(__VA_ARGS__);                                                 \
      printf("\n");                                                        \
    }                                                                      \
  } while (0)

#define RATE 16000u
#define FRAME 320u

/* ------------------------------------------------------------------ geometry */

static double prv_travel_in(uint8_t size, uint8_t h, uint8_t v) {
  TableSetup s = {size, h, v};
  return geo_compute(&s).travel_mm / 25.4;
}

static void test_geometry(void) {
  /* DESIGN.md §6.4 table: default and longest travel, inches. */
  static const double DEFAULT_IN[] = {36.8, 41.8, 43.8, 47.8};
  static const double LONGEST_IN[] = {58.0, 65.9, 69.1, 75.4};
  for (uint8_t size = 0; size < TABLE_SIZE_COUNT; size++) {
    double d = prv_travel_in(size, TABLE_POS_CENTER, TABLE_POS_STRING);
    CHECK(fabs(d - DEFAULT_IN[size]) <= 0.08, "size %d default %.2f in", size, d);
    double l = prv_travel_in(size, 0, 8);
    CHECK(fabs(l - LONGEST_IN[size]) <= 0.08, "size %d longest %.2f in", size, l);
    CHECK(fabs(prv_travel_in(size, 16, 8) - l) < 0.05, "size %d mirror", size);
    /* Travel grows monotonically toward the head rail and toward either side rail. */
    for (uint8_t v = 1; v < TABLE_VPOS_COUNT; v++) {
      CHECK(prv_travel_in(size, 8, v) > prv_travel_in(size, 8, v - 1), "size %d v %d", size, v);
    }
    for (uint8_t h = 1; h <= 8; h++) {
      CHECK(prv_travel_in(size, h, 0) < prv_travel_in(size, h - 1, 0), "size %d h %d", size, h);
    }
    TableDimensions dim = geo_dimensions(size);
    for (uint8_t h = 1; h < 16; h++) {
      double x = -dim.width_cin / 200.0 + h * dim.width_cin / 1600.0;
      double y = dim.length_cin / 200.0;
      double expected = hypot(x, y) - 2.25;
      CHECK(fabs(prv_travel_in(size, h, 0) - expected) < 0.03,
            "size %d quarter-diamond h %d", size, h);
    }
  }
  /* Propagation on the default 8-ft table: about 3.1 ms. */
  TableSetup s = geo_default_setup();
  BreakGeometry g = geo_compute(&s);
  CHECK(g.propagation_us >= 3050 && g.propagation_us <= 3150, "propagation %u us",
        (unsigned)g.propagation_us);
  CHECK(s.size == TABLE_8FT && s.hpos == 8 && s.vpos == 0, "default setup");

  TableSetup bad = {9, 17, 200};
  CHECK(!geo_validate(&bad), "invalid setup reported");
  CHECK(bad.size == TABLE_8FT && bad.hpos == 8 && bad.vpos == 0, "invalid setup clamped");
  TableSetup good = {TABLE_9FT, 16, 8};
  CHECK(geo_validate(&good) && good.size == TABLE_9FT, "valid setup kept");
}

/* ------------------------------------------------------------------ speed */

static uint32_t prv_interval_for(const BreakGeometry *g, double mph) {
  double seconds = g->travel_mm / 1000.0 / (mph * 0.44704) + g->propagation_us / 1e6;
  return (uint32_t)lround(seconds * RATE);
}

static void test_speed(void) {
  TableSetup s = geo_default_setup();
  BreakGeometry g = geo_compute(&s);
  /* DESIGN.md §6.4: 25 mph on the default 8-ft position travels for 95 ms, heard as 98 ms. */
  uint32_t i25 = prv_interval_for(&g, 25);
  CHECK(abs((int)i25 - 98 * 16) <= 16, "25 mph interval %u samples", (unsigned)i25);
  for (int mph = 5; mph <= 40; mph++) {
    uint32_t v = speed_mm_per_s(&g, prv_interval_for(&g, mph), RATE);
    CHECK(speed_display(v, UNIT_MPH) == mph, "%d mph reads %d", mph, speed_display(v, UNIT_MPH));
  }
  /* Without the correction the reading would be low (DESIGN.md §6.4 table). */
  BreakGeometry raw = g;
  raw.propagation_us = 0;
  uint32_t uncorrected = speed_mm_per_s(&raw, prv_interval_for(&g, 25), RATE);
  CHECK(speed_display(uncorrected, UNIT_MPH) == 24, "uncorrected 25 mph reads %d",
        speed_display(uncorrected, UNIT_MPH));
  CHECK(speed_mm_per_s(&g, 10, RATE) == 0, "interval shorter than propagation");
  CHECK(speed_mm_per_s(&g, 1000, 0) == 0, "zero rate");

  CHECK(speed_display(speed_mph_to_mm_per_s(25), UNIT_KMH) == 40, "25 mph = 40 km/h");
  CHECK(speed_display(2778, UNIT_KMH) == 10, "10 km/h");
  CHECK(speed_display(447, UNIT_MPH) == 1, "1 mph rounding");
  CHECK(speed_display(223, UNIT_MPH) == 0, "0.5 mph rounds down below half");
  CHECK(speed_display(4000000000u, UNIT_MPH) == SPEED_DISPLAY_CAP, "cap at 99");
  CHECK(speed_display(speed_mph_to_mm_per_s(99), UNIT_MPH) == 99, "99 shown");

  /* Window: 5 mph on the longest 9-ft travel is under 0.9 s (DESIGN.md §6.3). */
  TableSetup far = {TABLE_9FT, 0, 8};
  BreakGeometry gf = geo_compute(&far);
  uint32_t lo, hi;
  speed_window(&gf, RATE, &lo, &hi);
  CHECK(hi < 9 * RATE / 10, "max window %u samples", (unsigned)hi);
  speed_window(&g, RATE, &lo, &hi);
  CHECK(lo <= prv_interval_for(&g, 40) && lo + 2 >= prv_interval_for(&g, 40), "min window %u",
        (unsigned)lo);
  CHECK(hi >= prv_interval_for(&g, 5) && hi <= prv_interval_for(&g, 5) + 2, "max window %u",
        (unsigned)hi);
}

static void test_goals_and_balls(void) {
  Goals none = {0, 0, 0};
  CHECK(speed_band(25, &none) == BAND_NONE, "no goals");
  Goals all = {25, 18, 12};
  CHECK(speed_band(25, &all) == BAND_EXCELLENT, "excellent at goal");
  CHECK(speed_band(24, &all) == BAND_AVERAGE, "average below excellent");
  CHECK(speed_band(18, &all) == BAND_AVERAGE, "fair goal is 'below'");
  CHECK(speed_band(17, &all) == BAND_FAIR, "fair");
  CHECK(speed_band(12, &all) == BAND_FAIR, "poor goal is 'below'");
  CHECK(speed_band(11, &all) == BAND_POOR, "poor");
  Goals exc_only = {25, 0, 0};
  CHECK(speed_band(10, &exc_only) == BAND_AVERAGE, "excellent only");
  Goals poor_only = {0, 0, 12};
  CHECK(speed_band(11, &poor_only) == BAND_POOR && speed_band(30, &poor_only) == BAND_AVERAGE,
        "poor only");

  static const uint8_t IN[] = {0, 1, 8, 9, 15, 16, 23, 30, 31, 99};
  static const uint8_t OUT[] = {0, 1, 8, 9, 15, 1, 8, 15, 1, 9};
  for (size_t i = 0; i < sizeof(IN); i++) {
    CHECK(speed_ball(IN[i]) == OUT[i], "ball for %d is %d", IN[i], speed_ball(IN[i]));
  }
}

/* ------------------------------------------------------------------ detector */

typedef struct {
  int16_t *pcm;
  size_t len;
  uint32_t seed;
} Signal;

static double prv_rand(Signal *s) {
  s->seed = s->seed * 1664525u + 1013904223u;
  return (double)(s->seed >> 8) / 16777216.0 * 2.0 - 1.0;
}

static void prv_signal_init(Signal *s, double seconds, uint32_t seed, double noise) {
  s->len = (size_t)(seconds * RATE);
  s->pcm = calloc(s->len, sizeof(int16_t));
  s->seed = seed;
  for (size_t n = 0; n < s->len; n++) {
    s->pcm[n] = (int16_t)(noise * prv_rand(s));
  }
}

static void prv_click(Signal *s, size_t start, double peak, double freq, double tau) {
  for (size_t k = 0; k < (size_t)(tau * 8 * RATE) && start + k < s->len; k++) {
    double t = (double)k / RATE;
    double env = (1 - exp(-t / 0.00008)) * exp(-t / tau);
    double v = s->pcm[start + k] + peak * env * (0.6 * sin(2 * M_PI * freq * t) +
                                                 0.4 * prv_rand(s));
    s->pcm[start + k] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
  }
}

typedef struct {
  int ready;
  BdEvent event;
} RunResult;

/* Feeds the signal in 20 ms frames, optionally dropping one frame. */
static RunResult prv_run(BdDetector *d, const Signal *s, long drop_frame) {
  RunResult r = {0, {BD_NONE, 0, 0}};
  bd_reset(d);
  for (size_t f = 0; f * FRAME < s->len; f++) {
    size_t n = s->len - f * FRAME < FRAME ? s->len - f * FRAME : FRAME;
    if ((long)f == drop_frame) {
      bd_mark_discontinuity(d);
      continue;
    }
    BdEvent e = bd_process(d, s->pcm + f * FRAME, n);
    if (e.type == BD_READY) {
      r.ready = 1;
    } else if (e.type != BD_NONE && r.event.type == BD_NONE) {
      r.event = e;
    }
  }
  return r;
}

static BdDetector prv_detector(const BreakGeometry *g) {
  BdDetector d;
  BdConfig cfg = {RATE, bd_default_tuning()};
  bd_init(&d, &cfg);
  uint32_t lo, hi;
  speed_window(g, RATE, &lo, &hi);
  bd_set_window(&d, lo, hi);
  return d;
}

static void test_detector(void) {
  TableSetup setup = geo_default_setup();
  BreakGeometry g = geo_compute(&setup);
  BdDetector d = prv_detector(&g);
  const size_t first = RATE;  /* after calibration */
  const uint32_t interval = prv_interval_for(&g, 25);

  /* Clean pair. */
  Signal s;
  prv_signal_init(&s, 2.0, 1, 80);
  prv_click(&s, first, 9000, 3000, 0.0025);
  prv_click(&s, first + interval, 7000, 5000, 0.004);
  RunResult r = prv_run(&d, &s, -1);
  CHECK(r.ready, "calibrated");
  CHECK(r.event.type == BD_BREAK, "clean pair type %d", r.event.type);
  long e1 = (long)r.event.first_onset - (long)first;
  long e2 = (long)r.event.second_onset - (long)(first + interval);
  CHECK(labs(e1) <= 8 && labs(e2) <= 8, "onset errors %ld %ld samples", e1, e2);
  CHECK(bd_phase(&d) == BD_PHASE_DONE && !bd_is_timing(&d), "idle after a break");
  uint8_t mph = speed_display(
      speed_mm_per_s(&g, (uint32_t)(r.event.second_onset - r.event.first_onset), RATE), UNIT_MPH);
  CHECK(mph == 25, "clean pair reads %d mph", mph);

  /* The same pair with a dropped frame inside it is indeterminate. */
  r = prv_run(&d, &s, (long)(first / FRAME) + 2);
  CHECK(r.event.type == BD_INDETERMINATE, "drop inside pair type %d", r.event.type);
  /* A drop before the cue strike does not spoil the pair. */
  r = prv_run(&d, &s, (long)(first / FRAME) - 5);
  CHECK(r.event.type == BD_BREAK, "drop before pair type %d", r.event.type);
  free(s.pcm);

  /* Clipped impulses still give the onsets. */
  prv_signal_init(&s, 2.0, 2, 80);
  prv_click(&s, first, 200000, 3000, 0.0025);
  prv_click(&s, first + interval, 150000, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  e1 = (long)r.event.first_onset - (long)first;
  e2 = (long)r.event.second_onset - (long)(first + interval);
  CHECK(r.event.type == BD_BREAK && labs(e1) <= 8 && labs(e2) <= 8, "clipped %d %ld %ld",
        r.event.type, e1, e2);
  free(s.pcm);

  /* Re-triggers: ring-down inside the hold-off and a second click before the window opens. */
  prv_signal_init(&s, 2.0, 3, 80);
  prv_click(&s, first, 9000, 3000, 0.0025);
  prv_click(&s, first + 160, 5000, 3000, 0.0025);
  prv_click(&s, first + 500, 5000, 3000, 0.0025);
  prv_click(&s, first + interval, 7000, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  CHECK(r.event.type == BD_BREAK &&
            labs((long)r.event.first_onset - (long)first) <= 8 &&
            labs((long)r.event.second_onset - (long)(first + interval)) <= 8,
        "re-trigger %d", r.event.type);
  free(s.pcm);

  /* A loud cue strike rings for about 200 ms (phone recordings, E-1); bumps in the ring-down
   * must not pass for the rack impact. */
  prv_signal_init(&s, 2.0, 10, 40);
  prv_click(&s, first, 30000, 3000, 0.05);
  prv_click(&s, first + 1100, 2500, 2500, 0.004);
  prv_click(&s, first + 1700, 3500, 4000, 0.004);
  prv_click(&s, first + 2300, 3000, 3500, 0.004);
  prv_click(&s, first + interval, 25000, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  CHECK(r.event.type == BD_BREAK &&
            labs((long)r.event.first_onset - (long)first) <= 8 &&
            labs((long)r.event.second_onset - (long)(first + interval)) <= 16,
        "ring-down bumps %d, onsets %llu %llu", r.event.type,
        (unsigned long long)r.event.first_onset, (unsigned long long)r.event.second_onset);
  free(s.pcm);

  /* Pairs outside the 5-40 mph window give no result. */
  prv_signal_init(&s, 3.0, 4, 80);
  prv_click(&s, first, 9000, 3000, 0.0025);
  prv_click(&s, first + prv_interval_for(&g, 3), 7000, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  CHECK(r.event.type == BD_NONE, "3 mph ignored, type %d", r.event.type);
  free(s.pcm);
  prv_signal_init(&s, 2.0, 5, 80);
  prv_click(&s, first, 9000, 3000, 0.0025);
  prv_click(&s, first + prv_interval_for(&g, 50), 7000, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  CHECK(r.event.type == BD_NONE, "50 mph ignored, type %d", r.event.type);
  free(s.pcm);

  /* A lone click well before the break expires and the break is still found. */
  prv_signal_init(&s, 3.5, 6, 80);
  prv_click(&s, first, 6000, 5000, 0.004);
  prv_click(&s, first + RATE + RATE / 2, 9000, 3000, 0.0025);
  prv_click(&s, first + RATE + RATE / 2 + interval, 7000, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  CHECK(r.event.type == BD_BREAK &&
            labs((long)r.event.first_onset - (long)(first + RATE + RATE / 2)) <= 8,
        "distractor %d at %llu", r.event.type, (unsigned long long)r.event.first_onset);
  free(s.pcm);

  /* Impulses during calibration are not reported. */
  prv_signal_init(&s, 1.0, 7, 80);
  prv_click(&s, RATE / 10, 9000, 3000, 0.0025);
  prv_click(&s, RATE / 10 + interval, 7000, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  CHECK(r.event.type == BD_NONE, "calibration ignores impulses");
  free(s.pcm);

  /* A quiet click under the absolute minimum is ignored even in silence. */
  prv_signal_init(&s, 2.0, 8, 0);
  prv_click(&s, first, 600, 3000, 0.0025);
  prv_click(&s, first + interval, 600, 5000, 0.004);
  r = prv_run(&d, &s, -1);
  CHECK(r.ready && r.event.type == BD_NONE, "below minimum %d", r.event.type);
  free(s.pcm);

  /* Calibration lasts at least the minimum time and ends by the maximum. */
  prv_signal_init(&s, 3.0, 9, 80);
  bd_reset(&d);
  size_t ready_at = 0;
  for (size_t f = 0; f * FRAME < s.len && !ready_at; f++) {
    if (bd_process(&d, s.pcm + f * FRAME, FRAME).type == BD_READY) {
      ready_at = (f + 1) * FRAME;
    }
  }
  BdTuning t = bd_default_tuning();
  CHECK(ready_at >= t.calibration_min_ms * RATE / 1000 &&
            ready_at <= t.calibration_max_ms * RATE / 1000,
        "ready at %zu", ready_at);
  free(s.pcm);
}

/* ------------------------------------------------------------------ session statistics */

static void test_session_stats(void) {
  SessionStats s;
  session_stats_init(&s);
  CHECK(s.kept == 0 && s.miscues == 0 && s.count == 0, "empty session");
  CHECK(session_stats_event(&s, 0) == 0, "no event in an empty session");

  session_stats_keep(&s, 11176);  /* 25 mph */
  session_stats_keep(&s, 8941);   /* 20 mph */
  session_stats_miscue(&s);
  session_stats_keep(&s, 13411);  /* 30 mph */
  CHECK(s.kept == 3 && s.miscues == 1, "counts %u %u", s.kept, s.miscues);
  CHECK(s.high_mm_s == 13411 && s.low_mm_s == 8941 && s.last_mm_s == 13411, "high low last");
  CHECK(s.mean_mm_s == (11176 + 8941 + 13411 + 1) / 3, "mean %u", (unsigned)s.mean_mm_s);
  CHECK(s.count == 4, "a miscue is an event");
  CHECK(session_stats_event(&s, 0) == 11176 && session_stats_event(&s, 1) == 8941 &&
            session_stats_event(&s, 2) == 0 && session_stats_event(&s, 3) == 13411,
        "events in order, 0 for the miscue");
  CHECK(session_stats_event(&s, 4) == 0, "past the newest");

  /* The ring drops the oldest events first and keeps the order. The statistics cover every
   * kept break, not only those still remembered. */
  session_stats_init(&s);
  for (unsigned i = 1; i <= STATS_HISTORY + 10; i++) {
    session_stats_keep(&s, 4000 + i);
  }
  CHECK(s.kept == STATS_HISTORY + 10 && s.count == STATS_HISTORY, "ring size %u", s.count);
  CHECK(session_stats_event(&s, 0) == 4011, "oldest kept after wrap %u",
        session_stats_event(&s, 0));
  CHECK(session_stats_event(&s, STATS_HISTORY - 1) == 4000 + STATS_HISTORY + 10, "newest");
  CHECK(s.low_mm_s == 4001, "low covers dropped events");
  session_stats_miscue(&s);
  CHECK(session_stats_event(&s, STATS_HISTORY - 1) == 0 && session_stats_event(&s, 0) == 4012,
        "a miscue pushes out the oldest");

  /* Values that would collide with the miscue marker or overflow are clamped. */
  session_stats_init(&s);
  session_stats_keep(&s, 0);
  session_stats_keep(&s, 70000);
  CHECK(session_stats_event(&s, 0) == 1 && session_stats_event(&s, 1) == 0xFFFF, "clamped");
}

/* ------------------------------------------------------------------ stats plot */

static void test_stats_plot(void) {
  StatsPlot p;
  uint8_t v[STATS_HISTORY];

  /* A few events: every one shown, the axis is even and brackets the data and the average. */
  uint8_t a[] = {19, 21, 20, 23, 22, 0, 24, 21, 25, 23, 26, 24, 22, 27, 25};
  stats_plot_compute(a, 15, 23, 20, 5, &p);
  CHECK(p.first == 0 && p.shown == 15 && p.units == 16, "shown %u units %u", p.shown, p.units);
  CHECK(p.ax_lo == 18 && p.ax_hi == 28, "axis %d..%d", p.ax_lo, p.ax_hi);
  CHECK(p.pitch == 6, "pitch %u fills the plot (100/16)", p.pitch);
  CHECK(p.x[0] == 0 && p.x[1] == 6 && p.x[5] == 30 && p.x[6] == 42, "offsets %u %u %u %u",
        p.x[0], p.x[1], p.x[5], p.x[6]);

  /* Heights: proportional, at least 1, never above the plot. */
  CHECK(stats_plot_bar_h(&p, 19, 70) == 7 && stats_plot_bar_h(&p, 27, 70) == 63, "heights");
  CHECK(stats_plot_bar_h(&p, 18, 70) == 1, "a bar at the bottom of the axis stays visible");
  CHECK(stats_plot_bar_h(&p, 99, 70) == 70, "clamped to the plot");
  CHECK(stats_plot_level(&p, 5, 70) == 0 && stats_plot_level(&p, 23, 70) == 35, "level");

  /* Too many events: the newest fit; a miscue takes two units. */
  for (int i = 0; i < 40; i++) {
    v[i] = (uint8_t)(i % 10 == 9 ? 0 : 20 + i % 7);
  }
  stats_plot_compute(v, 40, 22, 20, 5, &p);
  unsigned units = 0;
  for (uint8_t i = 0; i < p.shown; i++) {
    units += v[p.first + i] ? 1u : 2u;
  }
  CHECK(units == p.units && p.units <= 20, "units %u", p.units);
  CHECK(p.first + p.shown == 40, "the newest event is shown");
  CHECK(p.pitch >= 5 && p.pitch <= STATS_MAX_PITCH, "pitch %u", p.pitch);
  CHECK(p.first > 0 && (units + (v[p.first - 1] ? 1u : 2u)) > 20, "the next older would not fit");
  int end = p.x[p.shown - 1] + (v[39] ? 1 : 2) * p.pitch;
  CHECK(end <= 20 * 5 + 20 && end >= p.units * p.pitch, "within the plot width: %d", end);
  CHECK(p.x[p.shown - 1] + (v[39] ? p.pitch - 1 : 0) <= 20 * 8, "offsets fit a byte");

  /* Single repeated speed: the axis still spans at least 4 units. */
  uint8_t flat[] = {22, 22, 22, 22, 22, 22};
  stats_plot_compute(flat, 6, 22, 20, 5, &p);
  CHECK(p.ax_hi - p.ax_lo >= STATS_AXIS_MIN_RANGE, "flat range %d..%d", p.ax_lo, p.ax_hi);
  CHECK(p.ax_lo <= 21 && p.ax_hi >= 23 && p.ax_lo % 2 == 0 && p.ax_hi % 2 == 0, "flat axis");
  uint8_t flat_odd[] = {21, 21, 21, 21, 21};
  stats_plot_compute(flat_odd, 5, 21, 20, 5, &p);
  CHECK(p.ax_hi - p.ax_lo >= STATS_AXIS_MIN_RANGE && p.ax_lo < 21 && p.ax_hi > 21,
        "flat odd %d..%d", p.ax_lo, p.ax_hi);
  CHECK(p.pitch == STATS_MAX_PITCH, "few events get the widest bars");

  /* Extremes at 5 and 40 mph; the average is inside the axis even when the shown events
   * are all on one side of it. */
  uint8_t ext[] = {5, 40, 5, 40, 5};
  stats_plot_compute(ext, 5, 22, 20, 5, &p);
  CHECK(p.ax_lo == 4 && p.ax_hi == 42, "extremes %d..%d", p.ax_lo, p.ax_hi);
  CHECK(stats_plot_bar_h(&p, 5, 68) >= 1 && stats_plot_bar_h(&p, 40, 68) < 68, "extreme bars");
  uint8_t high_only[] = {30, 31, 32, 31, 30};
  stats_plot_compute(high_only, 5, 12, 20, 5, &p);
  CHECK(p.ax_lo <= 12 && p.ax_hi >= 32, "average included: %d..%d", p.ax_lo, p.ax_hi);

  /* Only miscues in view, and a plot too narrow for a miscue. */
  uint8_t miss[] = {0, 0, 0};
  stats_plot_compute(miss, 3, 22, 20, 5, &p);
  CHECK(p.shown == 3 && p.ax_hi - p.ax_lo >= STATS_AXIS_MIN_RANGE, "all miscues");
  stats_plot_compute(miss, 3, 22, 1, 5, &p);
  CHECK(p.shown == 0 && p.units == 0 && p.pitch == 5, "nothing fits");
  stats_plot_compute(miss, 0, 22, 20, 5, &p);
  CHECK(p.shown == 0, "no events");

  /* The X is centered on the empty pixels between its neighbors: bars end at the previous
   * slot's last bar pixel and start at the next slot, so the empty run is [x - 1, x + slot - 1]. */
  uint8_t m[] = {20, 0, 20, 20, 20};
  stats_plot_compute(m, 5, 20, 20, 5, &p);
  int center, size;
  stats_plot_miscue_x(&p, 1, &center, &size);
  int slot = STATS_MISCUE_UNITS * p.pitch;
  int left_bar_end = p.x[0] + p.pitch - 2;   /* last pixel of the bar before it */
  int right_bar_start = p.x[1] + slot;       /* first pixel of the bar after it */
  CHECK(2 * center == left_bar_end + right_bar_start, "X center %d between %d and %d", center,
        left_bar_end, right_bar_start);
  CHECK(size % 2 == 0 && size >= 4 && size <= 8, "X size %d", size);
  CHECK(center - size / 2 > left_bar_end && center + size / 2 < right_bar_start,
        "X clear of its neighbors: %d..%d", center - size / 2, center + size / 2);
  for (int base = 4; base <= 6; base++) {  /* the base pitches of the three displays */
    stats_plot_compute(m, 5, 20, 20, (uint8_t)base, &p);
    stats_plot_miscue_x(&p, 1, &center, &size);
    int s2 = STATS_MISCUE_UNITS * p.pitch;
    CHECK(center - size / 2 - 1 > p.x[0] + p.pitch - 2 && center + size / 2 + 1 < p.x[1] + s2,
          "X plus a 1 px halo clear of the bars at base pitch %d", base);
  }
}

/* ------------------------------------------------------------------ stats layout */

static bool prv_hit(const StatsRect *a, const StatsRect *b) {
  return a->x < b->x + b->w && b->x < a->x + a->w && a->y < b->y + b->h && b->y < a->y + a->h;
}

/* Distance in pixels from a point to a rectangle; 0 inside. */
static double prv_rect_dist(const StatsRect *r, int px, int py) {
  double dx = px < r->x ? r->x - px : (px > r->x + r->w - 1 ? px - (r->x + r->w - 1) : 0);
  double dy = py < r->y ? r->y - py : (py > r->y + r->h - 1 ? py - (r->y + r->h - 1) : 0);
  return sqrt(dx * dx + dy * dy);
}

static void prv_layout_ok(const char *name, int w, int h, bool round) {
  StatsLayout l;
  stats_layout(w, h, round, &l);
  static const StatsRectId PLOT[] = {SR_AVG_NUM, SR_AVG_CAP, SR_UNIT, SR_AXIS_HI, SR_AXIS_LO,
                                     SR_PLOT, SR_AVG_LABEL, SR_LINE1, SR_LINE2};
  static const StatsRectId FEW[] = {SR_AVG_NUM, SR_AVG_CAP, SR_UNIT, SR_COL0, SR_COL1,
                                    SR_COL2, SR_COUNTS};
  static const StatsRectId NONE[] = {SR_AVG_NUM, SR_EMPTY, SR_COUNTS};
  const struct {
    const StatsRectId *ids;
    int n;
    const char *mode;
  } MODES[] = {{PLOT, 9, "plot"}, {FEW, 7, "few"}, {NONE, 3, "none"}};

  CHECK(l.round == round && l.small == (!round && w < 180), "%s flags", name);
  CHECK(l.capacity * l.base_pitch + 2 <= l.avg_x - (l.plot_left - 2), "%s plot before avg label",
        name);
  CHECK(l.plot_base > l.plot_top && l.plot_base - l.plot_top >= 40, "%s plot height", name);
  CHECK(l.capacity * 8 <= 255, "%s offsets fit a byte", name);
  for (int m = 0; m < 3; m++) {
    for (int i = 0; i < MODES[m].n; i++) {
      const StatsRect *a = &l.rect[MODES[m].ids[i]];
      CHECK(a->w > 0 && a->h > 0, "%s %s rect %d size", name, MODES[m].mode, MODES[m].ids[i]);
      for (int j = i + 1; j < MODES[m].n; j++) {
        const StatsRect *b = &l.rect[MODES[m].ids[j]];
        CHECK(!prv_hit(a, b), "%s %s: rect %d overlaps %d", name, MODES[m].mode,
              MODES[m].ids[i], MODES[m].ids[j]);
      }
      int corners[4][2] = {{a->x, a->y}, {a->x + a->w - 1, a->y}, {a->x, a->y + a->h - 1},
                           {a->x + a->w - 1, a->y + a->h - 1}};
      for (int c = 0; c < 4; c++) {
        int x = corners[c][0], y = corners[c][1];
        if (l.round) {
          double d = hypot(x - w / 2.0, y - h / 2.0);
          CHECK(d <= l.circle_r - 4, "%s %s: rect %d corner %.1f px from the center", name,
                MODES[m].mode, MODES[m].ids[i], d);
        } else {
          int edge = l.small ? 2 : l.rail + 4;
          CHECK(x >= edge && x <= w - 1 - edge && y >= edge && y <= h - 1 - edge,
                "%s %s: rect %d outside the screen margin", name, MODES[m].mode, MODES[m].ids[i]);
        }
      }
      for (int p = 0; p < 6 && l.pocket_r; p++) {
        double d = prv_rect_dist(a, l.pocket_x[p], l.pocket_y[p]);
        CHECK(d - l.pocket_r >= 4, "%s %s: rect %d is %.1f px from pocket %d", name,
              MODES[m].mode, MODES[m].ids[i], d - l.pocket_r, p);
      }
    }
  }
}

static void test_stats_layout(void) {
  prv_layout_ok("emery", 200, 228, false);
  prv_layout_ok("gabbro", 260, 260, true);
  prv_layout_ok("flint", 144, 168, false);
  StatsLayout l;
  stats_layout(200, 228, false, &l);
  CHECK(l.pocket_r == 9 && l.pocket_x[0] == 12 && l.pocket_y[0] == 12 && l.pocket_x[1] == 187 &&
            l.pocket_y[4] == 215,
        "emery pockets on the cloth corners");
  stats_layout(260, 260, true, &l);
  CHECK(l.circle_r == 120 && l.pocket_r == 0, "gabbro ring");
  stats_layout(144, 168, false, &l);
  CHECK(l.rail == 0 && l.pocket_r == 0, "flint has no frame");
}

int main(void) {
  test_geometry();
  test_speed();
  test_goals_and_balls();
  test_detector();
  test_session_stats();
  test_stats_plot();
  test_stats_layout();
  printf("%d checks, %d failures\n", s_checks, s_failures);
  return s_failures ? 1 : 0;
}
