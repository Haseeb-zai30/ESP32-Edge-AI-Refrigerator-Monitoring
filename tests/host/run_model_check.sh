#!/usr/bin/env bash
# Build and run the model-only check against the exported Edge Impulse library.
#   EI_LIB=/path/to/refrigirator_ML_inferencing ./tests/host/run_model_check.sh
set -euo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/build_common.sh"
OUT="$(mktemp -d)"
build_host "$OUT/model_check" "$HERE/model_check.cpp"
"$OUT/model_check" | grep -v '^INFO'
