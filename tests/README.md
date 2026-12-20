# Tests

Host-side checks that run on a PC, with no ESP32 needed. They compile the real sketches (with small Arduino, DHT,
Wi-Fi and WebServer mocks in `host/mocks/`) against the real exported Edge Impulse library.

| Script | Needs `EI_LIB` | Checks |
|---|---|---|
| `host/run_model_check.sh` | yes | Metadata, label order, expected class for known inputs, Figure 9 index-mapping comparison |
| `host/run_sketch_check.sh` | yes | Inference sketch: window logic, WARMUP/SENSOR_ERROR/UNCERTAIN, JSON validity, CORS header |
| `host/run_collection_check.sh` | no | Collection sketch: header, CSV rows, DHT22 failures omitted not faked; cleaner tool |

```bash
export EI_LIB=/path/to/unzipped/refrigirator_ML_inferencing   # folder containing src/
tests/host/run_model_check.sh
tests/host/run_sketch_check.sh
tests/host/run_collection_check.sh
```

Requires `g++` (C++17) and Python 3. These tests do not replace running the firmware on a board.
