#!/usr/bin/env python3
"""Places emulator screenshots inside the watch bezel art to check labels against the buttons.

The bezel PNGs ship with the Pebble SDK (QEMU decorations). The screen origins and button boxes
come from PebbleOS `pebble/emscripten/shell.html`, which positions the same art. The art is about
3-5 % smaller than the real case, so it is a review aid, not a measurement (DESIGN.md §7.2).

  python3 tools/bezel_preview.py --platform emery a.png b.png -o sheet.png [--guides] [--scale 2]

Screenshots may be at any `pebble screenshot --scale`; they are reduced to the native size.
--guides draws a line across the screen at each button's center. Needs Pillow.
"""
import argparse
import sys
from pathlib import Path

from PIL import Image, ImageDraw

DECORATIONS = Path.home() / ".local/share/pebble-sdk/SDKs/4.44/toolchain/share/qemu/pebble-decorations"

# Frame art, screen rectangle (x, y, w, h) on it, and button boxes (x, y, w, h).
PLATFORMS = {
    "emery": {
        "skin": "pt2-sb", "screen": (46, 102, 200, 228),
        "buttons": {"back": (0, 112, 16, 60), "up": (277, 112, 16, 60),
                    "select": (277, 184, 16, 60), "down": (277, 260, 16, 60)},
    },
    "gabbro": {
        "skin": "pr2-gd14", "screen": (36, 100, 260, 260), "round": True,
        "buttons": {"back": (0, 212, 18, 36), "up": (298, 148, 22, 32),
                    "select": (308, 212, 22, 32), "down": (290, 276, 26, 34)},
    },
    "flint": {
        "skin": "p2d-wh", "screen": (38, 117, 144, 168),
        "buttons": {"back": (0, 116, 10, 48), "up": (210, 116, 10, 48),
                    "select": (210, 176, 10, 52), "down": (210, 240, 10, 44)},
    },
}
GUIDE = (255, 0, 255, 255)


def button_centers(platform):
    """Button centers in display pixels: {name: (x, y)}."""
    p = PLATFORMS[platform]
    sx, sy = p["screen"][:2]
    return {name: (x + w / 2 - sx, y + h / 2 - sy) for name, (x, y, w, h) in p["buttons"].items()}


def compose(platform, shot, guides=False):
    p = PLATFORMS[platform]
    frame = Image.open(DECORATIONS / f"{p['skin']}.png").convert("RGBA")
    sx, sy, sw, sh = p["screen"]
    screen = Image.open(shot).convert("RGBA").resize((sw, sh), Image.NEAREST)
    mask = None
    if p.get("round"):
        mask = Image.new("L", (sw, sh), 0)
        ImageDraw.Draw(mask).ellipse((0, 0, sw - 1, sh - 1), fill=255)
    out = Image.new("RGBA", frame.size, (255, 255, 255, 255))
    out.alpha_composite(frame)
    out.paste(screen, (sx, sy), mask)
    if guides:
        draw = ImageDraw.Draw(out)
        for name, (x, y, w, h) in p["buttons"].items():
            cy = y + h // 2
            draw.rectangle((x, y, x + w - 1, y + h - 1), outline=GUIDE)
            if name == "back":
                draw.line((x + w, cy, sx + sw // 3, cy), fill=GUIDE)
            else:
                draw.line((sx + sw * 2 // 3, cy, x, cy), fill=GUIDE)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--platform", required=True, choices=sorted(PLATFORMS))
    ap.add_argument("shots", nargs="+", type=Path)
    ap.add_argument("-o", "--out", type=Path, required=True)
    ap.add_argument("--guides", action="store_true", help="mark the button centers")
    ap.add_argument("--scale", type=int, default=1)
    ap.add_argument("--centers", action="store_true", help="print button centers and exit")
    args = ap.parse_args()
    if args.centers:
        for name, (x, y) in button_centers(args.platform).items():
            print(f"{name:7s} x={x:6.1f} y={y:6.1f}")
        return 0
    if not DECORATIONS.is_dir():
        sys.exit(f"bezel art not found in {DECORATIONS}; install SDK 4.44")
    tiles = [compose(args.platform, s, args.guides) for s in args.shots]
    gap = 12
    w = sum(t.width for t in tiles) + gap * (len(tiles) - 1)
    sheet = Image.new("RGBA", (w, max(t.height for t in tiles)), (255, 255, 255, 255))
    x = 0
    for t in tiles:
        sheet.alpha_composite(t, (x, 0))
        x += t.width + gap
    if args.scale != 1:
        sheet = sheet.resize((sheet.width * args.scale, sheet.height * args.scale), Image.NEAREST)
    sheet.convert("RGB").save(args.out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
