#!/bin/bash
# Regenerate the OLED screenshots in docs/images/screens/ from the real sketch code.
# The sketch is compiled for your computer against small stand-ins for the Arduino and
# Sensor Kit libraries (mock/), with a 128x64 framebuffer that uses the board's real font.
# A script then plays through every screen and saves each one as an SVG.
#
# Needs: a C++ compiler (clang++ or g++), python3, and the Arduino_SensorKit library
# installed (the font is read from it).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
SKETCH="$ROOT/StudyBuddy"
OUT="$ROOT/docs/images/screens"
LIBS="${ARDUINO_LIBRARIES:-$HOME/Documents/Arduino/libraries}"
FONTS="$LIBS/Arduino_SensorKit/src/U8g2/src/clib/u8x8_fonts.c"
WORK="$(mktemp -d)"
CXX="${CXX:-c++}"

[ -f "$FONTS" ] || { echo "Font file not found: $FONTS (set ARDUINO_LIBRARIES)"; exit 1; }

# Copy the display font the sketch uses out of the library
python3 - "$FONTS" "$WORK/font.c" <<'PY'
import sys
src = open(sys.argv[1], encoding="latin-1").read()
start = src.index("const uint8_t u8x8_font_chroma48medium8_r[")
end = src.index(";", start)
body = src[start:end + 1].replace(' U8X8_FONT_SECTION("u8x8_font_chroma48medium8_r")', "")
open(sys.argv[2], "w").write("#include <stdint.h>\n" + body + "\n")
PY

mkdir -p "$OUT"
cc -c "$WORK/font.c" -o "$WORK/font.o"
"$CXX" -std=gnu++17 -O1 -w -I"$HERE/mock" -include Arduino.h -DSCREENSHOT_DIR="\"$OUT\"" \
  -x c++ "$SKETCH/StudyBuddy.ino" \
  "$SKETCH/DinoGame.cpp" $(find "$SKETCH/src" -name '*.cpp') \
  "$HERE/screenshots.cpp" \
  -x none "$WORK/font.o" -o "$WORK/screenshots"
"$WORK/screenshots"
