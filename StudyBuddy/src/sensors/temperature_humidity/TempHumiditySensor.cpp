#include "TempHumiditySensor.h"
#include "Arduino_SensorKit.h"  // Environment_I2C: the kit's DHT20 object
#include "../I2CProbe.h"

static const uint8_t DHT20_I2C_ADDRESS     = 0x38;
static const unsigned long READ_EVERY_MS   = 1000;  // the sensor's own minimum
static const unsigned long MEASURE_TIME_MS = 90;    // datasheet: ~80 ms per measurement

static bool started = false;
static bool present = false;
static bool measuring = false;
static unsigned long requestedAt = 0;
static unsigned long lastReadAt = 0;

bool tempHumidityBegin() {
  if (!started) {
    started = true;
    // DHT20::begin() only checks the connection; the base-class call skips the
    // kit wrapper's extra Wire.begin(), since the sketch already started I2C.
    present = i2cDevicePresent(DHT20_I2C_ADDRESS) && Environment_I2C.DHT20::begin();
  }
  return present;
}

bool tempHumidityPoll(unsigned long now, TempHumidityReading& out) {
  if (!present) return false;

  if (!measuring) {
    if (lastReadAt != 0 && now - lastReadAt < READ_EVERY_MS) return false;
    Environment_I2C.requestData();
    requestedAt = now;
    measuring = true;
    return false;
  }

  if (now - requestedAt < MEASURE_TIME_MS) return false;
  measuring = false;
  lastReadAt = now;
  if (Environment_I2C.readData() < 0 || Environment_I2C.convert() != DHT20_OK) {
    return false;  // a bad read now and then is normal: keep the last value
  }
  out.temperatureC = Environment_I2C.getTemperature();
  out.humidityPercent = Environment_I2C.getHumidity();
  return true;
}
