# Project workflow

End-to-end path from sensor to dashboard, and how to repeat it.

```text
Collect -> Clean -> Upload -> Impulse -> Train -> Test -> Export -> Integrate -> Verify -> Run
```

## 1. Collect data
Flash `firmware/sensor_data_collection/` (or run it in Wokwi). Record one scenario per capture:
`NORMAL` (stable cold-fridge readings) and `ANOMALY` (the conditions you want flagged).
Output: one CSV row per second, `timestamp,temperature,humidity,illumination`.

## 2. Clean
```bash
python tools/clean_serial_log.py raw_normal.txt  -o normal_data_train.csv  --split-gaps
python tools/clean_serial_log.py raw_anomaly.txt -o abnormal_data_train.csv --split-gaps
```
Removes firmware `#` warnings and malformed rows and splits at timestamp gaps. Nothing is invented.

## 3. Upload to Edge Impulse
Upload with the **CSV Wizard**, one label per file (`NORMAL`, `ANOMALY`). Keep separate recordings for the
test set. The report used four recordings (train/test x normal/anomaly), 18 min 11 s in total, sampled at 1 Hz.

## 4. Impulse design (as in the report)

| Setting | Value |
|---|---|
| Input axes | temperature, humidity, illumination (in this order) |
| Frequency / window / increase | 1 Hz / 2 s (2 samples) / 1 s |
| Processing block | Flatten (average, min, max, RMS, std-dev, skewness, kurtosis -> 21 features) |
| Learning block | Neural network classifier, 21-20-10-2, 59 cycles, learning rate 0.0005 |

## 5. Train and test
Report results: 100 % validation and test accuracy on 217 test windows. Read these as "the pipeline
works", not as expected real-world accuracy (four simulated recordings; see `model-validation.md`).

## 6. Export
Deployment > Arduino library, EON compiler, quantized int8. The Studio generates a library named after
the project (here `refrigirator_ML_inferencing`, spelled as in the project name).

## 7. Integrate
Install the ZIP in the Arduino IDE and flash `firmware/refrigerator_inference/`. The firmware passes
**raw** values; the exported library applies the stored standard scaler itself.

## 8. Verify (do this after every re-export)
```bash
EI_LIB=/path/to/refrigirator_ML_inferencing tests/host/run_model_check.sh
EI_LIB=/path/to/refrigirator_ML_inferencing tests/host/run_sketch_check.sh
```
The model check fails loudly if the label order, window size, axes or interval changed. If it does, update
the `static_assert`s in the inference sketch deliberately rather than silencing them.

## 9. Run and monitor
Open `dashboard/src/index.html` over `http://localhost` (see `dashboard/README.md`) and connect via Wi-Fi/HTTP
or USB serial.

## Consistency checklist (training vs. deployment)
* Same axis order: temperature, humidity, illumination.
* Same units: degC, % RH, raw ADC counts.
* Same sampling interval: 1000 ms, two consecutive samples.
* Labels read by name, not by index.
* No invented values: failed reads are dropped, never filled in.
