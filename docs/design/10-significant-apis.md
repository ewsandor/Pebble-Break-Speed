## 10. Significant APIs

| API | Use |
|---|---|
| `mic_capture_start/stop/is_active` | Audio capture (§3.1) |
| `layer_get_unobstructed_bounds` | Listening-indicator layout (§7.2) |
| `accel_tap_service_subscribe` | Wrist flick (§8.3) |
| `app_focus_service_subscribe_handlers` | Restart after focus loss (§8.2) |
| `vibes_long_pulse`, `vibes_short_pulse`, `vibes_double_pulse`, `vibes_cancel`, `light_enable_interaction` | Vibration and detection feedback (§8.4) |
| `app_timer_register` | Start guard delay (§5.2) and flick debounce (§8.3) |
| `clock_is_24h_style`, `tick_timer_service_subscribe` | Clock |
| `window_long_click_subscribe` | Long Select |
| `PropertyAnimation`, `window_stack_push` | Slides (§7.8) |
| `persist_*` | Settings and table setup (§9.4) |
| `app_message_*` | SETTINGS (§9.2) |
| `i18n_get_system_locale` | String table (§12) |
| `time_ms` | Frame-continuity guard (§6.3) |
| PKJS: Clay, `Pebble.sendAppMessage` | Settings page and forwarding |
