// Host-side check of firmware/sensor_data_collection/sensor_data_collection.ino:
// scripted DHT22 failures must produce '#' warnings and NO fabricated rows.
#include "Arduino.h"
#include "../../firmware/sensor_data_collection/sensor_data_collection.ino"

static void tick(float t, float h, int adc) {
  g_mock_millis = nextSampleMs;
  g_mock_temp = t; g_mock_hum = h; g_mock_adc = adc;
  loop();
}

int main() {
  setup();
  tick(3.4f, 62.0f, 4048);   // 0 valid
  tick(3.4f, 62.0f, 4048);   // 1 valid
  tick(NAN, NAN, 4048);      // 2 failed read
  tick(NAN, 60.0f, 4048);    // 3 half-failed read
  tick(120.0f, 60.0f, 4048); // 4 out of DHT22 range
  tick(3.5f, 61.5f, 3900);   // 5 valid
  tick(3.5f, 61.5f, 5000);   // 6 impossible ADC value
  tick(3.6f, 61.0f, 3800);   // 7 valid
  return 0;
}
