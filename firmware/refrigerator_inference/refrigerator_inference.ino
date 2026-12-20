/*
 * ESP32 Edge AI Refrigerator Monitoring - On-Device Inference Firmware
 * --------------------------------------------------------------------
 * Samples a DHT22 (temperature, humidity) and a photoresistor module
 * (illumination) once per second, feeds a sliding 2-sample window to the
 * Edge Impulse classifier running on the ESP32, and publishes the result as
 * JSON over HTTP (GET /data) and on the serial port (TELEMETRY_JSON: lines).
 *
 * Model facts this sketch is written against (verified from the exported
 * library "refrigirator_ML_inferencing" 1.0.5, deploy version 5, and
 * re-checked with static_asserts below):
 *   - 3 axes per sample, in this exact order:
 *       temperature (C), humidity (%), illumination (raw ADC counts 0..4095)
 *   - 2 samples per window at 1 Hz (1000 ms interval) -> 6 input values,
 *     interleaved:  [T0, H0, L0, T1, H1, L1]
 *   - Flatten DSP block -> 21 features -> int8 neural network
 *   - Output labels, in model order: index 0 = "ANOMALY", index 1 = "NORMAL"
 *   - Minimum confidence set in Edge Impulse: 0.6 (EI_CLASSIFIER_THRESHOLD)
 *
 * Statuses published:
 *   NORMAL / ANOMALY  winning class with score >= threshold
 *   UNCERTAIN         winning score below the model threshold
 *   WARMUP            fewer than 2 consecutive valid samples collected so far
 *   SENSOR_ERROR      the DHT22 read failed this second; no inference is run
 *
 * Failed sensor reads are never replaced with made-up values and never reach
 * the model. After a failure the window is discarded and inference resumes
 * once two consecutive valid samples are available again.
 *
 * Libraries: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor",
 * and the exported Edge Impulse Arduino library (install the .zip via
 * Sketch > Include Library > Add .ZIP Library).
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <refrigirator_ML_inferencing.h>   // spelling comes from the Edge Impulse project name

// ------------------------------- Wi-Fi --------------------------------------
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID     "Wokwi-GUEST"        // Wokwi simulator network
#define WIFI_PASSWORD ""
#define WIFI_CHANNEL  6                    // Wokwi connects faster when told the channel
#endif

// ------------------------------ Hardware ------------------------------------
constexpr uint8_t  DHT_PIN     = 15;
constexpr uint8_t  LDR_PIN     = 34;
#define            DHT_TYPE      DHT22
constexpr uint32_t SERIAL_BAUD = 115200;

constexpr float TEMP_MIN_C   = -40.0f, TEMP_MAX_C   =  80.0f;   // DHT22 datasheet range
constexpr float HUMIDITY_MIN =   0.0f, HUMIDITY_MAX = 100.0f;
constexpr int   ADC_MAX      = 4095;

// --------------------- Model <-> firmware consistency checks ----------------
constexpr size_t AXES = 3;
static_assert(EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME == AXES,
              "Model must have 3 axes: temperature, humidity, illumination.");
static_assert(EI_CLASSIFIER_RAW_SAMPLE_COUNT >= 2,
              "Window must hold at least 2 samples.");
static_assert(EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE == EI_CLASSIFIER_RAW_SAMPLE_COUNT * AXES,
              "Input size mismatch.");
static_assert(EI_CLASSIFIER_INTERVAL_MS == 1000,
              "Model was trained at 1 Hz; sampling interval must be 1000 ms.");
static_assert(EI_CLASSIFIER_LABEL_COUNT == 2,
              "Expected exactly two classes: ANOMALY and NORMAL.");

constexpr uint32_t SAMPLE_INTERVAL_MS = EI_CLASSIFIER_INTERVAL_MS;
constexpr uint32_t WIFI_RETRY_MS      = 10000;

// -------------------------------- State -------------------------------------
DHT       dht(DHT_PIN, DHT_TYPE);
WebServer server(80);

static float  window[EI_CLASSIFIER_RAW_SAMPLE_COUNT][AXES];   // oldest sample first
static size_t windowFill = 0;                                  // valid samples currently held
static float  features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];    // flattened window for the model

struct Telemetry {
  uint32_t    seq;
  bool        sensorsValid;
  float       temp, humidity;
  int         light;               // raw ADC counts
  const char *status;
  float       confidence;          // score of the winning class
  float       pNormal, pAnomaly;
  int         dspMs, nnMs;
};
static Telemetry latest = {0, false, NAN, NAN, 0, "WARMUP", 0.0f, 0.0f, 0.0f, 0, 0};

static uint32_t nextTickMs   = 0;
static uint32_t lastWifiTry  = 0;
static bool     wifiWasUp    = false;
static bool     serverBegun  = false;

// ------------------------------ Sensing -------------------------------------
static bool dhtReadingIsValid(float t, float h) {
  if (isnan(t) || isnan(h)) return false;
  if (t < TEMP_MIN_C   || t > TEMP_MAX_C)   return false;
  if (h < HUMIDITY_MIN || h > HUMIDITY_MAX) return false;
  return true;
}

// Append a sample; when the window is full the oldest sample is dropped
// (sliding window, 1 s step - same as the "window increase" used in training).
static void pushSample(float t, float h, float l) {
  if (windowFill == EI_CLASSIFIER_RAW_SAMPLE_COUNT) {
    for (size_t i = 1; i < EI_CLASSIFIER_RAW_SAMPLE_COUNT; i++) {
      memcpy(window[i - 1], window[i], sizeof(window[0]));
    }
    windowFill = EI_CLASSIFIER_RAW_SAMPLE_COUNT - 1;
  }
  window[windowFill][0] = t;
  window[windowFill][1] = h;
  window[windowFill][2] = l;
  windowFill++;
}

// ----------------------------- Inference ------------------------------------
// Returns true if the classifier ran. Fills score/label fields of `out`.
static bool classifyWindow(Telemetry &out) {
  // Interleave samples in model order: T0,H0,L0,T1,H1,L1
  for (size_t s = 0; s < EI_CLASSIFIER_RAW_SAMPLE_COUNT; s++) {
    for (size_t a = 0; a < AXES; a++) {
      features[s * AXES + a] = window[s][a];
    }
  }

  signal_t signal;
  int err = numpy::signal_from_buffer(features, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
  if (err != 0) {
    Serial.printf("ERROR: signal_from_buffer failed (%d)\n", err);
    return false;
  }

  ei_impulse_result_t result = {0};
  EI_IMPULSE_ERROR ierr = run_classifier(&signal, &result, false);
  if (ierr != EI_IMPULSE_OK) {
    Serial.printf("ERROR: run_classifier failed (%d)\n", (int)ierr);
    return false;
  }

  // Look scores up BY LABEL NAME. The exported order is {ANOMALY, NORMAL};
  // never assume index 1 means "anomaly".
  float pNormal = 0.0f, pAnomaly = 0.0f;
  for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    if (strcmp(result.classification[i].label, "NORMAL") == 0)       pNormal  = result.classification[i].value;
    else if (strcmp(result.classification[i].label, "ANOMALY") == 0) pAnomaly = result.classification[i].value;
  }

  out.pNormal    = pNormal;
  out.pAnomaly   = pAnomaly;
  out.confidence = (pAnomaly > pNormal) ? pAnomaly : pNormal;
  out.status     = (out.confidence < EI_CLASSIFIER_THRESHOLD) ? "UNCERTAIN"
                 : (pAnomaly > pNormal ? "ANOMALY" : "NORMAL");
  out.dspMs = result.timing.dsp;
  out.nnMs  = result.timing.classification;
  return true;
}

// ------------------------------ Telemetry -----------------------------------
// Builds the JSON payload. Fields: temp, humidity, light (raw ADC), status,
// confidence, plus dsp_ms / nn_ms / seq. Invalid values are sent as null.
static size_t buildJson(char *buf, size_t n, const Telemetry &t) {
  char tempStr[16], humStr[16], lightStr[16];
  if (t.sensorsValid) {
    snprintf(tempStr,  sizeof tempStr,  "%.1f", t.temp);
    snprintf(humStr,   sizeof humStr,   "%.1f", t.humidity);
    snprintf(lightStr, sizeof lightStr, "%d",   t.light);
  } else {
    strcpy(tempStr, "null"); strcpy(humStr, "null"); strcpy(lightStr, "null");
  }
  return snprintf(buf, n,
      "{\"temp\":%s,\"humidity\":%s,\"light\":%s,\"status\":\"%s\",\"confidence\":%.4f,"
      "\"dsp_ms\":%d,\"nn_ms\":%d,\"seq\":%lu}",
      tempStr, humStr, lightStr, t.status, t.confidence, t.dspMs, t.nnMs, (unsigned long)t.seq);
}

static void handleData() {
  char json[224];
  buildJson(json, sizeof json, latest);
  server.sendHeader("Access-Control-Allow-Origin", "*");   // lets a standalone dashboard page read it
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

static void handleRoot() {
  server.send(200, "text/plain", "ESP32 Edge AI Refrigerator Monitor - JSON at /data\n");
}

static void publishSerial(const Telemetry &t) {
  Serial.printf("[%lu] ", (unsigned long)t.seq);
  if (t.sensorsValid) {
    Serial.printf("T=%.1fC H=%.1f%% L=%d -> ", t.temp, t.humidity, t.light);
  } else {
    Serial.print("sensor read failed -> ");
  }
  Serial.printf("%s (conf %.4f | NORMAL %.4f ANOMALY %.4f | DSP %d ms, NN %d ms)\n",
                t.status, t.confidence, t.pNormal, t.pAnomaly, t.dspMs, t.nnMs);

  char json[224];
  buildJson(json, sizeof json, t);
  Serial.print("TELEMETRY_JSON:");
  Serial.println(json);
}

// ------------------------------- Wi-Fi --------------------------------------
// Wi-Fi is only for telemetry. It never blocks sensing or inference.
static void serviceWifi() {
  const bool up = (WiFi.status() == WL_CONNECTED);
  if (up && !wifiWasUp) {
    Serial.println("WiFi connected!");
    Serial.printf("ESP32 IP Address: http://%s\n", WiFi.localIP().toString().c_str());
    if (!serverBegun) { server.begin(); serverBegun = true; }
  } else if (!up && wifiWasUp) {
    Serial.println("WiFi connection lost; inference continues locally.");
  }
  wifiWasUp = up;

  if (!up && (millis() - lastWifiTry) >= WIFI_RETRY_MS) {
    lastWifiTry = millis();
    WiFi.reconnect();
  }
}

// ------------------------------ One 1 Hz tick -------------------------------
static void sampleAndInfer() {
  latest.seq++;

  const float h = dht.readHumidity();
  const float t = dht.readTemperature();
  const int   l = analogRead(LDR_PIN);               // raw ADC counts, 0..4095

  const bool ok = dhtReadingIsValid(t, h) && l >= 0 && l <= ADC_MAX;
  latest.sensorsValid = ok;

  if (!ok) {
    windowFill = 0;                                  // discard: window must be consecutive valid samples
    latest.status = "SENSOR_ERROR";
    latest.confidence = latest.pNormal = latest.pAnomaly = 0.0f;
    latest.dspMs = latest.nnMs = 0;
    publishSerial(latest);
    return;
  }

  latest.temp = t; latest.humidity = h; latest.light = l;
  pushSample(t, h, (float)l);

  if (windowFill < EI_CLASSIFIER_RAW_SAMPLE_COUNT) {
    latest.status = "WARMUP";
    latest.confidence = latest.pNormal = latest.pAnomaly = 0.0f;
    latest.dspMs = latest.nnMs = 0;
  } else if (!classifyWindow(latest)) {
    latest.status = "SENSOR_ERROR";                  // should not happen; surfaced rather than hidden
  }
  publishSerial(latest);
}

// ------------------------------ Arduino API ---------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(500);
  analogReadResolution(12);
  pinMode(LDR_PIN, INPUT);
  dht.begin();
  run_classifier_init();

  Serial.println();
  Serial.println("ESP32 Edge AI Refrigerator Monitor");
  Serial.printf("Model input : %s\n", EI_CLASSIFIER_FUSION_AXES_STRING);
  Serial.printf("Window      : %d samples x %d axes @ %d Hz\n",
                (int)EI_CLASSIFIER_RAW_SAMPLE_COUNT, (int)EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME,
                (int)EI_CLASSIFIER_FREQUENCY);
  Serial.printf("Confidence threshold: %.2f\n", (double)EI_CLASSIFIER_THRESHOLD);
  Serial.print("Connecting to Wi-Fi");
  Serial.println();

  server.on("/data", HTTP_GET, handleData);
  server.on("/",     HTTP_GET, handleRoot);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
  lastWifiTry = millis();

  nextTickMs = millis() + SAMPLE_INTERVAL_MS;
}

void loop() {
  serviceWifi();
  if (serverBegun) server.handleClient();

  const uint32_t now = millis();
  if ((int32_t)(now - nextTickMs) >= 0) {
    nextTickMs += SAMPLE_INTERVAL_MS;                          // fixed cadence, no drift
    if ((int32_t)(now - nextTickMs) >= 0) nextTickMs = now + SAMPLE_INTERVAL_MS;   // resync if blocked
    sampleAndInfer();
  }
  delay(2);
}
