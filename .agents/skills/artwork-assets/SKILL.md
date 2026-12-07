---
name: artwork-assets
description: Edit and regenerate Break Speed icons and store artwork from SVG sources, add watch resources, and keep credits current.
---

# Artwork and resources

Sources live in `resources/source/` (SVG); generated PNGs in `resources/images/`. Follow the
Pebble Iconography Style Guide (ART-1) and DESIGN.md §13.2: the app icon is a legal 8-ball
rack, apex down, on green felt; the menu icon is black on transparent, 25×25.

## Regenerate

```sh
tools/build_artwork.sh      # needs inkscape, and python3 with Pillow
```

It writes `menu_icon.png` (25×25, 1-bit alpha), `app_icon_144.png`, `app_icon_80.png` and
`app_icon_full.png` (1024 px). It is idempotent: without SVG changes the files are identical.
View every PNG after a change, at 1× for the menu icon.

## Watch resources

- Declare bitmaps in `package.json` `pebble.resources.media`; the menu icon has
  `"menuIcon": true`. The limit is 256 resources; the app uses one.
- On-screen balls, the table and the check mark are drawn with graphics primitives
  (`src/c/ui/`), so most visual changes need code rather than bitmaps.
- Ball, cloth and wood colors come from `src/c/ui/theme.h`; keep the icon consistent with them.

## Credits

Reused artwork must be Creative Commons licensed (ART-3). Add it with its license to
`CREDITS.md` and to the Credits section of `src/pkjs/config.js` (BAS-2).

## Store assets

Store screenshots are generated rather than drawn:
`python3 test/emulator/store_screenshots.py` writes `build/store-screenshots/<platform>/` from
a fixed state (emulator-management skill). Use `app_icon_144.png` and `app_icon_80.png` for the
listing.
