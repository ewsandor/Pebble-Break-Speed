---
name: clay-settings
description: Change the Break Speed Clay settings page or a SETTINGS key end to end, preview the page offline, and run its self-test.
---

# Clay settings page

Files: `src/pkjs/config.js` (page layout), `src/pkjs/custom-clay.js` (runs inside the page:
goal units and order), `src/pkjs/settings.js` (page values to the SETTINGS message; pure and
tested), `src/pkjs/index.js` (events). The watch side is `src/c/app/settings.c`. The page
must stay short and self-explanatory (PH-1), and settings are sent only on save (PH-2).

## Adding or changing a setting

1. `package.json` `pebble.messageKeys`: add the key; append, because the order sets the
   numeric IDs.
2. `config.js`: the control, with a short label and, if needed, a one-line description.
3. `settings.js` `toMessage`: the default and validation; extend `test/pkjs/settings.test.js`.
4. `settings.c`: the `Settings` field, its default, `prv_sanitize` and `prv_inbox`. A change
   to the persisted struct needs a new `SCHEMA_VERSION` (DESIGN.md §9.4).
5. The app behavior, then DESIGN.md §9.1–§9.4, and README if users see it.

`custom-clay.js` is injected with `toString()`, so it must not use `require` or outside
variables. Clay inputs have no `name` attribute: in the page use
`clayConfig.getItemByMessageKey()`; in tests select inputs by order.

## Preview and self-test

```sh
npm ci                                            # Clay from package-lock.json
node tools/clay_preview.js                        # writes build/clay-preview/settings.html
chromium-browser --headless=new --hide-scrollbars --window-size=420,1700 \
  --virtual-time-budget=3000 --screenshot=build/clay-preview/settings.png \
  build/clay-preview/settings.html
python3 test/pkjs/clay_selftest.py                # unit conversion and goal-order checks
node test/pkjs/settings.test.js
```

Use `google-chrome` or `chromium` if that is the installed name. After a visible change, copy
the screenshot to `docs/design/mockups/settings.png` (DESIGN.md §9.1).

On the emulator, `pebble emu-app-config --emulator emery --vnc` opens the real page; saving it
sends SETTINGS to the running app (look for `settings units=...` in the debug log).
