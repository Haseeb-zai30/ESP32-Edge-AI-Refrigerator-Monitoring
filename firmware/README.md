# Firmware

| Folder | Purpose |
|---|---|
| `sensor_data_collection/` | Prints a 1 Hz CSV of temperature, humidity and raw illumination for building the Edge Impulse dataset |
| `refrigerator_inference/` | Runs the exported Edge Impulse model on the ESP32 and publishes JSON over HTTP and serial |
| `legacy/sensor_simulator/` | The first potentiometer-based prototype (kept for history; **not** what the model was trained on) |

> Arduino requires a sketch's folder name to match its `.ino` name, which is why the sketches live in
> `sensor_data_collection/` and `refrigerator_inference/` rather than in generic `data_collection/` /
> `inference/` folders.

## Build setup (Arduino IDE or arduino-cli)

* Board: **ESP32 Dev Module** (or `esp32:esp32:esp32`) with the Arduino-ESP32 core.
* Libraries: **DHT sensor library** (Adafruit) and **Adafruit Unified Sensor**.
* Inference sketch only: install the exported Edge Impulse library via
  *Sketch > Include Library > Add .ZIP Library*. The library is **not** stored in this repository
  (see `edge-impulse-model/README.md`).
* Serial Monitor: 115200 baud.

## Wi-Fi settings

By default the inference sketch joins the Wokwi simulator network (`Wokwi-GUEST`). For a real network
copy `refrigerator_inference/secrets.example.h` to `secrets.h` in the same folder and edit it.
`secrets.h` is git-ignored.

## Sensor data collection

Output format (header printed once):

```text
timestamp,temperature,humidity,illumination
0,3.40,62.00,4048
1,3.40,62.00,4048
# WARN sample 2: DHT22 reading invalid (t=nan, h=nan), row omitted
3,3.40,62.00,4048
```

* `timestamp` is the sample index (one per second); it keeps counting when a row is omitted, so a failed
  read is visible as a jump.
* `illumination` is the **raw ADC count** (0-4095), not lux, even though the Edge Impulse axis is named
  "illumination (lux)".
* Failed or out-of-range DHT22 reads are never replaced by made-up values. `tools/clean_serial_log.py`
  removes the `#` lines and can split a recording at gaps.

## Inference firmware

Each second the firmware reads the sensors, keeps the latest two consecutive valid samples, and runs the
classifier on `[T0, H0, L0, T1, H1, L1]` (the model's exact input layout). Published statuses:

| Status | Meaning |
|---|---|
| `NORMAL` / `ANOMALY` | Winning class with score >= 0.6 (the threshold set in Edge Impulse) |
| `UNCERTAIN` | Winning score below 0.6 |
| `WARMUP` | Fewer than two consecutive valid samples so far |
| `SENSOR_ERROR` | DHT22 read failed or out of range; no inference is run, no value is invented |

Telemetry:

* `GET http://<esp32-ip>/data` returns, for example
  `{"temp":3.4,"humidity":62.0,"light":4048,"status":"NORMAL","confidence":0.9961,"dsp_ms":0,"nn_ms":0,"seq":12}`
  (`null` for invalid readings; `light` is raw ADC counts).
* Every second the serial port also prints a `TELEMETRY_JSON:{...}` line with the same payload.

Compared with the payload in the project report, `humidity`, `dsp_ms`, `nn_ms` and `seq` were added; the
original four fields (`temp`, `light`, `status`, `confidence`) are unchanged.

## Why the labels are looked up by name

The exported model orders its outputs **`[0] = ANOMALY`, `[1] = NORMAL`** (alphabetical). Code that assumes
index 0 is NORMAL reports the opposite of the truth. The firmware therefore reads each score by label name.
See `docs/model-validation.md`.
