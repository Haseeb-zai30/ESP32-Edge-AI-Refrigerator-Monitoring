# Dataset

## What was recorded (from the project report)

Four recordings, 18 min 11 s in total, sampled at 1 Hz in the Wokwi simulator with a DHT22 and an LDR module,
labelled one class per file and uploaded to Edge Impulse with the CSV Wizard (no physical device connected).

| Recording | Label | Split | Duration |
|---|---|---|---|
| `normal_data_train` | NORMAL | train | 7 min 28 s |
| `abnormal_data_train` | ANOMALY | train | 7 min 4 s |
| `normal_data_test` | NORMAL | test | 1 min 53 s |
| `abnormal_data_test` | ANOMALY | test | 1 min 46 s |

With a 2 s window and 1 s step Edge Impulse produced 870 training and 217 test windows (112 NORMAL and 105 ANOMALY
test windows).

> **The raw CSV files are not in this repository.** Add them here (for example `dataset/raw/*.csv`) together
> with the CSV Wizard configuration JSON from Studio so the training can be reproduced.

## CSV format

```text
timestamp,temperature,humidity,illumination
0,3.40,62.00,4048
```

| Column | Meaning |
|---|---|
| `timestamp` | sample index, one per second |
| `temperature` | degC |
| `humidity` | % relative humidity |
| `illumination` | **raw 12-bit ADC counts (0-4095)**, not lux; Studio's axis label "lux" is only a name |

## Collecting more data

1. Run `firmware/sensor_data_collection/` (Wokwi or hardware); change the scenario with the DHT22 sliders and the light control.
2. Save the Serial Monitor output, then clean it:
   `python tools/clean_serial_log.py raw.txt -o normal_data_train.csv --split-gaps`.
3. Upload each file with a single label; keep test recordings separate from training recordings.

Failed DHT22 reads are omitted, never filled with defaults; the cleaner splits recordings at those gaps so no
window spans missing data.

## Known limitations

* Four simulated recordings, two easily separated classes; the "anomaly" recording appears to be hot (inferred from the trained model's behaviour) and its light
  changes strongly (see the signal plot in `images/edge-impulse-data-acquisition.png`).
* No real-refrigerator data: compressor cycling, door events at fridge temperature and sensor noise are absent.
* On real hardware the DHT22 refreshes only every 2 s, which the 1 Hz simulation data does not reflect.
* To detect door openings, record the door opening at normal temperature and label it explicitly.

## Earlier documentation corrected

An earlier version of this page described a potentiometer dataset (20-50 degC, 0-5000 lux, 2 s sampling). The
model's stored statistics and the project report show the final data came from the DHT22/LDR circuit at 1 Hz,
so this page now follows that. The potentiometer sketch is kept in `firmware/legacy/`.
