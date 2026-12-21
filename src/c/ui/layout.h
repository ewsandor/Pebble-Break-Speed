/* Screen geometry for the ball screens (DESIGN.md §7.2). All platform layout numbers live here. */
#pragma once

#include <pebble.h>

typedef struct {
  bool round;
  bool small;           /* flint */
  bool big_glyph;       /* Bitham 42 Bold in the circle; otherwise Bitham 30 Black */
  GRect stripe;
  GPoint center;
  int16_t radius;
  int16_t margin;       /* text inset from the display edge */
  int16_t gap;          /* space between the circle and side labels */
  int16_t clock_cy;
  int16_t up_cy;        /* rect: Up/Back row, also the info line */
  int16_t title_cy;     /* round: result quality label, when Back takes the left of the circle */
  int16_t top_cy;       /* round: statistics line under the clock */
  int16_t info_cy;      /* rect: the Up/Back row; round: first line below the stripe */
  int16_t info_w;
  int16_t up_hint_cy;   /* the Up hint; rect: the Up/Back row, round: level with the Down hint */
  int16_t up_right;
  int16_t down_cy;
  int16_t down_right;
  int16_t bottom_cy;    /* microphone off only: instruction, guidance or session count */
  int16_t bottom_w;
} BallLayout;

/* Rect: the Listening-indicator height. While the microphone is on, only the Down hint may sit
 * there, right-aligned, clear of the corner icon at the bottom left (emulator values, E-11). */
#define LAYOUT_INDICATOR_EMERY 38
#define LAYOUT_INDICATOR_FLINT 30

/* The reserved height is the larger of the measured obstruction and the constant above. */
BallLayout layout_ball(GRect full, GRect unobstructed);
