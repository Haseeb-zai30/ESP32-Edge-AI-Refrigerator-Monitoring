/*
 * Starter Inference + Wi-Fi Telemetry Sketch
 * Project: ESP32 Edge AI Refrigerator Monitoring System
 *
 * NOTE: Wi-Fi credentials, endpoint URL, and ADC-to-physical scaling are
 * starter placeholders—update them to match your actual setup and replace
 * simulated analog scaling with physical DHT22/LDR calibration when used on hardware.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <refrigirator_ML_inferencing.h>

// --- Starter Wi-Fi & Telemetry Configuration (Replace before use) ---
static const char* WIFI_SSID     = "HABIBI";
static const char* WIFI_PASSWORD = "@123@1234";
static const char* TELEMETRY_URL = "http://YOUR_DASHBOARD_HOST/api/telemetry";

// --- Pins & Sampling Configuration ---
static const int TEMP_PIN = 34; // Analog input (matches documented temp pin)
static const int HUM_PIN  = 32; // Analog input (verify against your wiring)
static const int LIGHT_PIN = 35; // Analog input (verify against your wiring)

static const size_t FEATURES_PER_SAMPLE = 3; // temperature (°C), humidity (%), illumination (lux)
static const size_t SAMPLES_PER_WINDOW  = EI_CLASSIFIER_RAW_SAMPLE_COUNT; // Expected: 2 at 1 Hz
static const size_t TOTAL_FEATURE_COUNT = FEATURES_PER_SAMPLE * SAMPLES_PER_WINDOW; // Expected: 6
static const unsigned long SAMPLE_INTERVAL_MS = 1000; // 1 Hz

static float feature_buffer[TOTAL_FEATURE_COUNT];

// Starter scaling helper (replace with actual sensor calibration/driver)
static void read_sample(float &temp_c, float &humidity_pct, float &lux) {
  int raw_temp  = analogRead(TEMP_PIN);
  int raw_hum   = analogRead(HUM_PIN);
  int raw_light = analogRead(LIGHT_PIN);

  // Linear ADC (0..4095) scaling placeholders
  temp_c       = (raw_temp / 4095.0f) * 30.0f;   // e.g., 0..30 °C placeholder
  humidity_pct = (raw_hum / 4095.0f) * 100.0f;  // 0..100 %
  lux          = (raw_light / 4095.0f) * 5000.0f; // 0..5000 lux
}

static int raw_feature_get_data(size_t offset, size_t length, float *out_ptr) {
  memcpy(out_ptr, feature_buffer + offset, length * sizeof(float));
  return 0;
}

static void connect_wifi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long start_attempt = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start_attempt) < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection timed out; continuing local inference.");
  }
}

static void send_telemetry(float temp_c, float humidity_pct, float lux,
                           const char* label, float confidence) {
  char payload[256];
  snprintf(payload, sizeof(payload),
           "{\"temp\":%.2f,\"humidity\":%.2f,\"light\":%.0f,\"status\":\"%s\",\"confidence\":%.4f}",
           temp_c, humidity_pct, lux, label, confidence);

  Serial.println(payload);

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  HTTPClient http;
  http.begin(TELEMETRY_URL);
  http.addHeader("Content-Type", "application/json");
  int http_code = http.POST(payload);
  if (http_code > 0) {
    Serial.printf("Telemetry HTTP status: %d\n", http_code);
  } else {
    Serial.printf("Telemetry POST failed: %s\n", http.errorToString(http_code).c_str());
  }
  http.end();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  if (EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME != FEATURES_PER_SAMPLE) {
    Serial.printf("Warning: expected %u features/frame, model has %u\n",
                  (unsigned)FEATURES_PER_SAMPLE,
                  (unsigned)EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME);
  }

  connect_wifi();
}

void loop() {
  connect_wifi();

  float latest_temp = 0.0f;
  float latest_hum  = 0.0f;
  float latest_lux  = 0.0f;

  // Collect 2 consecutive samples at 1 Hz (6 values total)
  for (size_t s = 0; s < SAMPLES_PER_WINDOW; s++) {
    unsigned long tick_start = millis();

    float t, h, l;
    read_sample(t, h, l);

    size_t idx = s * FEATURES_PER_SAMPLE;
    feature_buffer[idx + 0] = t;
    feature_buffer[idx + 1] = h;
    feature_buffer[idx + 2] = l;

    latest_temp = t;
    latest_hum  = h;
    latest_lux  = l;

    unsigned long elapsed = millis() - tick_start;
    if (elapsed < SAMPLE_INTERVAL_MS) {
      delay(SAMPLE_INTERVAL_MS - elapsed);
    }
  }

  signal_t signal;
  signal.total_length = TOTAL_FEATURE_COUNT;
  signal.get_data = &raw_feature_get_data;

  ei_impulse_result_t result = { 0 };
  EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);
  if (err != EI_IMPULSE_OK) {
    Serial.printf("run_classifier failed (%d)\n", err);
    return;
  }

  const char* best_label = "UNKNOWN";
  float best_score = 0.0f;
  for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    if (result.classification[i].value > best_score) {
      best_score = result.classification[i].value;
      best_label = result.classification[i].label;
    }
  }

  send_telemetry(latest_temp, latest_hum, latest_lux, best_label, best_score);
}
