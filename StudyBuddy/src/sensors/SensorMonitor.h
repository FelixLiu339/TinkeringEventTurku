// Sensor Monitor: live readings from the Sensor Kit's on-board sensors.
// A short press switches between three pages:
//   1. temperature and humidity (DHT20)
//   2. air pressure (BMP280)
//   3. acceleration (LIS3DHTR)
#pragma once

#include <Arduino.h>

enum MonitorResult {
  MONITOR_OPEN,  // keep calling monitorUpdate()
  MONITOR_EXIT   // player long-pressed to leave: go back to the menu
};

// Set up the sensors (first time only) and show the first page. buzzerPin is used for click sounds.
void monitorStart(int buzzerPin);

// Call on every loop() pass while the monitor is open.
// btnEvent uses the sketch's checkButton() codes: 1 = short press, 2 = long press.
MonitorResult monitorUpdate(unsigned long now, int btnEvent);
