#!/bin/bash
# Compile and upload a sketch to the Arduino UNO R4 Minima on an Apple Silicon Mac
# WITHOUT Rosetta. (With Rosetta installed, the Arduino IDE or plain arduino-cli works as usual.)
#
# One-time setup (see docs/building.md):
#   brew install arduino-cli dfu-util
#   arduino-cli core install arduino:renesas_uno
#   arduino-cli lib install Arduino_SensorKit
#   Download "arm-gnu-toolchain-...-darwin-arm64-arm-none-eabi.tar.xz" from developer.arm.com
#   and unpack it, e.g. into ~/.local/opt/
#   pip3 install pyserial
#
# Usage: tools/flash-r4-apple-silicon.sh [sketch_dir] [port]
#   sketch_dir defaults to StudyBuddy/, port to the first /dev/cu.usbmodem* found.
#   Set ARM_TOOLCHAIN to the toolchain's bin/ folder if it isn't in the default place.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SKETCH="${1:-$HERE/../StudyBuddy}"
PORT="${2:-$(ls /dev/cu.usbmodem* 2>/dev/null | head -1)}"
TC="${ARM_TOOLCHAIN:-$HOME/.local/opt/arm-gnu-toolchain-14.2.rel1-darwin-arm64-arm-none-eabi/bin}"
SKETCH="$(cd "$SKETCH" && pwd)"
NAME="$(basename "$SKETCH")"
BUILD="$(mktemp -d)"

[ -x "$TC/arm-none-eabi-gcc" ] || { echo "ARM toolchain not found in $TC (set ARM_TOOLCHAIN)"; exit 1; }
[ -n "$PORT" ] || { echo "No board found on /dev/cu.usbmodem*: is it plugged in?"; exit 1; }

# The board package ships an Intel-only GCC 7; use the native GCC 14 instead.
# GCC 14 treats one line in the board package's USB code as an error, so relax that single check.
arduino-cli compile --fqbn arduino:renesas_uno:minima \
  --build-property "build.compiler_path=$TC/" \
  --build-property "compiler.c.extra_flags=-Wno-error=return-mismatch" \
  --output-dir "$BUILD" "$SKETCH"

# Opening the port at 1200 baud restarts the board into its upload mode (USB id 2341:0369).
python3 -c "import serial,time; s=serial.Serial('$PORT',1200); time.sleep(0.2); s.close()" || true
for _ in $(seq 20); do
  timeout 3 dfu-util -l 2>/dev/null | grep -q "2341:0369" && break
  sleep 0.5
done

# Homebrew's dfu-util is native; it lacks the Arduino fork's -Q flag, so that is left out.
dfu-util --device 0x2341:0x0069,:0x0369 -a0 -D "$BUILD/$NAME.ino.bin" -R
