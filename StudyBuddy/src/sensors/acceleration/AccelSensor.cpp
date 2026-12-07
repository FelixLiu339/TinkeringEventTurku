#include "AccelSensor.h"
#include "Arduino_SensorKit.h"  // Accelerometer: the kit's LIS3DHTR object
#include "../I2CProbe.h"

static const uint8_t LIS3DHTR_I2C_ADDRESS = 0x19;
static const unsigned long READ_EVERY_MS  = 100;

static bool started = false;
static bool present = false;
static unsigned long lastReadAt = 0;

bool accelBegin() {
  if (!started) {
    started = true;
    present = i2cDevicePresent(LIS3DHTR_I2C_ADDRESS);
    if (present) Accelerometer.begin();  // takes ~100 ms, once
  }
  return present;
}

bool accelPoll(unsigned long now, AccelReading& out) {
  if (!present) return false;
  if (lastReadAt != 0 && now - lastReadAt < READ_EVERY_MS) return false;
  lastReadAt = now;

  out.x = Accelerometer.readX();
  out.y = Accelerometer.readY();
  out.z = Accelerometer.readZ();
  return true;
}
