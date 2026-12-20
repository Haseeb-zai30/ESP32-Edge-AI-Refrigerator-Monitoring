// Host-side check of firmware/refrigerator_inference/refrigerator_inference.ino
// Compiles the real sketch against the real exported Edge Impulse library (with
// Arduino/WiFi/DHT mocks) and runs a scripted sensor scenario, including failed
// DHT22 reads. Exit code 0 = every expectation held.
#include "Arduino.h"
#include "../../firmware/refrigerator_inference/refrigerator_inference.ino"

static int failures = 0;

static void expect(const char *what, bool cond) {
  printf("   %s %s\n", cond ? "PASS" : "FAIL", what);
  if (!cond) failures++;
}

// Advance the fake clock to the next scheduled tick, set the fake sensors and run loop() once.
static void tick(float t, float h, int adc, const char *name) {
  g_mock_millis = nextTickMs;
  g_mock_temp = t; g_mock_hum = h; g_mock_adc = adc;
  loop();
  printf("-- %s\n", name);
  server.handlers["/data"]();
  printf("HTTP_JSON:%s\n", g_last_http_body.c_str());
}

int main() {
  setup();
  expect("sampling interval is 1000 ms", SAMPLE_INTERVAL_MS == 1000);

  g_mock_wifi_status = WL_DISCONNECTED;
  g_mock_millis += 500; loop();
  expect("HTTP server not started before Wi-Fi is up", !server.begun);

  tick(3.4f, 62.0f, 4048, "closed fridge, first sample");
  expect("first sample -> WARMUP", strcmp(latest.status, "WARMUP") == 0);

  g_mock_wifi_status = WL_CONNECTED;
  tick(3.4f, 62.0f, 4048, "closed fridge, second sample");
  expect("Wi-Fi up -> HTTP server started", server.begun);
  expect("2 valid samples -> NORMAL", strcmp(latest.status, "NORMAL") == 0);
  expect("NORMAL confidence >= 0.9", latest.confidence >= 0.9f);
  expect("pNormal + pAnomaly ~= 1", fabsf(latest.pNormal + latest.pAnomaly - 1.0f) < 0.05f);

  tick(3.4f, 62.0f, 4048, "closed fridge, third sample");
  expect("sliding window keeps classifying", strcmp(latest.status, "NORMAL") == 0);

  tick(NAN, NAN, 4048, "DHT22 read FAILS (NaN)");
  expect("failed read -> SENSOR_ERROR", strcmp(latest.status, "SENSOR_ERROR") == 0);
  expect("failed read -> sensorsValid false", !latest.sensorsValid);
  expect("failed read -> window discarded", windowFill == 0);
  expect("JSON carries null (not a made-up number) for invalid readings",
         g_last_http_body.find("\"temp\":null") != std::string::npos &&
         g_last_http_body.find("\"humidity\":null") != std::string::npos);
  expect("response sends CORS header for the standalone dashboard",
         g_last_http_headers.find("Access-Control-Allow-Origin: *") != std::string::npos);

  tick(3.4f, 62.0f, 4048, "recovery, first valid sample");
  expect("after failure: WARMUP again (no stale data used)", strcmp(latest.status, "WARMUP") == 0);

  tick(56.2f, 60.0f, 300, "hot + dark, 1st");
  tick(56.2f, 60.0f, 300, "hot + dark, 2nd");
  expect("56.2C / 60% / ADC 300 -> ANOMALY", strcmp(latest.status, "ANOMALY") == 0);
  expect("ANOMALY confidence >= 0.9", latest.confidence >= 0.9f);
  expect("pAnomaly is the larger score", latest.pAnomaly > latest.pNormal);

  tick(120.0f, 60.0f, 300, "out-of-range temperature (120C)");
  expect("out-of-range DHT22 value -> SENSOR_ERROR", strcmp(latest.status, "SENSOR_ERROR") == 0);

  tick(3.4f, 62.0f, 300, "light-only change, 1st");
  tick(3.4f, 62.0f, 300, "light-only change, 2nd");
  expect("weak/ambiguous input falls below threshold -> UNCERTAIN", strcmp(latest.status, "UNCERTAIN") == 0);

  printf("\n%s (%d failure%s)\n", failures ? "SKETCH CHECK FAILED" : "SKETCH CHECK PASSED",
         failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
