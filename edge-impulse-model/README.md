# Edge Impulse Model – Refrigerator Monitoring

## Overview

This directory documents the TinyML model developed using Edge Impulse for the ESP32 Edge AI Refrigerator Monitoring System.

The model performs on-device classification of refrigerator environmental conditions into two categories:

- `NORMAL`
- `ANOMALY`

It uses temperature, humidity, and illumination measurements collected by the ESP32.

## Model Configuration

| Parameter | Configuration |
|---|---|
| Platform | Edge Impulse |
| Project | Refrigerator ML |
| Project ID | 1093590 |
| Deployment version | 5 |
| Library version | 1.0.5 |
| Processing block | Flatten |
| Learning block | Neural Network Classifier |
| Inference engine | TensorFlow Lite |
| Quantization | INT8 |
| Sampling frequency | 1 Hz |
| Window size | 2 seconds |
| Window increase | 1 second |
| Input features | 3 |
| Output classes | NORMAL, ANOMALY |

## Input Features

The model uses three environmental features in the following order:

| Feature | Unit | Source |
|---|---|---|
| Temperature | °C | DHT22 / simulation |
| Humidity | % | DHT22 / simulation |
| Illumination | lux | LDR / simulation |

Each inference window contains two consecutive sensor samples.

Each sample contains three features, resulting in six input values per inference.

## Model Processing Pipeline

1. Sensor data acquisition.
2. Flatten feature processing.
3. Feature standardization.
4. INT8 neural network inference.
5. Classification into NORMAL or ANOMALY.

## Deployment

The model was exported as an Edge Impulse Arduino library for ESP32 deployment.

The exported package includes:

- Generated model implementation.
- Model metadata and parameters.
- Edge Impulse inference SDK.
- Signal processing components.
- TensorFlow Lite model implementation.
- ESP32 inference example.

The application firmware integrates this library through the Edge Impulse classifier interface:

```cpp
run_classifier(&signal, &result, false);
```

## Integration with ESP32 Firmware

The customized firmware is located in:

`firmware/refrigerator_inference/`

It performs the following operations:

- Acquires environmental sensor readings.
- Prepares the six model input features.
- Executes local inference.
- Extracts classification scores.
- Reports the predicted environmental status.

## Repository Contents

```text
edge-impulse-model/
└── README.md
```

The exported model package is maintained separately from this documentation.

## Important Notes

- The model is a two-class classifier, not a dedicated anomaly-detection algorithm.
- Its output depends on the quality and distribution of the training dataset.
- Simulation-based evaluation does not establish real-world refrigerator performance.
- The model should be validated using additional real-world sensor recordings.

## Model Licensing

The exported Edge Impulse package contains licensing and subscription-related notices.

Check the applicable Edge Impulse subscription and deployment terms before redistributing the generated model or SDK publicly.

---

**Project:** ESP32 Edge AI Refrigerator Monitoring System

**Author:** Muhammad Haseeb

**GitHub:** https://github.com/Haseeb-zai30
