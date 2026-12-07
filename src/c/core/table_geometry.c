#include "table_geometry.h"

/* BCA playing surfaces, verified before release (E-7). */
static const TableDimensions DIMENSIONS[TABLE_SIZE_COUNT] = {
    {7800, 3900}, {8800, 4400}, {9200, 4600}, {10000, 5000}};

TableSetup geo_default_setup(void) {
  return (TableSetup){TABLE_8FT, TABLE_POS_CENTER, TABLE_POS_STRING};
}

int geo_validate(TableSetup *setup) {
  TableSetup def = geo_default_setup();
  int valid = 1;
  if (setup->size >= TABLE_SIZE_COUNT) {
    setup->size = def.size;
    valid = 0;
  }
  if (setup->hpos >= TABLE_POS_COUNT) {
    setup->hpos = def.hpos;
    valid = 0;
  }
  if (setup->vpos >= TABLE_POS_COUNT) {
    setup->vpos = def.vpos;
    valid = 0;
  }
  return valid;
}

TableDimensions geo_dimensions(uint8_t size) {
  return DIMENSIONS[size < TABLE_SIZE_COUNT ? size : TABLE_8FT];
}

static uint64_t prv_isqrt(uint64_t v) {
  uint64_t r = 0;
  uint64_t bit = (uint64_t)1 << 62;
  while (bit > v) {
    bit >>= 2;
  }
  while (bit) {
    if (v >= r + bit) {
      v -= r + bit;
      r = (r >> 1) + bit;
    } else {
      r >>= 1;
    }
    bit >>= 2;
  }
  return r;
}

BreakGeometry geo_compute(const TableSetup *in) {
  TableSetup s = *in;
  geo_validate(&s);
  TableDimensions dim = DIMENSIONS[s.size];
  /* Work in 1/3200 inch so the eighths of the width and 32nds of the length are exact. */
  const int64_t scale = 32;
  int64_t length = (int64_t)dim.length_cin * scale;
  int64_t width = (int64_t)dim.width_cin * scale;
  int64_t radius = (int64_t)TABLE_BALL_DIAMETER_CIN * scale / 2;

  /* Origin at the foot spot; the head string is half the length away. */
  int64_t x = -width / 2 + (int64_t)s.hpos * width / 8;
  int64_t y = length / 2 + (int64_t)s.vpos * length / 32;
  if (s.hpos == 0) {
    x += radius;  /* frozen to the cushion */
  } else if (s.hpos == TABLE_POS_COUNT - 1) {
    x -= radius;
  }
  if (s.vpos == TABLE_POS_COUNT - 1) {
    y -= radius;
  }
  int64_t centers = (int64_t)prv_isqrt((uint64_t)(x * x + y * y));
  int64_t travel = centers - 2 * radius;
  /* 1/3200 in to mm: 25.4 / 3200 = 254 / 32000. */
  uint32_t travel_mm = (uint32_t)((travel * 254 + 16000) / 32000);
  uint32_t propagation_us =
      (uint32_t)(((uint64_t)travel_mm * 1000000u + SPEED_OF_SOUND_MM_S / 2) / SPEED_OF_SOUND_MM_S);
  return (BreakGeometry){travel_mm, propagation_us};
}

/* Nearest landmark; exact halves go to the head string or rail (RDY-5). */
char geo_hint_horizontal(uint8_t hpos) {
  if (hpos <= 2) {
    return 'L';
  }
  return hpos >= 6 ? 'R' : 'C';
}

char geo_hint_vertical(uint8_t vpos) {
  if (vpos <= 2) {
    return 'H';
  }
  return vpos >= 6 ? 'R' : 'D';
}
