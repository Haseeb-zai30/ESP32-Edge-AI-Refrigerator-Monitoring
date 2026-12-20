#!/usr/bin/env bash
# Build and run the data-collection sketch check (no Edge Impulse library needed),
# then pass the output through tools/clean_serial_log.py.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUT="$(mktemp -d)"
g++ -std=c++17 -w -I"$HERE/mocks" "$HERE/collection_sketch_check.cpp" "$HERE/mocks/globals.cpp" -o "$OUT/collection_check"
"$OUT/collection_check" > "$OUT/raw.txt"
echo "----- raw serial output -----"; cat "$OUT/raw.txt"
python3 - "$OUT/raw.txt" <<'PY'
import sys
lines = open(sys.argv[1]).read().splitlines()
assert lines[0] == "timestamp,temperature,humidity,illumination", "header changed"
rows = [l for l in lines[1:] if not l.startswith("#")]
warns = [l for l in lines[1:] if l.startswith("#")]
assert rows == ["0,3.40,62.00,4048", "1,3.40,62.00,4048", "5,3.50,61.50,3900", "7,3.60,61.00,3800"], rows
assert len(warns) == 4, warns
print("PASS: 4 valid rows kept, 4 invalid samples reported as '#' warnings, none fabricated,")
print("      timestamps jump over the dropped seconds (0,1,5,7).")
PY
python3 "$HERE/../../tools/clean_serial_log.py" "$OUT/raw.txt" -o "$OUT/clean.csv" --split-gaps
echo "----- split output -----"; for f in "$OUT"/clean_part*.csv; do echo "$f"; cat "$f"; done
