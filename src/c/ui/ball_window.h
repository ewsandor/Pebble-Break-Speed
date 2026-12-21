/* Billiard-ball windows: Standby/Ready/Error status, break result and feedback (DESIGN.md §7). */
#pragma once

#include <pebble.h>

typedef struct {
  GColor color;              /* stripe, or the whole screen for a solid ball */
  bool solid;
  bool check;                /* check mark instead of a glyph */
  char glyph[4];             /* "R", "27", "--", "X" */
  const char *label;         /* left of the circle */
  const char *label_short;   /* used when the label does not fit */
  const char *back_hint;
  const char *select_hint;
  const char *unit;          /* bottom-right of the glyph */
  const char *up_hint;       /* Standby, Ready and Error: opens Stats */
  const char *down_hint;
  char top[40];              /* statistics: info line on rect, under the clock on round */
  char info[40];             /* last speed or error: info line on rect, below the stripe on round */
  char bottom[40];           /* microphone off only: instruction, guidance or session count */
} BallModel;

typedef struct BallWindow BallWindow;

BallWindow *ball_window_create(ClickConfigProvider clicks, void *context);
void ball_window_destroy(BallWindow *bw);
Window *ball_window_get_window(BallWindow *bw);
void ball_window_set_model(BallWindow *bw, const BallModel *model);
BallModel *ball_window_model(BallWindow *bw);
void ball_window_redraw(BallWindow *bw);
/* Updates the shared clock text from the current time. */
void ball_window_update_clock(void);
