# Hardware connections

## Pin map (matches `wokwi/diagram.json`)

| Component | Signal | ESP32 pin | Notes |
|---|---|---|---|
| DHT22 | Data (SDA) | GPIO 15 | Digital |
| DHT22 | VCC | 3.3 V (recommended on hardware) | Wokwi diagram uses 5 V |
| DHT22 | GND | GND | |
| Photoresistor (LDR) module | AO (analog out) | GPIO 34 | ADC1 channel 6, input-only |
| Photoresistor (LDR) module | VCC | **3.3 V on real hardware** | Wokwi diagram uses 5 V, see below |
| Photoresistor (LDR) module | GND | GND | |

```text
                  ESP32 DevKit
   DHT22          +----------+         LDR module
   VCC  --------- | 3V3      |  ------- VCC
   SDA  --------- | GPIO 15  |
   GND  --------- | GND      |  ------- GND
                  | GPIO 34  | <------- AO
                  +----------+
```

## Points to check before building real hardware

1. **LDR module supply voltage.** The Wokwi diagram powers the LDR module (and the DHT22) from the 5 V pin.
   A module powered from 5 V can drive its analog output above 3.3 V, and the ESP32 ADC pins are not
   5 V tolerant. On real hardware power the module from **3.3 V**. This changes the ADC counts you read, so
   record new data and retrain rather than reusing thresholds from the simulation.
2. **DHT22 pull-up.** A bare 4-pin DHT22 needs about 10 kOhm between data and VCC. 3-pin breakout boards
   normally include it.
3. **DHT22 sampling rate.** The sensor can produce a new measurement only every 2 seconds. The Adafruit
   library returns its cached value if you read sooner, so at the model's 1 Hz rate, temperature and
   humidity repeat on every second sample on real hardware (the ADC value is still fresh each second).
   The model was trained on 1 Hz simulation data; validate it on real recordings.
4. **ADC pin choice.** GPIO 34 is on ADC1, which keeps working while Wi-Fi is active (ADC2 pins do not).
5. **GPIO 15 is a strapping pin.** A DHT22 data line with a pull-up is fine; do not hold it low at reset.
6. **Raw counts are not lux.** The ESP32 ADC is non-linear and an LDR's response depends on the module's
   resistor; the firmware and the model use raw counts (0-4095). The Edge Impulse axis label "lux" is just a name.

## Components

| Component | Purpose |
|---|---|
| ESP32 DevKit (DevKit C v4 in Wokwi) | MCU, Wi-Fi, inference |
| DHT22 / AM2302 | Temperature and humidity |
| LDR module with analog output | Illumination |
| Breadboard, jumper wires, USB cable | Prototyping and programming |
