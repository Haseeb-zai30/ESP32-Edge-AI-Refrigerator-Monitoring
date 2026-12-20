#pragma once
#include "Arduino.h"
#define DHT22 22
extern float g_mock_temp;   // NAN simulates a failed read
extern float g_mock_hum;
class DHT {
 public:
  DHT(uint8_t, uint8_t) {}
  void begin() {}
  float readTemperature() { return g_mock_temp; }
  float readHumidity()    { return g_mock_hum; }
};
