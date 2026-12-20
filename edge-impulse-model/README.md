# Edge Impulse model

TinyML classifier that labels refrigerator sensor windows as `NORMAL` or `ANOMALY`. The exported library is
**not** stored in this repository (see Licensing); this page records exactly what it contains so the firmware
can be kept consistent.

## Configuration (verified from the exported library, deploy version 5)

| Parameter | Value |
|---|---|
| Studio project | `refrigirator ML` (id 1093590), Impulse #1 |
| Arduino library | `refrigirator_ML_inferencing` 1.0.5 (the spelling comes from the project name) |
| Input axes, in order | temperature (degC), humidity (%), illumination (raw ADC counts, named "lux" in Studio) |
| Sampling | 1 Hz, window 2 s = 2 samples, window increase 1 s |
| Raw values per inference | 6, interleaved `[T0,H0,L0,T1,H1,L1]` |
| Processing block | Flatten: 7 statistics per axis -> 21 features |
| Input normalisation | Standard scaler applied inside the library (feed raw values) |
| Learning block | Dense network 21-20-10-2; 59 cycles, learning rate 0.0005 (report) |
| Engine / precision | TFLite Micro, EON-compiled, int8 |
| Output order | `[0] ANOMALY`, `[1] NORMAL` |
| Confidence threshold | 0.6 |
| Tensor arena | 2,963 bytes |
| Reported performance | 100 % on validation and on 217 test windows (report) |

Edge Impulse's own resource estimate for int8: 14.7 KB flash, 1.4 KB RAM, 1 ms inference (report).

## Using it

1. Edge Impulse Studio > Deployment > **Arduino library**, EON compiler, quantized (int8) > Build.
2. Arduino IDE: *Sketch > Include Library > Add .ZIP Library*.
3. Flash `firmware/refrigerator_inference/`. It `#include`s `<refrigirator_ML_inferencing.h>` and
   `static_assert`s the window size, axes, interval and label count, so a model change that breaks the
   firmware fails at compile time.
4. After any re-export run `tests/host/run_model_check.sh` (see `docs/model-validation.md`).

The library ships examples for other boards; this project uses its own sketch because the ESP32 example
targets built-in sensors.

## What the model has and has not learned

It is a two-class supervised classifier trained on four simulated recordings. Host testing shows it
responds mainly to temperature (flipping between about 15 and 25 degC) and only weakly to light. It is not a
door-open detector and has no unsupervised anomaly block. Details: `docs/model-validation.md`.

## Licensing

The generated files in the exported library (`model_metadata.h`, `model_variables.h`) carry a notice that the
software requires an active Edge Impulse subscription and is subject to Edge Impulse's terms, while the SDK
sources carry Apache-2.0 headers. Check the terms that apply to your plan before redistributing any of it.
This repository therefore ignores the exported ZIP and library folder (`.gitignore`); re-export from your own
project instead of committing it.
