#include <Wire.h>
#include "Arduino_SensorKit.h"
#include "DinoGame.h"
#include "src/sensors/SensorMonitor.h"

// ================= Pin Definitions (Renamed to avoid UNO R4 macro clash) =================
const int KNOB_PIN      = A0; // Rotary Potentiometer
const int BTN_PIN       = 4;  // Button
const int BUZZER_PIN    = 5;  // Buzzer
const int WATER_LED_PIN = 6;  // Water Reminder LED

// ================= System State Machine =================
enum SystemState {
  STATE_MENU,       // Main Menu
  STATE_SET_FOCUS,  // Set Focus Time
  STATE_FOCUSING,   // Focus Timer Running
  STATE_PAUSED,     // Timer Paused
  STATE_TIME_UP,    // Timer Up / Ringing
  STATE_GAME,       // Dino Dash mini-game (DinoGame.cpp)
  STATE_SENSORS     // Live sensor readings (src/sensors/SensorMonitor.cpp)
};

SystemState currentState = STATE_MENU;
int menuIndex = 0; // 0: Focus Timer, 1: 10s Demo Mode, 2: Dino Dash game, 3: Sensor Monitor

// ================= Button Short/Long Press Detection =================
bool lastBtnState = LOW;
unsigned long btnPressTime = 0;
bool longPressHandled = false;
const unsigned long LONG_PRESS_MS = 800; // Long press threshold: 0.8 seconds

// ================= Timer & Reminder Variables =================
int focusMinutes = 25;               // Default focus time: 25 minutes
unsigned long remainingSeconds = 0;  // Remaining countdown seconds
unsigned long lastTickMs = 0;
bool isDemoMode = false;

// Water Reminder (Independent Background Timer)
unsigned long waterIntervalMs = 30UL * 60UL * 1000UL; // Default reminder interval: 30 mins
unsigned long lastWaterDrinkMs = 0;
bool needWater = false;

// Knob Debounce
int lastStableKnob = 0;

// ================= Function Prototypes (To ensure IDE compatibility) =================
void playBeep(int freq, int duration);
void goBackToMenu();
int checkButton(unsigned long now);
void handleWaterReminder(unsigned long now);
void handleMenu(int btnEvent);
void handleSetFocus(int btnEvent);
void handleFocusing(unsigned long now, int btnEvent);
void handlePaused(int btnEvent);
void handleTimeUp(unsigned long now, int btnEvent);

