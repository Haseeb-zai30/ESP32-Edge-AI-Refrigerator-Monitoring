# ESP32 Edge AI Refrigerator Monitoring System

### On-Device Anomaly Detection Using TinyML and IoT

An embedded Edge AI project that monitors refrigerator environmental conditions using an ESP32, DHT22 temperature and humidity sensor, and an LDR light sensor. A lightweight machine learning model developed with Edge Impulse performs local anomaly classification, while Wi-Fi enables telemetry transmission to a web dashboard.

## Overview

Traditional refrigerator monitoring systems often rely on fixed thresholds and individual sensor readings. This project explores a more intelligent approach by combining multiple environmental signals and applying machine learning directly on the microcontroller.

The ESP32 collects temperature, humidity, and illumination measurements, processes the sensor data, and runs a deployed TinyML model locally to classify environmental conditions as **NORMAL** or **ANOMALY**.

The resulting sensor readings and classification are structured as JSON telemetry and transmitted over Wi-Fi for visualization.

## System Architecture

```text
       DHT22 Sensor       LDR Sensor
       (Temp/Humidity)    (Light)
             |                |
             +-------+--------+
                     |
                   ESP32
                     |
              Data Acquisition
                     |
                Preprocessing
                     |
             Edge Impulse Model
                     |
             Local TinyML Inference
                     |
              NORMAL / ANOMALY
                     |
                JSON Telemetry
                     |
                  Wi-Fi
                     |
               Web Dashboard
```

## Hardware Components

| Component | Purpose |
|---|---|
| ESP32 | Main processing and Wi-Fi communication |
| DHT22 | Temperature and humidity measurement |
| LDR | Illumination sensing |
| Resistor | LDR voltage-divider circuit |
| Breadboard and jumper wires | Prototyping and connections |

## Hardware Connections

| Component | ESP32 Pin | Interface |
|---|---|---|
| DHT22 Data | GPIO 15 | Digital GPIO |
| LDR Analog Output | GPIO 34 | ADC |
| Wi-Fi | Built-in | Wireless |
| Power | 3.3V / 5V as appropriate | Power |
| Ground | GND | Common ground |

## Firmware Workflow

1. Initialize ESP32 peripherals.
2. Initialize the DHT22 and LDR interfaces.
3. Establish Wi-Fi connectivity.
4. Acquire temperature, humidity, and illumination readings.
5. Validate and prepare sensor data.
6. Execute the deployed TinyML model.
7. Obtain the classification result.
8. Construct the JSON telemetry payload.
9. Transmit telemetry to the monitoring application.
10. Repeat the process continuously.

## Machine Learning Pipeline

The machine learning workflow uses Edge Impulse:

- Sensor dataset collection and organization.
- Signal preprocessing.
- Feature extraction.
- Model training.
- Model evaluation.
- Embedded model deployment.
- Local inference on ESP32.

The model uses combined sensor patterns rather than relying on a single manually defined temperature or light threshold.

## Example JSON Telemetry

```json
{
  "temp": 3.4,
  "light": 4048,
  "status": "NORMAL",
  "confidence": 0.9810
}
```

*Illustrative example only, not a final experimental measurement.*

## Technologies Used

- **Programming:** Embedded C++
- **Microcontroller:** ESP32
- **Sensors:** DHT22, LDR
- **Machine Learning:** Edge Impulse, TinyML
- **Connectivity:** Wi-Fi
- **Data Format:** JSON
- **Simulation:** Wokwi
- **Visualization:** Web Dashboard

## Testing and Evaluation

The prototype was evaluated through staged testing:

- Sensor functionality and data acquisition.
- ESP32 firmware operation.
- Machine learning model evaluation.
- Embedded inference integration.
- Wi-Fi communication.
- JSON telemetry generation.
- Dashboard monitoring.
- End-to-end system operation.

The report records successful functional testing in simulation.

### Model Evaluation

The report records the following results on its test dataset:

| Metric | Reported Result |
|---|---:|
| Accuracy | 100% |
| Precision | 1.00 |
| Recall | 1.00 |
| F1-score | 1.00 |
| Model inference time | 1 ms (int8) |
| Flash usage | 14.7 KB |
| RAM usage | 1.4 KB |

**Important evaluation limitation:** The dataset contained only four simulated recordings: one normal and one anomaly recording for training, and one of each for testing. These perfect test scores demonstrate that the pipeline operated on the available examples; they do not establish real-world accuracy or generalization.

## Key Design Decisions

- On-device inference reduces dependence on cloud connectivity for classification.
- Sensor fusion provides more environmental context than individual threshold checks.
- JSON provides a structured interface between embedded firmware and the dashboard.
- Wi-Fi is used for telemetry and monitoring, while machine learning inference takes place locally.

## Current Limitations

- Limited sensor coverage.
- Small, simulation-generated dataset.
- No extensive physical refrigerator deployment validation.
- Anomaly classification does not identify the exact physical cause.
- Performance under real-world environmental conditions remains to be evaluated.

## Future Improvements

- Deploy and validate the system inside a physical refrigerator.
- Collect larger and more diverse sensor datasets.
- Introduce multiclass anomaly detection.
- Add secure IoT communication.
- Implement alerts and notifications.
- Explore energy consumption monitoring.
- Add OTA firmware updates.
- Investigate low-power embedded operation.

## Project Significance

This project demonstrates the integration of embedded firmware, sensor interfacing, TinyML inference, and IoT communication on a resource-constrained microcontroller.

It explores how intelligent monitoring can be performed locally at the edge rather than depending entirely on cloud-based processing.

## Author

**Muhammad Haseeb**

Computer Systems Engineering | UET Peshawar

- GitHub: https://github.com/Haseeb-zai30
- Portfolio: https://haseeb-zai30.github.io/portfolio

---

*Developed as an Edge AI and embedded IoT prototype.*
