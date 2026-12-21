/* String table (DESIGN.md §12). US English only; other languages add a column. */
#pragma once

typedef enum {
  STR_STANDBY,
  STR_STANDBY_SHORT,
  STR_CALIBRATING,
  STR_CALIBRATING_SHORT,
  STR_READY,
  STR_ERROR,
  STR_EXCELLENT,
  STR_EXCELLENT_SHORT,
  STR_AVERAGE,
  STR_AVERAGE_SHORT,
  STR_FAIR,
  STR_POOR,
  STR_NO_READING,
  STR_NO_READING_SHORT,
  STR_KEEP,
  STR_BEGIN,
  STR_CANCEL,
  STR_RETRY,
  STR_TABLE,
  STR_STATS,            /* Up hint on Standby/Ready */
  STR_STATS_AVG,        /* "AVG": the average on the Stats screen */
  STR_STATS_AVG_LINE,   /* "avg": label of the average line in the plot */
  STR_STATS_HIGH,
  STR_STATS_LOW,
  STR_STATS_LAST,
  STR_STATS_HILO_FMT,   /* "High %d · Low %d" */
  STR_NO_BREAKS,        /* "No breaks yet" */
  STR_DISCARD,
  STR_DISCARD_SHORT,
  STR_MISCUE,
  STR_KEPT,
  STR_FLICK_TO_BEGIN,
  STR_FLICK_TO_RETRY,
  STR_SELECT_TO_RETRY,
  STR_ERR_PERMISSION,
  STR_ERR_PERMISSION_HELP,
  STR_ERR_BUSY,
  STR_ERR_UNSUPPORTED,
  STR_ERR_UNSUPPORTED_HELP,
  STR_UNIT_MPH,
  STR_UNIT_KMH,
  STR_LAST_FMT,         /* "Last %d %s" */
  STR_STATS_FMT,        /* "Avg %d · High %d · Low %d" */
  STR_STATS_SHORT_FMT,  /* "Avg %d  Hi %d  Lo %d" */
  STR_BREAK_ONE,        /* "%d break" */
  STR_BREAK_MANY,       /* "%d breaks" */
  STR_MISCUE_ONE,       /* "%d miscue" */
  STR_MISCUE_MANY,      /* "%d miscues" */
  STR_COUNT_JOIN,       /* " · " */
  STR_SIZE_7,
  STR_SIZE_8,
  STR_SIZE_8_5,
  STR_SIZE_9,
  STR_LENGTH,           /* Up label on table setup */
  STR_LENGTH_SHORT,     /* "Len" */
  STR_LEFT,             /* Select label on table setup, while the cue moves left */
  STR_RIGHT,            /* Select label on table setup, while the cue moves right */
  STR_FORWARD,          /* Down label on table setup, while the cue moves toward the head string */
  STR_FORWARD_SHORT,    /* "Fwd" */
  STR_BACK_MOVE,        /* Down label on table setup, while the cue moves toward the head rail */
  STR_ID_COUNT
} StringId;

void l10n_init(void);
const char *l10n_get(StringId id);
