/* Settings and table setup: persistence and the SETTINGS AppMessage (DESIGN.md §9). */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "../core/speed.h"
#include "../core/table_geometry.h"

typedef struct {
  uint8_t units;     /* SpeedUnit */
  Goals goals;       /* whole units in the selected unit; 0 = not set */
  uint8_t flick;     /* 0 off, 1 on */
  uint8_t review_s;  /* auto-keep seconds; 0 = never */
  uint8_t vibrate;   /* 0 off, 1 on; last, so older persisted blobs stay valid */
} Settings;

typedef void (*SettingsChangedHandler)(void);

/* Loads persisted values and opens AppMessage. */
void settings_init(SettingsChangedHandler on_change);
void settings_deinit(void);
const Settings *settings_get(void);
const TableSetup *settings_table(void);
/* Applies a new table setup in memory; settings_save_table() writes it if it changed. */
void settings_set_table(const TableSetup *setup);
void settings_save_table(void);
