#pragma once
#include <cstdint>
struct TwoWire { void begin() {} void beginTransmission(uint8_t) {} int endTransmission() { return 0; } };
extern TwoWire Wire;
