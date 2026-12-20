# Model validation

How the exported Edge Impulse model was checked, and what it actually does. Everything here was produced by
`tests/host/run_model_check.sh` and `tests/host/run_sketch_check.sh`, which compile the exported library's
own compiled model and DSP code on a PC (reference kernels, not the ESP32's optimised ones, so a rare +-1
int8 step difference on a real device is possible).

## Verified from the exported library (`refrigirator_ML_inferencing` 1.0.5)

| Item | Value |
|---|---|
| Studio project / deploy version | `refrigirator ML`, id 1093590, **deploy version 5** (the report says build v4; the ZIP provided is v5) |
| Studio version | 1.98.20 |
| Sensor type | fusion, axes `temperature (C) + humidity (%) + illumination (lux)` in that order |
| Window | 2 samples x 3 axes = 6 raw values, 1 Hz (`EI_CLASSIFIER_INTERVAL_MS` = 1000) |
| DSP block | Flatten (avg, min, max, RMS, std-dev, skewness, kurtosis per axis) -> 21 features |
| Normalisation | Standard scaler stored in the library and applied on-device: firmware must feed **raw** values |
| Network | int8, EON-compiled, 2 outputs, tensor arena 2,963 bytes |
| Labels (output order) | **index 0 = `ANOMALY`, index 1 = `NORMAL`** |
| Confidence threshold | 0.6 |
| Anomaly (GMM/k-means) block | none: this is a two-class classifier, not unsupervised anomaly detection |

The training-set feature statistics inside the library show a mean window-average temperature of about
12.7 degC. That is impossible for the 20-50 degC potentiometer sketch and is consistent with DHT22 slider data
(3.4 degC normal, 56.2 degC anomaly in the report).

## Behaviour on test inputs (two identical samples per window)

| Input (T / RH / ADC) | ANOMALY | NORMAL | Firmware status |
|---|---|---|---|
| 3.4 degC / 62 % / 4048 (report "normal") | 0.0000 | 0.9961 | NORMAL |
| 4 degC / 45 % / 4048 | 0.0156 | 0.9844 | NORMAL |
| 15 degC / 60 % / 4048 | 0.0273 | 0.9727 | NORMAL |
| 25 degC / 60 % / 4048 | 0.9609 | 0.0391 | ANOMALY |
| 56.2 degC / 60 % / 4048 | 0.9961 | 0.0000 | ANOMALY |
| 56.2 degC / 60 % / 300 (report "anomaly") | 0.9961 | 0.0000 | ANOMALY |
| 3.4 degC / 90 % / 4048 | 0.0000 | 0.9961 | NORMAL |
| 3.4 degC / 62 % / 300 (light drops only) | 0.5352 | 0.4648 | UNCERTAIN |
| 3.4 degC / 62 % / 0 (dark) | 0.6836 | 0.3164 | ANOMALY (just above threshold) |
| 0 / 0 / 0 | 0.9961 | 0.0000 | ANOMALY |

A transition window (light falls from 4048 to 300 between two samples at 3.4 degC) scores NORMAL 0.98.

## What this means

1. **The model is driven mainly by temperature.** The decision flips between roughly 15 and 25 degC;
   humidity has little effect. This fits a training set in which the anomaly recording is hot.
2. **Light alone is a weak signal.** A light change at fridge temperature is NORMAL or UNCERTAIN, so this
   model should **not** be described as a door-open detector. Door detection would need training data in
   which the door opens at normal fridge temperature.
3. **Perfect scores come from an easy problem.** 100 % on 217 test windows from two simulated recordings
   demonstrates the pipeline, not real-world accuracy.

## Label order: a bug to look for

The inference sketch screenshot in the project report (Figure 9) maps results by index: default `NORMAL` with
`classification[0]`, switch to `ANOMALY` if `classification[1]` is higher. With this library index 0 is
`ANOMALY`, so that logic would report **NORMAL for hot/anomalous input and ANOMALY for cold/normal input**
(`run_model_check.sh` prints every case where the two mappings differ). The report's test tables (3.4 degC ->
NORMAL, 56.2 degC -> ANOMALY) cannot come from that mapping with this library; the full Wokwi sketch was not
provided, so whichever sketch produced them should be re-checked. The firmware in this repository reads
scores by label name and is immune to this.

## Re-running

```bash
EI_LIB=/path/to/refrigirator_ML_inferencing tests/host/run_model_check.sh
EI_LIB=/path/to/refrigirator_ML_inferencing tests/host/run_sketch_check.sh
tests/host/run_collection_check.sh
```
