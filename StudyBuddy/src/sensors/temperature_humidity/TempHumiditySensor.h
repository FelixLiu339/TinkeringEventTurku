// Temperature and humidity: the Sensor Kit's DHT20 (I2C address 0x38).
#pragma once

#include <Arduino.h>

struct TempHumidityReading {
  float temperatureC;
  float humidityPercent;
};

// Detect and set up the sensor. Safe to call more than once. Returns false if it isn't connected.
bool tempHumidityBegin();

// Call often. The DHT20 can measure about once per second and needs ~80 ms per
// measurement, so this starts a measurement and collects it on a later call
// instead of waiting. Returns true when `out` holds a new reading.
bool tempHumidityPoll(unsigned long now, TempHumidityReading& out);
