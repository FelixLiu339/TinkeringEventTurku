# Building and uploading

There are three ways to get the sketch onto the board. All of them need the same two things:

| What | Name | Tested version |
|---|---|---|
| Board package | **Arduino UNO R4 Boards** (`arduino:renesas_uno`) | 1.6.0 |
| Library | **Arduino_SensorKit**, which installs DHT20 and Grove LIS3DHTR with it | 1.4.0 |

> While compiling you'll see *"library Arduino_Sensorkit claims to run on avr, mbed_giga architecture(s)"*.
> This warning is harmless: the library supports the UNO R4 Minima even though its metadata doesn't list it.

## Option 1: Arduino IDE 2 (easiest)

1. *Tools → Board → Boards Manager*: search **UNO R4** and install **Arduino UNO R4 Boards**.
2. *Tools → Manage Libraries*: search **Arduino_SensorKit**, click **Install**, then **Install all** for the dependencies.
3. *File → Open*: choose `StudyBuddy/StudyBuddy.ino`. The other files in the folder open as tabs.
4. *Tools → Board*: choose **Arduino UNO R4 Minima**. *Tools → Port*: choose the board's USB port.
5. Click **Upload** (→).

## Option 2: arduino-cli

```bash
# one-time setup
arduino-cli core install arduino:renesas_uno
arduino-cli lib install Arduino_SensorKit

# compile and upload (replace the port with yours: `arduino-cli board list` shows it)
arduino-cli compile --fqbn arduino:renesas_uno:minima StudyBuddy
arduino-cli upload  --fqbn arduino:renesas_uno:minima -p /dev/cu.usbmodem1401 StudyBuddy
```

On Windows the port looks like `COM5`; on Linux, like `/dev/ttyACM0`.

## Option 3: Apple Silicon Mac without Rosetta

The UNO R4 board package ships Intel-only (x86_64) tools. On an M-series Mac they need **Rosetta**:

```bash
softwareupdate --install-rosetta --agree-to-license
```

After that, options 1 and 2 work normally. If you can't or don't want to install Rosetta,
[`tools/flash-r4-apple-silicon.sh`](../tools/flash-r4-apple-silicon.sh) builds and uploads with native tools instead:

```bash
# one-time setup
brew install arduino-cli dfu-util
arduino-cli core install arduino:renesas_uno
arduino-cli lib install Arduino_SensorKit
pip3 install pyserial
# Download "arm-gnu-toolchain-<version>-darwin-arm64-arm-none-eabi.tar.xz" from
# https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads and unpack it:
mkdir -p ~/.local/opt && tar -xJf ~/Downloads/arm-gnu-toolchain-*-darwin-arm64-arm-none-eabi.tar.xz -C ~/.local/opt

# every time
tools/flash-r4-apple-silicon.sh
```

What the script does:

1. **Compiles** with Arm's native GCC 14 in place of the board package's GCC 7. GCC 14 is stricter,
   so it relaxes a single check that fails in the board package's own USB code. Nothing in this
   project needs it.
2. **Restarts the board into upload mode** by opening its port at 1200 baud. In that mode the board
   shows up as USB device `2341:0369`.
3. **Uploads** with Homebrew's native `dfu-util`.

The script assumes the toolchain is in `~/.local/opt/arm-gnu-toolchain-14.2.rel1-darwin-arm64-arm-none-eabi/`.
For another version or location, set `ARM_TOOLCHAIN` to its `bin/` folder:

```bash
ARM_TOOLCHAIN=~/tools/arm-gnu-toolchain-14.3/bin tools/flash-r4-apple-silicon.sh
```

You can also pass a different sketch folder and port: `tools/flash-r4-apple-silicon.sh path/to/Sketch /dev/cu.usbmodem14101`.

## Why the sketch is in a folder

The Arduino tools require a sketch's main file to sit in a folder of the same name
(`StudyBuddy/StudyBuddy.ino`). They compile the `.cpp` files next to it, plus everything under its
`src/` folder, including subfolders. Files in any other subfolder are **not** compiled, which is why
the modules live in `src/`.

## Troubleshooting

| Problem | Fix |
|---|---|
| `bad CPU type in executable` | You're on Apple Silicon without Rosetta: see option 3. |
| `main file missing from sketch` | Open or compile the `StudyBuddy` folder, not the repository root. |
| Upload can't find the board | **Double-press the reset button** on the R4: the LED fades in and out, and the board waits in upload mode. Then upload again. |
| The port changes name between uploads | Normal: the board switches USB modes while uploading. Choose the port again, or let the flash script find it. |
| `'PIN_LED' ... conflicts` | Don't name constants `PIN_LED`: the R4 board package already uses that name. |
