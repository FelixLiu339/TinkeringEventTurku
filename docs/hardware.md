# Hardware

![UNO R4 Minima on the Sensor Kit Base: knob A0, button D4, buzzer D5, LED D6, and four I2C devices](images/hardware.svg)

## Parts

| Part | Notes |
|---|---|
| **Arduino UNO R4 Minima** | Renesas RA4M1, 48 MHz Arm Cortex-M4, 256 KB flash, 32 KB RAM, USB-C |
| **Arduino Sensor Kit Base** | A shield with Grove modules already wired to the Arduino's pins by the circuit board |

The sketch uses about 30 % of the flash and 22 % of the RAM, so there is plenty of room for more features.

## Pins

| Module | Pin | Used for | In the code |
|---|---|---|---|
| Rotary potentiometer (knob) | `A0` | menu selection, focus time | `KNOB_PIN` |
| Button | `D4` | every press | `BTN_PIN` |
| Buzzer | `D5` | beeps, alarm, music | `BUZZER_PIN` |
| Red LED | `D6` | drink-water reminder | `WATER_LED_PIN` |
| Sound sensor | `A2` | *not used yet* | |
| Light sensor | `A3` | *not used yet* | |

> The pin names end in `_PIN` on purpose. The UNO R4 board package already defines `PIN_LED`
> (as pin 13), so a constant called `PIN_LED` in the sketch would not compile.

## I2C devices

The display and the three sensors share the I2C bus (the board's SDA and SCL pins). Each one has its
own address:

| Device | Address | Measures | Library object |
|---|---|---|---|
| SSD1306 OLED, 0.96", 128 × 64 | `0x3C` | (display) | `Oled` |
| DHT20 | `0x38` | temperature, humidity | `Environment_I2C` |
| BMP280 | `0x77` | air pressure (and its own temperature) | `Pressure` |
| LIS3DHTR | `0x19` | acceleration on X, Y, Z | `Accelerometer` |

These were confirmed with an I2C scan on our board. The library objects come from the
[Arduino_SensorKit](https://github.com/arduino-libraries/Arduino_SensorKit) library.

### The display

The sketch drives the OLED as a **16 × 8 grid of text cells**, each 8 × 8 pixels. Text goes into a cell
with `Oled.drawString(column, row, "text")` or `Oled.print()`. Two other tricks are used:
- **Big digits:** `Oled.draw2x2String()` draws double-size characters. The Sensor Monitor uses it.
- **Pixel graphics:** `Oled.drawTile()` sends raw 8 × 8 pixel blocks. Dino Dash draws its game area
  into a buffer and sends it this way.

## Sensor details

| Sensor | Range | How often the sketch reads it | Notes |
|---|---|---|---|
| DHT20 | −40 to 80 °C, 0–100 % RH | once a second | The sensor can't measure faster. Each reading takes ~80 ms, so the code asks for one and collects it on a later pass instead of waiting. |
| BMP280 | 300–1100 hPa | 4 times a second | Its temperature reading is the chip's own, which sits a little above room temperature. |
| LIS3DHTR | ±16 g (the library's setting) | 10 times a second | The screen's bars show −2 to +2 g, which covers tilting and gentle shaking. When the board is still, the total is about 1 g whichever way it's tilted. |

## Troubleshooting

**Text on the screen is upside down.** Change `Oled.setFlipMode(true)` to `false` in `setup()`.

**A sensor page says "Sensor missing".** That sensor didn't answer on I2C when the Sensor Monitor
first opened:
- Check that the Arduino sits fully in the Sensor Kit Base's headers.
- If you have snapped modules off the base, connect them back with Grove cables to the base's I2C sockets.
- **Older kits** have a **DHT11** (blue cover, on pin D3) instead of the DHT20 (black cover, marked IIC).
  The temperature/humidity module only supports the DHT20; a DHT11 needs a small change in
  `src/sensors/temperature_humidity/`, using the library's `Environment` object.

**To see what's on the I2C bus,** upload this short sketch and open the Serial Monitor at 115200 baud:

```cpp
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  Wire.begin();
  for (uint8_t address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found 0x");
      Serial.println(address, HEX);
    }
  }
}

void loop() {}
```

On a complete kit it prints `0x19`, `0x38`, `0x3C` and `0x77`.
