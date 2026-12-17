/*
 * ESP32 Edge AI Refrigerator Monitoring - Inference Firmware
 *
 * Reads three analog channels (potentiometers in the Wokwi simulator),
 * converts them to the same feature ranges used by the dataset simulator,
 * collects the two samples required by the exported Edge Impulse impulse,
 * and runs on-device classification.
 *
 * Model input order (must match Edge Impulse training):
 *   1. temperature (C)
 *   2. humidity (%)
 *   3. illumination (lux)
 *
 * Wokwi / ESP32 pin mapping:
 *   GPIO 34 - temperature potentiometer
 *   GPIO 35 - humidity potentiometer
 *   GPIO 32 - illumination potentiometer
 *
 * Sampling configuration is taken from the exported model metadata:
 *   EI_CLASSIFIER_RAW_SAMPLE_COUNT        = 2
 *   EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME   = 3
 *   EI_CLASSIFIER_INTERVAL_MS             = 1000
 *
 * Install the exported Edge Impulse Arduino library before compiling.
 * The generated model/library is subject to the license in its package.
 */

#include <Arduino.h>
#include <refrigirator_ML_inferencing.h>

// --------------------------- Hardware configuration -----------------------
constexpr uint8_t TEMP_PIN  = 34;
constexpr uint8_t HUM_PIN   = 35;
constexpr uint8_t LIGHT_PIN = 32;

constexpr uint32_t SERIAL_BAUD = 115200;

// These ranges match the original Wokwi dataset-generation sketch.

// The exported impulse expects 3 features per sample and 2 samples per window.
static_assert(EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME == 3,
              "This firmware expects temperature, humidity and illumination.");
static_assert(EI_CLASSIFIER_RAW_SAMPLE_COUNT == 2,
              "Update the sampling loop if the exported model window changes.");
static_assert(EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE == 6,
              "Expected six raw values: two samples x three features.");

struct SensorReading {
    float temperatureC;
    float humidityPct;
    float illuminationLux;
};

// --------------------------- Sensor acquisition ---------------------------
float scaleAdcToRange(int raw, long minValue, long maxValue) {
    // Match the original dataset sketch, which used Arduino map().
    // map() uses integer arithmetic, so the resulting features are integer-valued.
    return static_cast<float>(map(raw, 0, 4095, minValue, maxValue));
}

SensorReading readSensors() {
    const int rawTemp  = analogRead(TEMP_PIN);
    const int rawHum   = analogRead(HUM_PIN);
    const int rawLight = analogRead(LIGHT_PIN);

    SensorReading reading;
    reading.temperatureC = scaleAdcToRange(rawTemp, 20, 50);
    reading.humidityPct = scaleAdcToRange(rawHum, 20, 90);
    reading.illuminationLux = scaleAdcToRange(rawLight, 0, 5000);
    return reading;
}

void printReading(const SensorReading &reading, uint8_t sampleNumber) {
    Serial.printf(
        "Sample %u | Temperature: %.2f C | Humidity: %.2f %% | Illumination: %.2f lux\n",
        sampleNumber,
        reading.temperatureC,
        reading.humidityPct,
        reading.illuminationLux
    );
}

// --------------------------- Edge Impulse inference -----------------------
void runRefrigeratorInference() {
    // Edge Impulse expects interleaved values in the exact feature order
    // declared in EI_CLASSIFIER_FUSION_AXES_STRING.
    float features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE] = {0.0f};

    Serial.println();
    Serial.println("Collecting sensor window...");

    for (size_t sample = 0; sample < EI_CLASSIFIER_RAW_SAMPLE_COUNT; ++sample) {
        const SensorReading reading = readSensors();
        const size_t offset = sample * EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME;

        features[offset]     = reading.temperatureC;
        features[offset + 1] = reading.humidityPct;
        features[offset + 2] = reading.illuminationLux;

        printReading(reading, static_cast<uint8_t>(sample + 1));

        // The model was trained with a 1 Hz sampling interval.
        // Wait between sample frames, but not after the final sample.
        if (sample + 1 < EI_CLASSIFIER_RAW_SAMPLE_COUNT) {
            delay(EI_CLASSIFIER_INTERVAL_MS);
        }
    }

    signal_t signal;
    const int signalError = numpy::signal_from_buffer(
        features,
        EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE,
        &signal
    );

    if (signalError != 0) {
        Serial.printf("ERROR: Could not create inference signal (code %d).\n", signalError);
        return;
    }

    ei_impulse_result_t result = {0};
    const EI_IMPULSE_ERROR inferenceError = run_classifier(&signal, &result, false);

    if (inferenceError != EI_IMPULSE_OK) {
        Serial.printf("ERROR: run_classifier failed (code %d).\n", inferenceError);
        return;
    }

    // Find the class with the highest model score.
    size_t bestIndex = 0;
    for (size_t i = 1; i < EI_CLASSIFIER_LABEL_COUNT; ++i) {
        if (result.classification[i].value > result.classification[bestIndex].value) {
            bestIndex = i;
        }
    }

    const char *predictedLabel = result.classification[bestIndex].label;
    const float confidence = result.classification[bestIndex].value;
    const bool confident = confidence >= EI_CLASSIFIER_THRESHOLD;

    Serial.println();
    Serial.println("========== EDGE AI RESULT ==========");
    for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; ++i) {
        Serial.printf("%-12s : %.5f\n",
                      result.classification[i].label,
                      result.classification[i].value);
    }

    if (confident) {
        Serial.printf("Status       : %s\n", predictedLabel);
    } else {
        Serial.println("Status       : UNCERTAIN (below model threshold)");
    }

    Serial.printf("Confidence   : %.5f\n", confidence);
    Serial.printf("DSP time     : %d ms\n", result.timing.dsp);
    Serial.printf("Classify time: %d ms\n", result.timing.classification);
    Serial.println("====================================");

    // Machine-readable output for later dashboard/serial integration.
    Serial.print("TELEMETRY_JSON:{\"prediction\":\"");
    Serial.print(confident ? predictedLabel : "UNCERTAIN");
    Serial.print("\",\"confidence\":");
    Serial.print(confidence, 5);
    Serial.print(",\"temperature_c\":");
    Serial.print(features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 3], 2);
    Serial.print(",\"humidity_pct\":");
    Serial.print(features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 2], 2);
    Serial.print(",\"illumination_lux\":");
    Serial.print(features[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE - 1], 2);
    Serial.println("}");
}

// --------------------------- Arduino entry points -------------------------
void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(1000);

    analogReadResolution(12);
    pinMode(TEMP_PIN, INPUT);
    pinMode(HUM_PIN, INPUT);
    pinMode(LIGHT_PIN, INPUT);

    Serial.println();
    Serial.println("ESP32 Edge AI Refrigerator Monitor");
    Serial.println("-----------------------------------");
    Serial.println("Sensor inputs: GPIO 34 / 35 / 32");
    Serial.printf("Model sampling: %d samples at %d ms interval\n",
                  EI_CLASSIFIER_RAW_SAMPLE_COUNT,
                  EI_CLASSIFIER_INTERVAL_MS);
    Serial.printf("Expected features: %s\n", EI_CLASSIFIER_FUSION_AXES_STRING);
    Serial.println("Model labels: ANOMALY / NORMAL");
    Serial.println("Starting inference...");
}

void loop() {
    runRefrigeratorInference();

    // Small pause between inference windows; sampling within each window
    // remains at the model's configured 1 Hz interval.
    delay(500);
}
