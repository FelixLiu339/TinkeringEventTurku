// Air pressure: the Sensor Kit's BMP280 barometer (I2C address 0x77).
#pragma once

#include <Arduino.h>

struct PressureReading {
  float pressureHPa;   // hectopascals (= millibars)
  float temperatureC;  // the chip's own temperature (runs a bit warm on the board)
};

// Detect and set up the sensor. Safe to call more than once. Returns false if it isn't connected.
bool pressureBegin();

// Call often; reads at most 4 times per second. Returns true when `out` holds a new reading.
bool pressurePoll(unsigned long now, PressureReading& out);
