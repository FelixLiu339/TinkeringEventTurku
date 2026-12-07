#include "SensorMonitor.h"
#include "Arduino_SensorKit.h"  // the shared Oled object (U8x8: 16x8 grid of 8x8 tiles)
#include "temperature_humidity/TempHumiditySensor.h"
#include "pressure/PressureSensor.h"
#include "acceleration/AccelSensor.h"

// ================= Pages =================
enum Page { PAGE_TEMP_HUMIDITY, PAGE_PRESSURE, PAGE_ACCEL, PAGE_COUNT };

static Page page = PAGE_TEMP_HUMIDITY;
static int buzzer = -1;

static bool tempHumidityOk, pressureOk, accelOk;  // sensor answered at startup

// Last values, so a page shows something straight away when you come back to it
static bool haveTempHumidity = false;
static TempHumidityReading lastTempHumidity;
static bool havePressureBaseline = false;
static float pressureBaselineHPa;  // first reading after opening the page

// ================= Text helpers =================

// Format v with 1 or 2 decimals without printf's float support, e.g. "-3.4" or "+0.59".
static void formatFixed(char* out, size_t size, float v, int decimals, bool plusSign) {
  long scale = (decimals == 2) ? 100 : 10;
  long scaled = lroundf(v * scale);
  const char* sign = scaled < 0 ? "-" : (plusSign ? "+" : "");
  scaled = labs(scaled);
  snprintf(out, size, "%s%ld.%0*ld", sign, scaled / scale, decimals, scaled % scale);
}

// Right-align text in a field of `width` characters.
static void padLeft(char* out, size_t size, const char* text, int width) {
  snprintf(out, size, "%*s", width, text);
}

// Big digits: 6 characters at double size fill columns 0-11 of two text rows.
static void drawBigValue(int row, float v, bool valid) {
  char num[10], field[10];
  if (valid) formatFixed(num, sizeof(num), v, 1, false);
  else strcpy(num, "--.-");
  padLeft(field, sizeof(field), num, 6);
  Oled.draw2x2String(0, row, field);
}

static void drawMissing() {
  Oled.drawString(0, 3, " Sensor missing ");
  Oled.drawString(0, 4, " (check I2C)    ");
}

// ================= Page layouts =================

static void drawPageFrame() {
  static const char* const TITLES[PAGE_COUNT] = {
    "TEMP & HUMID 1/3",
    "AIR PRESSURE 2/3",
    "ACCELERATION 3/3",
  };
  Oled.clearDisplay();
  Oled.setInverseFont(1);
  Oled.drawString(0, 0, TITLES[page]);
  Oled.setInverseFont(0);
  Oled.drawString(0, 7, "[OK]Next [H]Esc ");

  switch (page) {
    case PAGE_TEMP_HUMIDITY:
      if (!tempHumidityOk) { drawMissing(); break; }
      Oled.drawString(12, 2, "Temp");
      Oled.drawString(12, 3, "  C ");
      Oled.drawString(12, 5, "Hum ");
      Oled.drawString(12, 6, "  % ");
      drawBigValue(2, lastTempHumidity.temperatureC, haveTempHumidity);
      drawBigValue(5, lastTempHumidity.humidityPercent, haveTempHumidity);
      break;

    case PAGE_PRESSURE:
      if (!pressureOk) { drawMissing(); break; }
      Oled.drawString(12, 2, "Pres");
      Oled.drawString(12, 3, " hPa");
      drawBigValue(2, 0, false);
      havePressureBaseline = false;  // measure the change from now on
      break;

    case PAGE_ACCEL:
      if (!accelOk) { drawMissing(); break; }
      break;

    default:
      break;
  }
}

static void showTempHumidity(const TempHumidityReading& r) {
  drawBigValue(2, r.temperatureC, true);
  drawBigValue(5, r.humidityPercent, true);
}

