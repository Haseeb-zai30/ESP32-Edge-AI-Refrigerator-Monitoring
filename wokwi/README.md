# Wokwi simulation

[Wokwi](https://wokwi.com) is used to simulate the ESP32, DHT22 and photoresistor module, so the
firmware can be developed and the dataset recorded without physical hardware.

## Circuit

`diagram.json` is the final circuit (ESP32 DevKit C v4 + DHT22 + photoresistor module):

| Part | Pin | ESP32 pin |
|---|---|---|
| DHT22 | SDA (data) | GPIO 15 |
| DHT22 | VCC / GND | 5V (shared with the LDR module VCC) / GND |
| Photoresistor module | AO (analog out) | GPIO 34 |
| Photoresistor module | VCC / GND | 5V / GND |

![Final Wokwi circuit and data-collection sketch](../images/wokwi-data-collection-circuit.png)

The DHT22 temperature and humidity are set with the sliders in the simulator (the diagram's default is
3.2 °C / 60 %). Illumination is changed with the photoresistor's light control; the firmware reports the
raw 12-bit ADC value (0-4095).

## Running the data-collection sketch

1. Create an ESP32 project in Wokwi, replace the project's `diagram.json` with the one in this folder.
2. Paste `firmware/sensor_data_collection/sensor_data_collection.ino` into `sketch.ino`.
3. In Wokwi's `libraries.txt` list the DHT library (`DHT sensor library`; the Adafruit Unified Sensor
   dependency is normally pulled in with it).
4. Start the simulation, move the sliders to create each scenario, copy the Serial Monitor output and
   clean it with `tools/clean_serial_log.py` (see `dataset/README.md`).

## Running the inference sketch

`firmware/refrigerator_inference/refrigerator_inference.ino` needs the exported Edge Impulse library
(`refrigirator_ML_inferencing`) in addition to the DHT library. Add the library's files to the Wokwi
project the same way you did for the report's simulation. The sketch uses the Wokwi network
(`Wokwi-GUEST`, no password) by default and prints the simulated IP address (the report shows
`10.10.0.2`) once connected.

## Things to know

* **Not verified in Wokwi.** These sketches were checked on a PC against the exported model with mocked
  Arduino/DHT/Wi-Fi libraries (`tests/host/`). They were not run inside Wokwi or on a physical ESP32 as
  part of this repository update; do a first run and compare the serial output with `docs/model-validation.md`.
* **Reaching the simulated ESP32 from a browser** (to use the dashboard's HTTP mode) needs Wokwi's IoT
  gateway feature; see Wokwi's documentation. The `TELEMETRY_JSON:` lines on the serial port carry the same
  data without any network.
* **Real hardware:** do not copy the 5 V supply of the LDR module to a real ESP32 without checking
  `docs/hardware-connections.md`.
