// Plays through every Study Buddy screen on the host and saves each one as an SVG.
#include "Arduino_SensorKit.h"
#include <string>
unsigned long simTime = 0; int simKnob = 100; int simButton = LOW; bool simDelayed = false;
TwoWire Wire; MockOled Oled;
SensorKit_DHT20 Environment_I2C; SensorKit_BMP280 Pressure; SensorKit_LIS3DHTR Accelerometer;
void setup(); void loop();

static const char* OUT = SCREENSHOT_DIR;
static void save(const char* name) {
  const int S = 4, PAD = 20, W = 128 * S + PAD * 2, H = 64 * S + PAD * 2;
  std::string path = std::string(OUT) + "/" + name + ".svg";
  FILE* f = fopen(path.c_str(), "w");
  fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %d %d\" width=\"%d\" height=\"%d\">\n", W, H, W / 2, H / 2);
  fprintf(f, "<rect width=\"%d\" height=\"%d\" rx=\"14\" fill=\"#1b1f24\"/>\n", W, H);
  fprintf(f, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" rx=\"4\" fill=\"#05070a\"/>\n", PAD - 6, PAD - 6, 128 * S + 12, 64 * S + 12);
  fprintf(f, "<g fill=\"#dff1ff\" transform=\"translate(%d %d)\">\n", PAD, PAD);
  for (int y = 0; y < 64; y++) {
    for (int x = 0; x < 128;) {
      if (!Oled.pixel(x, y)) { x++; continue; }
      int x0 = x; while (x < 128 && Oled.pixel(x, y)) x++;
      fprintf(f, "<rect x=\"%d\" y=\"%.1f\" width=\"%.1f\" height=\"3.4\"/>", x0 * S, y * S + 0.3, (x - x0) * S - 0.6);
    }
  }
  fprintf(f, "\n</g>\n</svg>\n");
  fclose(f);
  printf("saved %s\n", path.c_str());
}

// ---- simple Dino Dash autoplayer (watches the screen like a player would) ----
static bool autoplay = false; static unsigned long autoRelease = 0, runStart = 0;
static bool dinoOnGround() { for (int x : {14, 15, 16, 19, 20, 21}) if (Oled.pixel(x, 58)) return true; return false; }
static bool rockIn(int x0, int x1) { for (int x = x0; x < x1; x++) for (int y = 50; y <= 58; y++) if (Oled.pixel(x, y)) return true; return false; }
static void tick() {
  simDelayed = false;
  if (autoplay) {
    if (simButton == HIGH && simTime >= autoRelease) simButton = LOW;
    float secs = (simTime - runStart) / 1000.0f;
    float speed = std::min(6.0f, 3.5f + 13.0f * secs / 300.0f);
    int reach = 24 + (int)(speed * 9) - 4;
    if (rockIn(25, reach) && dinoOnGround() && simButton == LOW) { simButton = HIGH; autoRelease = simTime + 60; }
  }
  loop();
  if (!simDelayed) simTime += 1;
}
static void run(unsigned long ms) { unsigned long end = simTime + ms; while (simTime < end) tick(); }
static void shortPress() { simButton = HIGH; run(80); simButton = LOW; run(100); }
static void longPress() { simButton = HIGH; run(1000); simButton = LOW; run(200); }

int main() {
  setup(); run(500);

  // Main menu
  simKnob = 100; run(300); save("menu-focus");
  simKnob = 600; run(300); save("menu-dino");
  simKnob = 900; run(300); save("menu-sensors");

  // Focus timer
  simKnob = 100; run(300); shortPress();
  simKnob = 416; run(300); save("focus-set");          // 25 minutes
  shortPress(); run(83000); save("focus-running");
  shortPress(); run(300); save("focus-paused");
  shortPress(); longPress();


  // Dino Dash
  simKnob = 600; run(300); shortPress(); run(200); save("dino-ready");
  shortPress(); runStart = simTime; autoplay = true;
  run(12000);
  for (int i = 0; i < 20000; i++) {  // wait for a nice mid-jump frame with a rock below
    tick();
    if (!dinoOnGround() && rockIn(10, 34)) { save("dino-running"); break; }
  }
  autoplay = false; simButton = LOW; run(6000); save("dino-over");
  longPress();

  // Sensor Monitor
  simKnob = 900; run(300); shortPress(); run(1500); save("sensors-temp-humidity");
  shortPress(); run(400);
  Pressure.p -= 12; run(600); save("sensors-pressure");   // board lifted ~1 m: -0.12 hPa
  Accelerometer.x = 0.71f; Accelerometer.y = -0.12f; Accelerometer.z = 0.69f;
  shortPress(); run(400); save("sensors-accel");
  longPress();

  // Demo mode: drink-water reminder at 6 s, time up at 10 s
  simKnob = 300; run(300); shortPress();
  run(7000); save("demo-water");
  run(4000); save("time-up");
  shortPress(); run(300);
}