void setup() {
  Wire.begin(); // UNO R4 Minima must initialize I2C bus first

  Oled.begin();
  Oled.setFlipMode(true); // Change to false if the screen text is upside down
  Oled.setFont(u8x8_font_chroma48medium8_r);

  pinMode(BTN_PIN, INPUT);
  pinMode(WATER_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  lastStableKnob = analogRead(KNOB_PIN);
  lastWaterDrinkMs = millis();

  // Startup sound effect
  playBeep(1200, 60);
  delay(80);
  playBeep(1600, 80);
}

void loop() {
  unsigned long now = millis();

  // 1. Read and debounce knob value (0 ~ 1023)
  int rawKnob = analogRead(KNOB_PIN);
  if (abs(rawKnob - lastStableKnob) > 8) {
    lastStableKnob = rawKnob;
  }

  // 2. Detect button events (0: None, 1: Short Press, 2: Long Press, 3: Just Pressed Down)
  int btnEvent = checkButton(now);

  // 3. Background Logic: Water Reminder
  // (not during the game, where the button is used for jumping)
  if (needWater && btnEvent == 1 && currentState != STATE_GAME) {
    needWater = false;
    digitalWrite(WATER_LED_PIN, LOW);
    lastWaterDrinkMs = now;
    playBeep(1800, 50); // Check-in sound effect
    btnEvent = 0; 
  }
  handleWaterReminder(now);

  // 4. State Machine UI Dispatch
  switch (currentState) {
    case STATE_MENU:
      handleMenu(btnEvent);
      break;
    case STATE_SET_FOCUS:
      handleSetFocus(btnEvent);
      break;
    case STATE_FOCUSING:
      handleFocusing(now, btnEvent);
      break;
    case STATE_PAUSED:
      handlePaused(btnEvent);
      break;
    case STATE_TIME_UP:
      handleTimeUp(now, btnEvent);
      break;
    case STATE_GAME:
      if (dinoUpdate(now, btnEvent) == DINO_EXIT) {
        goBackToMenu();
      }
      break;
    case STATE_SENSORS:
      if (monitorUpdate(now, btnEvent) == MONITOR_EXIT) {
        goBackToMenu();
      }
      break;
  }

  // The game paces its own frames and needs quick button reads, so skip the delay there
  if (currentState != STATE_GAME) {
    delay(30);
  }
}

// ================= State Handling Functions =================

void handleMenu(int btnEvent) {
  // The knob range is split into four equal parts, one per menu item
  int newIndex = constrain(lastStableKnob / 256, 0, 3);
  if (newIndex != menuIndex) {
    menuIndex = newIndex;
    playBeep(900, 15); 
    Oled.clearDisplay();
  }

  Oled.setCursor(0, 0);
  Oled.print("= STUDY BUDDY = ");

  Oled.setCursor(0, 2);
  Oled.print(menuIndex == 0 ? "> Focus Timer   " : "  Focus Timer   ");

  Oled.setCursor(0, 3);
  Oled.print(menuIndex == 1 ? "> Demo (10s)    " : "  Demo (10s)    ");

  Oled.setCursor(0, 4);
  Oled.print(menuIndex == 2 ? "> Dino Dash     " : "  Dino Dash     ");

  Oled.setCursor(0, 5);
  Oled.print(menuIndex == 3 ? "> Sensor Monitor" : "  Sensor Monitor");

  if (btnEvent == 1) {
    playBeep(1400, 40);
    Oled.clearDisplay();
    if (menuIndex == 0) {
      isDemoMode = false;
      waterIntervalMs = 30UL * 60UL * 1000UL;
      currentState = STATE_SET_FOCUS;
    } else if (menuIndex == 1) {
      isDemoMode = true;
      remainingSeconds = 10;
      waterIntervalMs = 6000;
      lastWaterDrinkMs = millis();
      needWater = false;
      lastTickMs = millis();
      currentState = STATE_FOCUSING;
    } else if (menuIndex == 2) {
      dinoStart(BUZZER_PIN);
      currentState = STATE_GAME;
    } else {
      monitorStart(BUZZER_PIN);
      currentState = STATE_SENSORS;
    }
  }
}

void handleSetFocus(int btnEvent) {
  int newMinutes = map(lastStableKnob, 0, 1023, 1, 60);
  newMinutes = constrain(newMinutes, 1, 60);

  if (newMinutes != focusMinutes) {
    focusMinutes = newMinutes;
    playBeep(1000, 10); 
  }

  Oled.setCursor(0, 0);
  Oled.print("SET FOCUS TIME  ");

  Oled.setCursor(2, 3);
  if (focusMinutes < 10) Oled.print("0");
  Oled.print(focusMinutes);
  Oled.print(" : 00 min  ");

  Oled.setCursor(0, 6);
  Oled.print("[OK]Start [H]Esc");

  if (btnEvent == 1) {
    playBeep(1500, 60);
    remainingSeconds = (unsigned long)focusMinutes * 60UL;
    lastTickMs = millis();
    Oled.clearDisplay();
    currentState = STATE_FOCUSING;
  } else if (btnEvent == 2) {
    goBackToMenu();
  }
}

void handleFocusing(unsigned long now, int btnEvent) {
  if (now - lastTickMs >= 1000) {
    lastTickMs += 1000;
    if (remainingSeconds > 0) {
      remainingSeconds--;
    }
    if (remainingSeconds == 0) {
      Oled.clearDisplay();
      currentState = STATE_TIME_UP;
      return;
    }
  }

  int mins = remainingSeconds / 60;
  int secs = remainingSeconds % 60;

  Oled.setCursor(0, 0);
  Oled.print(isDemoMode ? "DEMO FOCUSING..." : "FOCUSING...     ");

  Oled.setCursor(4, 3);
  if (mins < 10) Oled.print("0");
  Oled.print(mins);
  Oled.print(":");
  if (secs < 10) Oled.print("0");
  Oled.print(secs);
  Oled.print("   ");

  Oled.setCursor(0, 6);
  if (needWater) {
    Oled.print("! DRINK WATER ! ");
  } else {
    Oled.print("[OK]Pause [H]Esc");
  }

  if (btnEvent == 1) {
    playBeep(900, 40);
    Oled.clearDisplay();
    currentState = STATE_PAUSED;
  } else if (btnEvent == 2) {
    goBackToMenu();
  }
}

void handlePaused(int btnEvent) {
  int mins = remainingSeconds / 60;
  int secs = remainingSeconds % 60;

  Oled.setCursor(0, 0);
  Oled.print("== PAUSED ==    ");

  Oled.setCursor(4, 3);
  if (mins < 10) Oled.print("0");
  Oled.print(mins);
  Oled.print(":");
  if (secs < 10) Oled.print("0");
  Oled.print(secs);

  Oled.setCursor(0, 6);
  Oled.print("[OK]Resume[H]Esc");

  if (btnEvent == 1) {
    playBeep(1400, 40);
    lastTickMs = millis();
    Oled.clearDisplay();
    currentState = STATE_FOCUSING;
  } else if (btnEvent == 2) {
    goBackToMenu();
  }
}

void handleTimeUp(unsigned long now, int btnEvent) {
  Oled.setCursor(0, 1);
  Oled.print("  TIME IS UP!   ");
  Oled.setCursor(0, 3);
  Oled.print(" Take a Break!  ");
  Oled.setCursor(0, 6);
  Oled.print("Press any key...");

  if ((now / 600) % 2 == 0) {
    tone(BUZZER_PIN, 1500);
  } else {
    noTone(BUZZER_PIN);
  }

  if (btnEvent == 1 || btnEvent == 2) {
    noTone(BUZZER_PIN);
    goBackToMenu();
  }
}

// ================= Background Helper Functions =================

void handleWaterReminder(unsigned long now) {
  if (!needWater && (now - lastWaterDrinkMs >= waterIntervalMs)) {
    needWater = true;
  }

  if (needWater) {
    digitalWrite(WATER_LED_PIN, (now / 300) % 2 == 0 ? HIGH : LOW);
  } else {
    digitalWrite(WATER_LED_PIN, LOW);
  }
}

int checkButton(unsigned long now) {
  bool currentBtn = digitalRead(BTN_PIN);
  int event = 0;

  if (currentBtn == HIGH && lastBtnState == LOW) {
    btnPressTime = now;
    longPressHandled = false;
    event = 3; // Just pressed down (the game jumps on this; other screens ignore it)
  } else if (currentBtn == HIGH && !longPressHandled) {
    if (now - btnPressTime >= LONG_PRESS_MS) {
      event = 2; 
      longPressHandled = true;
    }
  } else if (currentBtn == LOW && lastBtnState == HIGH) {
    if (!longPressHandled && (now - btnPressTime >= 30)) {
      event = 1; 
    }
  }

  lastBtnState = currentBtn;
  return event;
}

void goBackToMenu() {
  noTone(BUZZER_PIN);
  playBeep(700, 60);
  Oled.clearDisplay();
  currentState = STATE_MENU;
}

void playBeep(int freq, int duration) {
  tone(BUZZER_PIN, freq, duration);
}

