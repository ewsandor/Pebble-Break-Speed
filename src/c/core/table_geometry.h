/* Table geometry (DESIGN.md §6.4). C99, no Pebble SDK. */
#pragma once

#include <stdint.h>

typedef enum {
  TABLE_7FT = 0,
  TABLE_8FT,
  TABLE_8_5FT,
  TABLE_9FT,
  TABLE_SIZE_COUNT
} TableSize;

#define TABLE_POS_COUNT 9
#define TABLE_POS_CENTER 4   /* horizontal default */
#define TABLE_POS_STRING 0   /* vertical default: head string */

typedef struct {
  uint8_t size;  /* TableSize */
  uint8_t hpos;  /* 0 left rail .. 8 right rail, half-diamond steps */
  uint8_t vpos;  /* 0 head string .. 8 head rail, quarter-diamond steps */
} TableSetup;

typedef struct {
  uint32_t travel_mm;       /* cue ball center travel until contact with the apex ball */
  uint32_t propagation_us;  /* extra sound path to the shooter's watch */
} BreakGeometry;

/* Playing surface in hundredths of an inch. */
typedef struct {
  uint16_t length_cin;
  uint16_t width_cin;
} TableDimensions;

#define TABLE_BALL_DIAMETER_CIN 225u
#define SPEED_OF_SOUND_MM_S 343000u

TableSetup geo_default_setup(void);
/* Clamps out-of-range fields to defaults; returns 1 if the setup was valid. */
int geo_validate(TableSetup *setup);
TableDimensions geo_dimensions(uint8_t size);
BreakGeometry geo_compute(const TableSetup *setup);
/* Ready-screen landmark hints (RDY-5): 'L', 'C' or 'R' and 'H', 'D' or 'R'. */
char geo_hint_horizontal(uint8_t hpos);
char geo_hint_vertical(uint8_t vpos);
