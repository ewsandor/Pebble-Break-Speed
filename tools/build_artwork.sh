#!/usr/bin/env bash
# Regenerates the icon PNGs in resources/images/ from the SVG sources in resources/source/.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
src="$root/resources/source"
out="$root/resources/images"

if ! command -v inkscape >/dev/null 2>&1; then
  echo "error: inkscape not found; install Inkscape 1.x to build the artwork" >&2
  exit 1
fi
if ! command -v python3 >/dev/null 2>&1 || ! python3 -c 'import PIL' 2>/dev/null; then
  echo "error: python3 with Pillow is required to threshold the menu icon" >&2
  exit 1
fi

mkdir -p "$out"

render() {  # svg png size
  inkscape "$1" --export-type=png --export-filename="$2" \
    --export-width="$3" --export-height="$3" >/dev/null 2>&1 \
    || { echo "error: inkscape failed to render $2" >&2; exit 1; }
}

render "$src/app_icon.svg" "$out/app_icon_full.png" 1024
render "$src/app_icon.svg" "$out/app_icon_144.png" 144
render "$src/app_icon.svg" "$out/app_icon_80.png" 80
render "$src/menu_icon.svg" "$out/menu_icon.png" 25

# Keep opaque black and white pixels distinct from the transparent background.
python3 - "$out/menu_icon.png" <<'PY'
import sys
from PIL import Image
path = sys.argv[1]
threshold = [0] * 128 + [255] * 128
with Image.open(path) as png:
    source = png.convert("RGBA")
alpha = source.getchannel("A").point(threshold)
icon = Image.new("RGB", source.size)
icon.paste(source.convert("L").point(threshold), mask=alpha)
icon.putalpha(alpha)
icon.save(path, optimize=True)
PY

for f in app_icon_full app_icon_144 app_icon_80 menu_icon; do
  echo "wrote resources/images/$f.png"
done
