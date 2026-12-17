# Dataset – Refrigerator Environmental Monitoring

## Overview

This directory documents the dataset generation and preparation process for the ESP32 Edge AI Refrigerator Monitoring System.

The dataset consists of environmental sensor measurements used to train and evaluate a TinyML classification model developed with Edge Impulse.

Three environmental parameters are considered:

- Temperature (°C)
- Humidity (%)
- Illumination (lux)

## Data Collection Method

The initial dataset was generated using an ESP32 simulation in Wokwi.

Three potentiometers were used to simulate environmental sensors:

| Input | ESP32 GPIO | Simulated Parameter | Measurement Range |
|---|---|---|---|
| Potentiometer 1 | GPIO 34 | Temperature | 20–50 °C |
| Potentiometer 2 | GPIO 35 | Humidity | 20–90% |
| Potentiometer 3 | GPIO 32 | Illumination | 0–5000 lux |

The ESP32 reads the analog input values using its ADC and scales them into corresponding environmental measurements.

## Data Acquisition

The simulation firmware performs the following operations:

1. Reads ADC values from three potentiometers.
2. Converts raw ADC readings into environmental measurements.
3. Formats the readings into temperature, humidity, and illumination features.
4. Outputs sensor snapshots through the Serial Monitor.
5. Uses the generated readings for dataset collection.

The original simulation uses a two-second sampling interval.

## Dataset Features

| Feature | Description | Unit |
|---|---|---|
| Temperature | Simulated refrigerator temperature | °C |
| Humidity | Simulated relative humidity | % |
| Illumination | Simulated light intensity | lux |
| Label | Environmental classification | NORMAL / ANOMALY |

## Classification Labels

The Edge Impulse classification model uses two classes:

- **NORMAL:** Environmental patterns associated with normal operating conditions.
- **ANOMALY:** Environmental patterns associated with abnormal conditions.

Labels were used to organize the collected examples for supervised model training.

Note that the initial ESP32 simulator's threshold-based messages were only simulation feedback. They should not be treated as the trained model's predictions or as the sole source of dataset labels.

## Data Processing and Model Input

The dataset was prepared for Edge Impulse using three input features in a fixed order:

```text
temperature, humidity, illumination
```

The exported model uses:

- Sampling frequency: 1 Hz
- Window size: 2 seconds
- Window increase: 1 second
- Processing block: Flatten
- Learning block: Neural network classification

Each inference window contains two consecutive samples, with three features per sample.

## Dataset Limitations

The original project used simulated environmental measurements rather than measurements collected during long-term operation inside a physical refrigerator.

Important limitations include:

- Potentiometers approximate sensor values rather than measuring actual environmental conditions.
- Simulated readings may not represent realistic temperature, humidity, and illumination relationships.
- Dataset size and class diversity are limited.
- Model performance requires further validation using physical sensor measurements.

## Future Improvements

- Collect real measurements using DHT22 and LDR sensors.
- Expand the dataset with more diverse environmental conditions.
- Improve class balance and sample diversity.
- Validate labels against actual refrigerator operating conditions.
- Separate training, validation, and testing datasets.
- Evaluate model generalization on unseen physical measurements.

## Related Project Components

- **Simulation firmware:** `firmware/sensor_simulator/`
- **TinyML model:** `edge-impulse-model/`
- **ESP32 inference firmware:** `firmware/refrigerator_inference/`

---

**Project:** ESP32 Edge AI Refrigerator Monitoring System

**Developer:** Muhammad Haseeb

**GitHub:** https://github.com/Haseeb-zai30
