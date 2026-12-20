/*
 * ESP32 Edge AI Refrigerator Monitoring - Sensor Data Collection
 * --------------------------------------------------------------
 * Reads temperature and humidity from a DHT22 and illumination from a
 * photoresistor module, and prints one CSV row per second to the Serial
 * Monitor. The CSV is what gets uploaded to Edge Impulse (CSV Wizard).
 *
 * Wiring (same as the final Wokwi circuit, see wokwi/diagram.json):
 *   DHT22 data  -> GPIO 15
 *   LDR module AO -> GPIO 34   (ADC1, input-only pin)
 *
 * Required library (Arduino Library Manager):
 *   "DHT sensor library" by Adafruit (+ "Adafruit Unified Sensor")
 *
 * CSV format (header is printed once at start-up):
 *   timestamp,temperature,humidity,illumination
 *     timestamp    : sample index, one tick per second (0, 1, 2, ...)
 *     temperature  : degrees Celsius, 2 decimals
 *     humidity     : % relative humidity, 2 decimals
 *     illumination : RAW 12-bit ADC counts, 0..4095 (NOT lux)
 *
 * Invalid readings
 *   A failed DHT22 read is never replaced by a made-up value. The row is
 *   omitted and a comment line starting with '#' is printed instead. The
 *   timestamp keeps counting every second, so a missing row shows up as a
 *   jump in the timestamp column. Strip the '#' lines (and split the file at
 *   any jump) before uploading; tools/clean_serial_log.py does both.
 *
 * Sampling
 *   Ticks are scheduled against millis() so the interval does not drift with
 *   sensor read time. Note: the DHT22 itself can only produce a new
 *   measurement every 2 s. The Adafruit library returns its cached value for
 *   reads closer together than that, so on real hardware temperature and
 *   humidity repeat on every second row even though the ADC value is fresh.
 */

#include <Arduino.h>
#include <DHT.h>

// ----------------------------- Configuration -------------------------------
constexpr uint8_t  DHT_PIN            = 15;
constexpr uint8_t  LDR_PIN            = 34;
#define            DHT_TYPE             DHT22
constexpr uint32_t SERIAL_BAUD        = 115200;
constexpr uint32_t SAMPLE_INTERVAL_MS = 1000;   // 1 Hz, matches the Edge Impulse impulse

// Physical limits of the DHT22 (AM2302) datasheet; anything outside is a bad read.
constexpr float TEMP_MIN_C   = -40.0f;
constexpr float TEMP_MAX_C   =  80.0f;
constexpr float HUMIDITY_MIN =   0.0f;
constexpr float HUMIDITY_MAX = 100.0f;
constexpr int   ADC_MAX      = 4095;            // 12-bit

DHT dht(DHT_PIN, DHT_TYPE);

static uint32_t sampleIndex  = 0;   // increments on every tick, valid or not
static uint32_t nextSampleMs = 0;   // millis() time of the next tick

// ------------------------------- Helpers ------------------------------------
static bool dhtReadingIsValid(float t, float h) {
  if (isnan(t) || isnan(h)) return false;
  if (t < TEMP_MIN_C   || t > TEMP_MAX_C)   return false;
  if (h < HUMIDITY_MIN || h > HUMIDITY_MAX) return false;
  return true;
}

static void takeSample() {
  const float humidity    = dht.readHumidity();
  const float temperature = dht.readTemperature();   // Celsius
  const int   illumination = analogRead(LDR_PIN);    // raw ADC counts

  if (!dhtReadingIsValid(temperature, humidity)) {
    // Do NOT fabricate a value: report the problem and leave the row out.
    Serial.printf("# WARN sample %lu: DHT22 reading invalid (t=%.2f, h=%.2f), row omitted\n",
                  (unsigned long)sampleIndex, temperature, humidity);
    return;
  }
  if (illumination < 0 || illumination > ADC_MAX) {
    Serial.printf("# WARN sample %lu: ADC value %d out of range, row omitted\n",
                  (unsigned long)sampleIndex, illumination);
    return;
  }

  Serial.printf("%lu,%.2f,%.2f,%d\n",
                (unsigned long)sampleIndex, temperature, humidity, illumination);
}

// ------------------------------ Arduino API ---------------------------------
void setup() {
  Serial.begin(SERIAL_BAUD);
  analogReadResolution(12);          // make the 0..4095 range explicit
  pinMode(LDR_PIN, INPUT);
  dht.begin();

  Serial.println("timestamp,temperature,humidity,illumination");
  nextSampleMs = millis() + SAMPLE_INTERVAL_MS;   // first row one interval after the header
}

void loop() {
  const uint32_t now = millis();
  if ((int32_t)(now - nextSampleMs) < 0) {
    delay(1);                        // not time yet; yield to the RTOS
    return;
  }

  takeSample();
  sampleIndex++;

  nextSampleMs += SAMPLE_INTERVAL_MS;                // fixed cadence, no drift
  if ((int32_t)(now - nextSampleMs) >= 0) {          // badly late (e.g. blocked): resync
    Serial.printf("# WARN timing: fell behind, resyncing at sample %lu\n", (unsigned long)sampleIndex);
    nextSampleMs = now + SAMPLE_INTERVAL_MS;
  }
}