static void showPressure(const PressureReading& r) {
  if (!havePressureBaseline) {
    havePressureBaseline = true;
    pressureBaselineHPa = r.pressureHPa;
  }
  drawBigValue(2, r.pressureHPa, true);

  char num[10], line[17];
  formatFixed(num, sizeof(num), r.temperatureC, 1, false);
  snprintf(line, sizeof(line), "Chip temp %5sC", num);
  Oled.drawString(0, 5, line);
  // Lift the board up a metre and this drops by about 0.12 hPa
  formatFixed(num, sizeof(num), r.pressureHPa - pressureBaselineHPa, 2, true);
  snprintf(line, sizeof(line), "Change %6shPa", num);
  Oled.drawString(0, 6, line);
}

// A bar 64 px wide (8 tiles) centred on zero, covering -2 g .. +2 g.
static void drawAxisBar(int row, float g) {
  static const int BAR_TILES = 8;
  static const int BAR_W = BAR_TILES * 8;
  static const int CENTER = BAR_W / 2;
  static const float PX_PER_G = 16.0f;

  uint8_t cols[BAR_W];
  int end = CENTER + (int)lroundf(constrain(g, -2.0f, 2.0f) * PX_PER_G);
  end = constrain(end, 0, BAR_W - 1);
  int lo = min(CENTER, end), hi = max(CENTER, end);

  for (int x = 0; x < BAR_W; x++) {
    uint8_t c = 0;
    if (x == CENTER) c = 0xFF;                                   // zero line
    else if (x == CENTER - 16 || x == CENTER + 16) c = 0x81;     // +-1 g ticks
    if (x >= lo && x <= hi) c |= 0x3C;                           // the bar itself
    cols[x] = c;
  }
  Oled.drawTile(16 - BAR_TILES, row, BAR_TILES, cols);
}

static void showAccel(const AccelReading& r) {
  const float axes[3] = {r.x, r.y, r.z};
  const char names[3] = {'X', 'Y', 'Z'};
  char num[10], line[10];
  for (int i = 0; i < 3; i++) {
    formatFixed(num, sizeof(num), axes[i], 2, true);
    snprintf(line, sizeof(line), "%c%6sg", names[i], num);  // 8 characters
    Oled.drawString(0, 2 + i, line);
    drawAxisBar(2 + i, axes[i]);
  }

  char total[17];
  formatFixed(num, sizeof(num), sqrtf(r.x * r.x + r.y * r.y + r.z * r.z), 2, false);
  snprintf(total, sizeof(total), "Total %8s g", num);
  Oled.drawString(0, 6, total);
}

// ================= Public interface =================

void monitorStart(int buzzerPin) {
  buzzer = buzzerPin;
  tempHumidityOk = tempHumidityBegin();
  pressureOk = pressureBegin();
  accelOk = accelBegin();
  page = PAGE_TEMP_HUMIDITY;
  drawPageFrame();
}

MonitorResult monitorUpdate(unsigned long now, int btnEvent) {
  if (btnEvent == 2) return MONITOR_EXIT;  // long press: back to the menu
  if (btnEvent == 1) {                     // short press: next sensor
    tone(buzzer, 1000, 20);
    page = (Page)((page + 1) % PAGE_COUNT);
    drawPageFrame();
  }

  // Only the sensor on screen is read
  switch (page) {
    case PAGE_TEMP_HUMIDITY: {
      TempHumidityReading r;
      if (tempHumidityPoll(now, r)) {
        lastTempHumidity = r;
        haveTempHumidity = true;
        showTempHumidity(r);
      }
      break;
    }
    case PAGE_PRESSURE: {
      PressureReading r;
      if (pressurePoll(now, r)) showPressure(r);
      break;
    }
    case PAGE_ACCEL: {
      AccelReading r;
      if (accelPoll(now, r)) showAccel(r);
      break;
    }
    default:
      break;
  }
  return MONITOR_OPEN;
}
