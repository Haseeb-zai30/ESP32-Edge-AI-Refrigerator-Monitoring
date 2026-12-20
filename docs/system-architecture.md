# System architecture

## Overview

The ESP32 senses, classifies and reports. Classification happens **on the device**; Wi-Fi is only used to
publish results, so losing the network never stops inference.

```text
 DHT22 (temp, humidity) --\
                           +--> ESP32 --> 2-sample window --> Edge Impulse model --> status
 LDR module (illumination)-/        |        (1 Hz)             (Flatten + int8 NN)      |
                                    |                                                    v
                                    +------------------- JSON telemetry <----------------+
                                                         |             |
                                              HTTP GET /data      serial "TELEMETRY_JSON:" lines
                                                         |             |
                                                         +--> web dashboard
```

## Layers

| Layer | Implementation |
|---|---|
| Sensing | DHT22 (GPIO 15) for temperature and humidity; photoresistor module (GPIO 34, ADC1) for illumination |
| Edge processing | `firmware/refrigerator_inference/` - 1 Hz scheduler, validation, sliding window |
| Machine learning | Edge Impulse impulse: Flatten DSP block (21 features) + neural network 21-20-10-2, int8, EON-compiled |
| Communication | ESP32 Wi-Fi station mode, `WebServer` on port 80, plus serial output |
| Application | `dashboard/` - static web page reading the JSON |

## Runtime behaviour (inference firmware)

Every `SAMPLE_INTERVAL_MS` (1000 ms, scheduled against `millis()` so it does not drift):

1. Read the DHT22 (temperature, humidity) and the ADC (raw illumination, 0-4095).
2. Validate: no NaN, temperature within -40..80 degC, humidity 0..100 %, ADC 0..4095.
3. **Invalid reading:** discard the sliding window, publish `SENSOR_ERROR` (values `null`), run no
   inference. Nothing is substituted.
4. **Valid reading:** push it into the 2-sample window. With fewer than 2 samples publish `WARMUP`.
5. With 2 consecutive valid samples, interleave them as `[T0,H0,L0,T1,H1,L1]`, call `run_classifier()`.
6. Read the two class scores **by label name**, take the larger as the prediction; below the model
   threshold (0.6) publish `UNCERTAIN`.
7. Publish the result to the HTTP endpoint and the serial port.

The window slides by one sample per second, matching the 1 s window increase used when training.

Wi-Fi is serviced in the same loop without blocking: if the network drops, the firmware retries every
10 s and keeps sensing and classifying.

## JSON telemetry

```json
{"temp":3.4,"humidity":62.0,"light":4048,"status":"NORMAL","confidence":0.9961,"dsp_ms":0,"nn_ms":0,"seq":12}
```

| Field | Type | Notes |
|---|---|---|
| `temp` | number or null | degC, one decimal |
| `humidity` | number or null | % relative humidity, one decimal |
| `light` | integer or null | **raw ADC counts** 0-4095 (not lux) |
| `status` | string | `NORMAL`, `ANOMALY`, `UNCERTAIN`, `WARMUP`, `SENSOR_ERROR` |
| `confidence` | number | score of the winning class, 0-1 (0 when no inference ran) |
| `dsp_ms`, `nn_ms` | integer | feature-extraction and neural-network time reported by the SDK |
| `seq` | integer | tick counter since boot |

The report's original payload had four fields (`temp`, `light`, `status`, `confidence`); these remain.

## Resource figures

| Item | Value | Source |
|---|---|---|
| Model size (TFLite int8 / float32) | 3 KB / 5 KB | Edge Impulse (project report) |
| Flash / RAM estimate (int8) | 14.7 KB / 1.4 KB | Edge Impulse deployment page estimate (report) |
| Inference time estimate (int8) | 1 ms | Edge Impulse estimate; the dashboard in the report shows 1 ms |
| Tensor arena | 2,963 bytes | `EI_CLASSIFIER_TFLITE_LARGEST_ARENA_SIZE` in the exported library |

The 1.4 KB RAM estimate and the 2,963-byte arena are not the same quantity and should not be quoted
interchangeably; measure heap use on the device before publishing a RAM number.

## Design decisions

* **Edge inference:** decisions do not depend on a network or server.
* **Sensor fusion:** temperature, humidity and light are classified together rather than by individual thresholds
  (but see `model-validation.md` for what this particular model actually learned).
* **Fail visible, not silent:** bad sensor reads surface as `SENSOR_ERROR` instead of being hidden or invented.
* **Decoupled telemetry:** Wi-Fi/HTTP never blocks the sampling loop.
