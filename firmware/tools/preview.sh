#!/bin/bash
# Build and run the host preview of the scoreboard layout.
# Usage: firmware/tools/preview.sh [output-dir]   (default: firmware/build/preview)
# Needs a host g++ and pimoroni-pico in firmware/build (ci_prepare_all).
set -e
FW="$(cd "$(dirname "$0")/.." && pwd)"
PIMORONI="${PIMORONI_PICO_PATH:-$FW/build/pimoroni-pico}"
OUT="${1:-$FW/build/preview}"
mkdir -p "$OUT"

g++ -std=c++17 -O1 -Wall -Wextra \
    -I"$FW/src" -I"$PIMORONI" \
    "$FW/tools/preview.cpp" \
    "$FW/src/scoreboard_view.cpp" \
    "$FW/src/panel_text.cpp" \
    "$FW/src/animations.cpp" \
    "$PIMORONI/libraries/bitmap_fonts/bitmap_fonts.cpp" \
    -o "$OUT/preview"

"$OUT/preview" "$OUT"

# Convert to PNG / animated GIF when ImageMagick is around.
if command -v magick >/dev/null; then
  for name in anim_game anim_set; do
    magick -delay 4 -loop 0 "$OUT/${name}"_*.ppm "$OUT/$name.gif" && rm "$OUT/${name}"_*.ppm
  done
  for ppm in "$OUT"/*.ppm; do
    magick "$ppm" "${ppm%.ppm}.png" && rm "$ppm"
  done
fi
