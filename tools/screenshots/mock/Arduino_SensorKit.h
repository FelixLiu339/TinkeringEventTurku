#pragma once
#include "Arduino.h"
#include "Wire.h"
extern const uint8_t u8x8_font_chroma48medium8_r[];

// 128x64 framebuffer drawn with the real U8x8 font, so screenshots match the board.
struct MockOled {
  uint8_t px[8][128];  // 8 pages of column bytes, LSB on top (same as the SSD1306)
  int cx = 0, cy = 0; bool inv = false;
  void begin() { clearDisplay(); }
  void setFlipMode(bool) {}
  void setFont(const uint8_t*) {}
  void setInverseFont(uint8_t i) { inv = i; }
  void clearDisplay() { memset(px, 0, sizeof px); }
  void setCursor(int x, int y) { cx = x; cy = y; }
  const uint8_t* glyph(char c) { if (c < 32 || c > 127) c = ' '; return u8x8_font_chroma48medium8_r + 4 + (c - 32) * 8; }
  void putc_(char c) {
    if (cx < 16 && cy < 8) { const uint8_t* g = glyph(c); for (int i = 0; i < 8; i++) px[cy][cx * 8 + i] = inv ? ~g[i] : g[i]; }
    cx++;
  }
  void print(const char* s) { while (*s) putc_(*s++); }
  void print(int v) { char b[16]; snprintf(b, sizeof b, "%d", v); print(b); }
  void drawString(int x, int y, const char* s) { cx = x; cy = y; print(s); }
  void draw2x2String(int x, int y, const char* s) {
    for (; *s; s++, x += 2) {
      const uint8_t* g = glyph(*s);
      for (int col = 0; col < 8; col++) for (int bit = 0; bit < 8; bit++) {
        bool on = (g[col] >> bit) & 1; if (inv) on = !on;
        for (int dx = 0; dx < 2; dx++) for (int dy = 0; dy < 2; dy++) {
          int X = x * 8 + col * 2 + dx, Y = y * 8 + bit * 2 + dy;
          if (X < 128 && Y < 64) { if (on) px[Y / 8][X] |= 1 << (Y % 8); else px[Y / 8][X] &= ~(1 << (Y % 8)); }
        }
      }
    }
  }
  void drawTile(uint8_t x, uint8_t y, uint8_t cnt, uint8_t* p) { for (int t = 0; t < cnt; t++) memcpy(&px[y][(x + t) * 8], p + t * 8, 8); }
  bool pixel(int x, int y) const { return (px[y / 8][x] >> (y % 8)) & 1; }
};
extern MockOled Oled;

// Sensor mocks with values the screenshot script sets
#define DHT20_OK 0
struct DHT20 {
  float t = 22.5f, h = 38.0f;
  bool begin() { return true; }
  int requestData() { return 0; }
  int readData() { return 7; }
  int convert() { return DHT20_OK; }
  float getTemperature() { return t; }
  float getHumidity() { return h; }
};
struct SensorKit_DHT20 : DHT20 {};
struct SensorKit_BMP280 { uint32_t p = 100860; float t = 24.1f; bool begin() { return true; } uint32_t readPressure() { return p; } float readTemperature() { return t; } };
struct SensorKit_LIS3DHTR { float x = 0.13f, y = -0.19f, z = 1.0f; bool begin() { return true; } float readX() { return x; } float readY() { return y; } float readZ() { return z; } };
extern SensorKit_DHT20 Environment_I2C; extern SensorKit_BMP280 Pressure; extern SensorKit_LIS3DHTR Accelerometer;
