#include "settings.h"

#include <pebble.h>

#include "log.h"

#define PERSIST_VERSION 1
#define PERSIST_SETTINGS 2
#define PERSIST_TABLE_LEGACY 3
#define PERSIST_TABLE 4
#define SCHEMA_VERSION 1
#define GOAL_MAX 60

static Settings s_settings;
static TableSetup s_table;
static TableSetup s_saved_table;
static SettingsChangedHandler s_on_change;

static Settings prv_defaults(void) {
  return (Settings){.units = UNIT_MPH, .goals = {0, 0, 0}, .flick = 1, .review_s = 15,
                    .vibrate = 1};
}

static bool prv_valid_review(int32_t s) {
  static const uint8_t ALLOWED[] = {0, 1, 5, 10, 15, 30, 60};
  for (size_t i = 0; i < ARRAY_LENGTH(ALLOWED); i++) {
    if (s == ALLOWED[i]) {
      return true;
    }
  }
  return false;
}

static void prv_sanitize(Settings *s) {
  Settings def = prv_defaults();
  if (s->units > UNIT_KMH) {
    s->units = def.units;
  }
  if (s->goals.excellent > GOAL_MAX) {
    s->goals.excellent = 0;
  }
  if (s->goals.fair > GOAL_MAX) {
    s->goals.fair = 0;
  }
  if (s->goals.poor > GOAL_MAX) {
    s->goals.poor = 0;
  }
  if (s->flick > 1) {
    s->flick = def.flick;
  }
  if (s->vibrate > 1) {
    s->vibrate = def.vibrate;
  }
  if (!prv_valid_review(s->review_s)) {
    s->review_s = def.review_s;
  }
}

static void prv_load(void) {
  s_settings = prv_defaults();
  s_table = geo_default_setup();
  if (persist_exists(PERSIST_VERSION) && persist_read_int(PERSIST_VERSION) == SCHEMA_VERSION) {
    if (persist_exists(PERSIST_SETTINGS)) {
      persist_read_data(PERSIST_SETTINGS, &s_settings, sizeof(s_settings));
      prv_sanitize(&s_settings);
    }
    if (persist_exists(PERSIST_TABLE)) {
      TableSetup loaded;
      int read = persist_read_data(PERSIST_TABLE, &loaded, sizeof(loaded));
      if (read == sizeof(loaded) && geo_validate(&loaded)) {
        s_table = loaded;
      } else {
        BS_LOG(APP_LOG_LEVEL_ERROR, "invalid persisted table: %d", read);
      }
    } else if (persist_exists(PERSIST_TABLE_LEGACY)) {
      TableSetup loaded;
      int read = persist_read_data(PERSIST_TABLE_LEGACY, &loaded, sizeof(loaded));
      if (read == sizeof(loaded) && loaded.hpos < 9) {
        loaded.hpos *= 2;  /* Preserve placement when upgrading the horizontal grid. */
        if (geo_validate(&loaded)) {
          s_table = loaded;
        } else {
          BS_LOG(APP_LOG_LEVEL_ERROR, "invalid legacy table");
        }
      } else {
        BS_LOG(APP_LOG_LEVEL_ERROR, "invalid legacy table: %d", read);
      }
    }
  } else {
    persist_write_int(PERSIST_VERSION, SCHEMA_VERSION);
  }
  s_saved_table = s_table;
}

/* Clay sends numbers as int32, but accept any integer width. */
static bool prv_read_int(DictionaryIterator *iter, uint32_t key, int32_t *out) {
  Tuple *t = dict_find(iter, key);
  if (!t) {
    return false;
  }
  switch (t->type) {
    case TUPLE_INT:
      *out = t->length == 1 ? t->value->int8 : t->length == 2 ? t->value->int16 : t->value->int32;
      return true;
    case TUPLE_UINT:
      *out = t->length == 1   ? t->value->uint8
             : t->length == 2 ? t->value->uint16
                              : (int32_t)t->value->uint32;
      return true;
    case TUPLE_CSTRING:
      *out = atoi(t->value->cstring);
      return true;
    default:
      return false;
  }
}

static void prv_inbox(DictionaryIterator *iter, void *context) {
  Settings next = s_settings;
  int32_t v;
  if (prv_read_int(iter, MESSAGE_KEY_UNITS, &v)) {
    next.units = (uint8_t)v;
  }
  if (prv_read_int(iter, MESSAGE_KEY_GOAL_EXC, &v)) {
    next.goals.excellent = (uint8_t)(v < 0 ? 0 : v);
  }
  if (prv_read_int(iter, MESSAGE_KEY_GOAL_FAIR, &v)) {
    next.goals.fair = (uint8_t)(v < 0 ? 0 : v);
  }
  if (prv_read_int(iter, MESSAGE_KEY_GOAL_POOR, &v)) {
    next.goals.poor = (uint8_t)(v < 0 ? 0 : v);
  }
  if (prv_read_int(iter, MESSAGE_KEY_FLICK, &v)) {
    next.flick = v ? 1 : 0;
  }
  if (prv_read_int(iter, MESSAGE_KEY_REVIEW_S, &v)) {
    next.review_s = (uint8_t)(prv_valid_review(v) ? v : s_settings.review_s);
  }
  if (prv_read_int(iter, MESSAGE_KEY_VIBRATE, &v)) {
    next.vibrate = v ? 1 : 0;
  }
  prv_sanitize(&next);
  BS_LOG(APP_LOG_LEVEL_INFO, "settings units=%d goals=%d/%d/%d flick=%d review=%d vibrate=%d",
         next.units, next.goals.excellent, next.goals.fair, next.goals.poor, next.flick,
         next.review_s, next.vibrate);
  if (memcmp(&next, &s_settings, sizeof(next)) != 0) {
    s_settings = next;
    persist_write_data(PERSIST_SETTINGS, &s_settings, sizeof(s_settings));
    if (s_on_change) {
      s_on_change();
    }
  }
}

static void prv_inbox_dropped(AppMessageResult reason, void *context) {
  BS_LOG(APP_LOG_LEVEL_ERROR, "settings message dropped: %d", (int)reason);
}

void settings_init(SettingsChangedHandler on_change) {
  s_on_change = on_change;
  prv_load();
  app_message_register_inbox_received(prv_inbox);
  app_message_register_inbox_dropped(prv_inbox_dropped);
  app_message_open(128, 0);
}

void settings_deinit(void) { app_message_deregister_callbacks(); }

const Settings *settings_get(void) { return &s_settings; }

const TableSetup *settings_table(void) { return &s_table; }

void settings_set_table(const TableSetup *setup) {
  s_table = *setup;
  geo_validate(&s_table);
}

void settings_save_table(void) {
  if (memcmp(&s_table, &s_saved_table, sizeof(s_table)) != 0) {
    int written = persist_write_data(PERSIST_TABLE, &s_table, sizeof(s_table));
    if (written != sizeof(s_table)) {
      BS_LOG(APP_LOG_LEVEL_ERROR, "table save failed: %d", written);
      return;
    }
    s_saved_table = s_table;
    BS_LOG(APP_LOG_LEVEL_INFO, "table saved size=%d h=%d v=%d", s_table.size, s_table.hpos,
           s_table.vpos);
  }
}
