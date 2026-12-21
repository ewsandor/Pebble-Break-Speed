/* Host unit tests for src/c/core (DESIGN.md §14.1). Deterministic; gcc only, no Pebble SDK. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "break_detect.h"
#include "speed.h"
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

int main(void) {
  test_geometry();
  test_speed();
  test_goals_and_balls();
  test_detector();
  printf("%d checks, %d failures\n", s_checks, s_failures);
  return s_failures ? 1 : 0;
}
