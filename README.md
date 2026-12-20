# ESP32 Edge AI Refrigerator Monitoring System

### On-device anomaly detection with TinyML and IoT

An ESP32 reads temperature and humidity (DHT22) and illumination (LDR module), classifies each 2-sample window
with an Edge Impulse neural network running **on the microcontroller**, and publishes the result as JSON over
Wi-Fi and serial to a web dashboard.

![Wokwi circuit and data-collection sketch](images/wokwi-data-collection-circuit.png)

## Overview

Fixed-threshold refrigerator monitors look at one number at a time. This project feeds temperature, humidity
and light together to a small neural network that labels each window `NORMAL` or `ANOMALY`; Wi-Fi is only used
for telemetry, so classification keeps working if the network drops.

It covers the whole TinyML workflow: sensor collection, dataset, Edge Impulse training, deployment, on-device
inference, JSON telemetry and a dashboard. It is a **simulation-based prototype**; see Limitations.

## System architecture

```text
 DHT22 (GPIO 15)     LDR module (GPIO 34)
        \                  /
         +------ ESP32 ----+     1 Hz sampling, validation
                   |
         2-sample sliding window  [T0,H0,L0,T1,H1,L1]
                   |
     Edge Impulse model (Flatten -> 21-20-10-2 NN, int8)
                   |
     NORMAL / ANOMALY / UNCERTAIN  (+ WARMUP, SENSOR_ERROR)
                   |
           JSON telemetry --> HTTP GET /data and serial lines
                   |
              Web dashboard
```

More detail: [`docs/system-architecture.md`](docs/system-architecture.md).

## Repository layout

```text
.
├── firmware/
│   ├── sensor_data_collection/     1 Hz CSV logger for building the dataset
│   ├── refrigerator_inference/     on-device inference + JSON telemetry
│   └── legacy/sensor_simulator/    first potentiometer prototype (history only)
├── edge-impulse-model/             verified model configuration and integration notes
├── dataset/                        dataset description, CSV format, how to collect more
├── dashboard/                      static web dashboard (+ tests)
├── docs/                           architecture, hardware connections, workflow, model validation
├── wokwi/                          diagram.json and simulation notes
├── tests/host/                     PC-side checks of the firmware and model
├── tools/clean_serial_log.py       cleans serial captures into upload-ready CSV
└── images/                         figures from the project report
```

## Hardware

| Component | Purpose | ESP32 pin |
|---|---|---|
| ESP32 DevKit | Processing, Wi-Fi, inference | - |
| DHT22 | Temperature and humidity | GPIO 15 |
| LDR module (analog out) | Illumination | GPIO 34 (ADC1) |

Wiring notes for real hardware (3.3 V supply for the LDR module, DHT22 2 s refresh limit):
[`docs/hardware-connections.md`](docs/hardware-connections.md).

## The model (verified from the exported library)

* Input: temperature (degC), humidity (%), illumination (**raw ADC counts 0-4095**, not lux), 1 Hz, 2 samples per window
* Processing: Flatten (21 features); network 21-20-10-2, int8, EON-compiled
* Output order: **`[0] ANOMALY`, `[1] NORMAL`**; confidence threshold 0.6

Full table and licensing note: [`edge-impulse-model/README.md`](edge-impulse-model/README.md).

## Quick start

1. **Dataset (optional):** flash or simulate `firmware/sensor_data_collection/`, then
   `python tools/clean_serial_log.py raw.txt -o data.csv --split-gaps`.
2. **Inference:** export the Arduino library from your Edge Impulse project, install it, install the Adafruit
   *DHT sensor library*, open `firmware/refrigerator_inference/` and flash (details in `firmware/README.md`).
   The default Wi-Fi is the Wokwi simulator; copy `secrets.example.h` to `secrets.h` for a real network.
3. **Dashboard:** `cd dashboard/src && python3 -m http.server 8000`, open `http://localhost:8000`, choose
   Wi-Fi/HTTP or USB serial (or *Demo data*).
4. **Verify:** `EI_LIB=<library folder> tests/host/run_model_check.sh` and `run_sketch_check.sh`.

## Telemetry

```json
{"temp":3.4,"humidity":62.0,"light":4048,"status":"NORMAL","confidence":0.9961,"dsp_ms":0,"nn_ms":0,"seq":12}
```

Statuses: `NORMAL`, `ANOMALY`, `UNCERTAIN` (score below 0.6), `WARMUP`, `SENSOR_ERROR` (failed DHT22 read:
values are `null`, nothing is invented). Illustrative values only.

## Results and what they mean

Reported by Edge Impulse on the held-out recordings: 100 % accuracy, precision/recall/F1 1.00 on 217 windows;
1 ms inference, 14.7 KB flash, 1.4 KB RAM estimated for the int8 model.

![Edge Impulse model testing](images/edge-impulse-model-testing.png)

**Read these carefully.** The dataset is four simulated recordings with two clearly separated classes, so the
scores show the pipeline works, not real-world accuracy. Host-side probing of the exported model
([`docs/model-validation.md`](docs/model-validation.md)) shows it mainly responds to **temperature** (the decision flips between roughly 15 and
25 degC); a drop in light alone at fridge temperature is `NORMAL`/`UNCERTAIN`. It is therefore an
abnormal-conditions classifier for this dataset, not a validated door-open detector.

## Current limitations

* Simulation-only data; no physical refrigerator validation.
* Limited sensors; the anomaly class does not identify the physical cause.
* Real DHT22 sensors refresh every 2 s, but the model was trained on 1 Hz data.
* Firmware and dashboard were verified on a PC with mocks and a fake endpoint, not on an ESP32 or in Wokwi.

## Future improvements

* Record real refrigerator data, including door-open events at normal temperature, and retrain.
* Add a reed switch and extra sensors; multiclass fault detection.
* Alerts and notifications, historical charts, secure transport (HTTPS/MQTT with auth), OTA updates,
  low-power operation, energy monitoring.

## Author

**Muhammad Haseeb** - Computer Systems Engineering, UET Peshawar

* GitHub: https://github.com/Haseeb-zai30
* Portfolio: https://haseeb-zai30.github.io/portfolio

*Developed as an Edge AI and embedded IoT prototype. The exported Edge Impulse model is not redistributed here (see `edge-impulse-model/README.md`).*
