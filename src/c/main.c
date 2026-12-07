/* Break Speed: times a pool break from two impact sounds (DESIGN.md). */
#include <pebble.h>

#include "app/controller.h"
#include "app/l10n.h"
#include "app/settings.h"

int main(void) {
  l10n_init();
  settings_init(controller_settings_changed);
  controller_init();
  app_event_loop();
  controller_deinit();
  settings_deinit();
}
