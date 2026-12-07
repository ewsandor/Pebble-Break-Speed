/* Table setup window (DESIGN.md §7.6, TBL-1 … TBL-6). */
#pragma once

#include <pebble.h>

typedef void (*TableClosedHandler)(void);

typedef enum { TABLE_CHANGE_SIZE, TABLE_CHANGE_HORIZONTAL, TABLE_CHANGE_VERTICAL } TableChange;

/* Pushes the setup window and applies the first change. The window returns after 5 s
 * without a press, or on Back, saves the setup if it changed and calls on_closed. */
void table_window_open(TableChange first, TableClosedHandler on_closed);
