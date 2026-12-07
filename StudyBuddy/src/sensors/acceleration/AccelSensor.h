// Acceleration: the Sensor Kit's LIS3DHTR 3-axis accelerometer (I2C address 0x19).
#pragma once

#include <Arduino.h>

struct AccelReading {
  float x, y, z;  // in g (1 g = gravity); lying flat, z is about 1
};

// Detect and set up the sensor. Safe to call more than once. Returns false if it isn't connected.
bool accelBegin();

// Call often; reads at most 10 times per second. Returns true when `out` holds a new reading.
bool accelPoll(unsigned long now, AccelReading& out);
