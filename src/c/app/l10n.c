#include "l10n.h"

#include <pebble.h>

#include "log.h"

static const char *const EN_US[STR_ID_COUNT] = {
    [STR_STANDBY] = "Standby",
    [STR_STANDBY_SHORT] = "Stby",
    [STR_CALIBRATING] = "Calibrating",
    [STR_CALIBRATING_SHORT] = "Calib.",
    [STR_READY] = "Ready",
    [STR_ERROR] = "Error",
    [STR_EXCELLENT] = "Excellent",
    [STR_EXCELLENT_SHORT] = "Exc.",
    [STR_AVERAGE] = "Average",
    [STR_AVERAGE_SHORT] = "Avg",
    [STR_FAIR] = "Fair",
    [STR_POOR] = "Poor",
    [STR_NO_READING] = "No reading",
    [STR_NO_READING_SHORT] = "None",
    [STR_KEEP] = "Keep",
    [STR_BEGIN] = "Begin",
    [STR_CANCEL] = "Cancel",
    [STR_RETRY] = "Retry",
    [STR_TABLE] = "Table",
    [STR_STATS] = "Stats",
    [STR_STATS_AVG] = "AVG",
    [STR_STATS_AVG_LINE] = "avg",
    [STR_STATS_HIGH] = "High",
    [STR_STATS_LOW] = "Low",
    [STR_STATS_LAST] = "Last",
    [STR_STATS_HILO_FMT] = "High %d · Low %d",
    [STR_NO_BREAKS] = "No breaks yet",
    [STR_DISCARD] = "Discard",
    [STR_DISCARD_SHORT] = "Skip",
    [STR_MISCUE] = "Miscue",
    [STR_KEPT] = "Kept",
    [STR_FLICK_TO_BEGIN] = "Flick wrist to begin",
    [STR_FLICK_TO_RETRY] = "Flick wrist to retry",
    [STR_SELECT_TO_RETRY] = "Press Select to retry",
    [STR_ERR_PERMISSION] = "Microphone not allowed",
    [STR_ERR_PERMISSION_HELP] = "Allow it in the Pebble app",
    [STR_ERR_BUSY] = "Microphone busy",
    [STR_ERR_UNSUPPORTED] = "Not supported",
    [STR_ERR_UNSUPPORTED_HELP] = "Update the watch firmware",
    [STR_UNIT_MPH] = "MPH",
    [STR_UNIT_KMH] = "km/h",
    [STR_LAST_FMT] = "Last %d %s",
    [STR_STATS_FMT] = "Avg %d · High %d · Low %d",
    [STR_STATS_SHORT_FMT] = "Avg %d  Hi %d  Lo %d",
    [STR_BREAK_ONE] = "%d break",
    [STR_BREAK_MANY] = "%d breaks",
    [STR_MISCUE_ONE] = "%d miscue",
    [STR_MISCUE_MANY] = "%d miscues",
    [STR_COUNT_JOIN] = " · ",
    [STR_SIZE_7] = "7-Foot",
    [STR_SIZE_8] = "8-Foot",
    [STR_SIZE_8_5] = "8½-Foot",
    [STR_SIZE_9] = "9-Foot",
    [STR_LENGTH] = "Length",
    [STR_LENGTH_SHORT] = "Len",
    [STR_LEFT] = "Left",
    [STR_RIGHT] = "Right",
    [STR_FORWARD] = "Forward",
    [STR_FORWARD_SHORT] = "Fwd",
    [STR_BACK_MOVE] = "Back",
};

static const char *const *s_table = EN_US;

void l10n_init(void) {
  /* Only US English ships; other locales fall back to it (L10N-1). */
  const char *locale = i18n_get_system_locale();
  BS_LOG(APP_LOG_LEVEL_DEBUG, "locale %s", locale);
  s_table = EN_US;
}

const char *l10n_get(StringId id) { return id < STR_ID_COUNT ? s_table[id] : ""; }
