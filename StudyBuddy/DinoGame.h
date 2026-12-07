// Dino Dash: a tiny endless-runner for the Study Buddy
// (UNO R4 Minima + Arduino Sensor Kit Base OLED).
// Press the button to jump over rocks; the game speeds up as the score grows.
#pragma once

#include <Arduino.h>

enum DinoResult {
  DINO_PLAYING,  // keep calling dinoUpdate()
  DINO_EXIT      // player long-pressed to leave: go back to the menu
};

// Reset the game and show its start screen. buzzerPin is used for sound effects.
void dinoStart(int buzzerPin);

// Run the game. Call it on every loop() pass while the game is open;
// it paces its own frames (~30 per second).
// btnEvent uses the sketch's checkButton() codes:
//   0 = none, 1 = short press (on release), 2 = long press, 3 = button just pressed down
DinoResult dinoUpdate(unsigned long now, int btnEvent);
