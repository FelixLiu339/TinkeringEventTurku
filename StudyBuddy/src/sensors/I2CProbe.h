// Shared helper for the sensor modules: is anything answering at this I2C address?
#pragma once

#include <Wire.h>

inline bool i2cDevicePresent(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}
