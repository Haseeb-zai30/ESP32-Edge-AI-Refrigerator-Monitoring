#!/usr/bin/env bash
# Shared helper: compile a host test against the exported Edge Impulse library.
# Usage: source build_common.sh; build_host <output> <main.cpp> [extra sources...]
# Needs EI_LIB = path to the unzipped Arduino library folder (the one that contains src/).
set -euo pipefail
: "${EI_LIB:?Set EI_LIB to the unzipped exported library folder, e.g. EI_LIB=~/refrigirator_ML_inferencing}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SDK="$EI_LIB/src"

build_host() {
  local out="$1"; shift
  # SDK + compiled model sources, minus embedded-only parts (porting, CMSIS, ESP-NN, third_party).
  local srcs
  srcs=$(find "$SDK/edge-impulse-sdk" "$SDK/tflite-model" \( -name '*.cpp' -o -name '*.cc' \) \
         | grep -v -e '/porting/' -e '/CMSIS/' -e '/cmake/' -e '/third_party/' -e 'esp-' -e 'ESP')
  g++ -std=c++17 -O1 -w \
    -I"$HERE/mocks" -I"$SDK" -I"$SDK/edge-impulse-sdk" -I"$SDK/edge-impulse-sdk/third_party" \
    -I"$SDK/edge-impulse-sdk/third_party/flatbuffers/include" \
    -I"$SDK/edge-impulse-sdk/third_party/gemmlowp" -I"$SDK/edge-impulse-sdk/third_party/ruy" \
    -DEIDSP_USE_CMSIS_DSP=0 -DEIDSP_LOAD_CMSIS_DSP_SOURCES=0 \
    -DEI_CLASSIFIER_TFLITE_ENABLE_ESP_NN=0 -DEI_PORTING_POSIX=1 \
    "$@" "$HERE/port.cpp" $srcs -o "$out"
}
