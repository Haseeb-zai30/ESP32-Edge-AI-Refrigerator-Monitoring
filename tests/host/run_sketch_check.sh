#!/usr/bin/env bash
# Build and run the inference-sketch scenario test, then validate the emitted JSON.
set -euo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/build_common.sh"
OUT="$(mktemp -d)"
build_host "$OUT/inference_sketch_check" "$HERE/inference_sketch_check.cpp" "$HERE/mocks/globals.cpp"
set +e
"$OUT/inference_sketch_check" | tee "$OUT/run.log" | grep -v '^INFO'
RC=${PIPESTATUS[0]}
set -e
python3 - "$OUT/run.log" <<'PY'
import json, sys
n = 0
for line in open(sys.argv[1]):
    if line.startswith("HTTP_JSON:") or line.startswith("TELEMETRY_JSON:"):
        d = json.loads(line.split(":", 1)[1])            # must be valid JSON
        for k in ("temp", "humidity", "light", "status", "confidence", "dsp_ms", "nn_ms", "seq"):
            assert k in d, f"missing key {k} in {d}"
        assert d["status"] in ("NORMAL", "ANOMALY", "UNCERTAIN", "WARMUP", "SENSOR_ERROR")
        n += 1
print(f"JSON check: {n} payloads parsed, all had the expected keys")
PY
exit $RC
