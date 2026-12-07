#include "PressureSensor.h"
#include "Arduino_SensorKit.h"  // Pressure: the kit's BMP280 object
#include "../I2CProbe.h"

static const uint8_t BMP280_I2C_ADDRESS  = 0x77;
static const unsigned long READ_EVERY_MS = 250;

static bool started = false;
static bool present = false;
static unsigned long lastReadAt = 0;

bool pressureBegin() {
  if (!started) {
    started = true;
    present = i2cDevicePresent(BMP280_I2C_ADDRESS) && Pressure.begin();
  }
  return present;
}

bool pressurePoll(unsigned long now, PressureReading& out) {
  if (!present) return false;
  if (lastReadAt != 0 && now - lastReadAt < READ_EVERY_MS) return false;
  lastReadAt = now;

  uint32_t pascals = Pressure.readPressure();
  if (pascals == 0) return false;  // failed read
  out.pressureHPa = pascals / 100.0f;
  out.temperatureC = Pressure.readTemperature();
  return true;
}
