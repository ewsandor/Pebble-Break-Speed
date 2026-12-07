/* App state machine (DESIGN.md §5.7): Standby, Calibrating, Ready and Error on the status
 * window; break review and feedback on the result window; table setup. */
#pragma once

void controller_init(void);
void controller_deinit(void);
/* Called when the SETTINGS message changed the settings. */
void controller_settings_changed(void);
