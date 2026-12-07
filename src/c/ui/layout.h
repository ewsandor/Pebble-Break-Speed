/* Screen geometry for the ball screens (DESIGN.md §7.2). All platform layout numbers live here. */
#pragma once

#include <pebble.h>

typedef struct {
  bool round;
  bool small;           /* flint: Bitham 30 Black and abbreviations */
  GRect stripe;
  GPoint center;
  int16_t radius;
  int16_t margin;       /* text inset from the display edge */
  int16_t gap;          /* space between the circle and side labels */
  int16_t clock_cy;
  int16_t up_cy;        /* rect: also the info line */
  int16_t up_right;
  int16_t top_cy;       /* round: statistics line under the clock */
  int16_t info_cy;      /* rect: above the stripe; round: first line below it */
  int16_t down_cy;
  int16_t down_right;
  int16_t bottom_cy;    /* microphone off only: instruction, guidance or session count */
  int16_t bottom_w;
} BallLayout;

/* Rect: the Listening-indicator height, reserved below the Down hint (emulator values, E-11). */
#define LAYOUT_INDICATOR_EMERY 38
#define LAYOUT_INDICATOR_FLINT 30

/* The reserved height is the larger of the measured obstruction and the constant above. */
BallLayout layout_ball(GRect full, GRect unobstructed);
