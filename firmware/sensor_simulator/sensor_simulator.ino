
/*
 * ESP32 Refrigerator Sensor Simulator
 * Wokwi - Dataset Generation
 *
 * Inputs:
 * GPIO 34 - Temperature potentiometer
 * GPIO 35 - Humidity potentiometer
 * GPIO 32 - Illumination potentiometer
 */

const int tempPin = 34;
const int humPin = 35;
const int lightPin = 32;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // CSV header
  Serial.println("temperature,humidity,illumination");

  Serial.println("# Refrigerator Sensor Simulator Initialized");
}

void loop() {
  // Read ESP32 ADC values
  int rawTemp = analogRead(tempPin);
  int rawHum = analogRead(humPin);
  int rawLight = analogRead(lightPin);

  // Floating-point scaling
  float temperature =
      20.0f + (rawTemp / 4095.0f) * 30.0f;

  float humidity =
      20.0f + (rawHum / 4095.0f) * 70.0f;

  float illumination =
      (rawLight / 4095.0f) * 5000.0f;

  // CSV output
  Serial.print(temperature, 2);
  Serial.print(",");

  Serial.print(humidity, 2);
  Serial.print(",");

  Serial.println(illumination, 2);

  delay(1000);
}
