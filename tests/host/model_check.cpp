// Host-side check of the exported Edge Impulse model (no ESP32 needed).
// Verifies metadata, label order and the expected class for known inputs, and compares the
// correct by-name label mapping with the index-based mapping seen in the report's Figure 9.
#include <stdio.h>
#include <string.h>
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"
#include "edge-impulse-sdk/dsp/numpy.hpp"
#include "model-parameters/model_metadata.h"

static float buf[6];
static int get_data(size_t off, size_t len, float *out) { memcpy(out, buf + off, len * sizeof(float)); return 0; }
static int failures = 0;

static void check(const char *what, bool ok) { printf("   %s %s\n", ok ? "PASS" : "FAIL", what); if (!ok) failures++; }

// by-name mapping (what the firmware does)
static const char *by_name(const ei_impulse_result_t &r) {
  float pn = 0, pa = 0;
  for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    if (!strcmp(r.classification[i].label, "NORMAL")) pn = r.classification[i].value;
    if (!strcmp(r.classification[i].label, "ANOMALY")) pa = r.classification[i].value;
  }
  float c = pn > pa ? pn : pa;
  return c < EI_CLASSIFIER_THRESHOLD ? "UNCERTAIN" : (pa > pn ? "ANOMALY" : "NORMAL");
}
// index-based mapping as visible in Figure 9 of the report (assumes index 0 = NORMAL, 1 = ANOMALY)
static const char *fig9_index_mapping(const ei_impulse_result_t &r) {
  const char *status = "NORMAL";
  float confidence = r.classification[0].value;
  if (EI_CLASSIFIER_LABEL_COUNT > 1 && r.classification[1].value > confidence) status = "ANOMALY";
  return status;
}

static void run(const char *name, float t, float h, float l, const char *expected) {
  for (int s = 0; s < 2; s++) { buf[s*3] = t; buf[s*3+1] = h; buf[s*3+2] = l; }   // two identical samples
  signal_t sig; sig.total_length = 6; sig.get_data = &get_data;
  ei_impulse_result_t r = {0};
  EI_IMPULSE_ERROR e = run_classifier(&sig, &r, false);
  const char *good = by_name(r), *fig9 = fig9_index_mapping(r);
  printf("%-34s [0]%s=%.4f [1]%s=%.4f  by-name=%-9s fig9-index=%-7s%s\n", name,
         r.classification[0].label, r.classification[0].value,
         r.classification[1].label, r.classification[1].value, good, fig9,
         strcmp(good, fig9) && strcmp(good, "UNCERTAIN") ? "  <-- DIFFERS" : "");
  check(name, e == EI_IMPULSE_OK && !strcmp(good, expected));
}

int main() {
  printf("== metadata ==\n");
  check("project id 1093590, deploy version 5", EI_CLASSIFIER_PROJECT_ID == 1093590 && EI_CLASSIFIER_PROJECT_DEPLOY_VERSION == 5);
  check("3 axes x 2 samples = 6 inputs, 21 NN features", EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME == 3 && EI_CLASSIFIER_RAW_SAMPLE_COUNT == 2 && EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE == 6 && EI_CLASSIFIER_NN_INPUT_FRAME_SIZE == 21);
  check("1 Hz / 1000 ms interval", EI_CLASSIFIER_FREQUENCY == 1 && EI_CLASSIFIER_INTERVAL_MS == 1000);
  check("2 labels, threshold 0.6, int8", EI_CLASSIFIER_LABEL_COUNT == 2 && EI_CLASSIFIER_THRESHOLD == 0.6 && EI_CLASSIFIER_QUANTIZATION_ENABLED == 1);
  check("label order is {ANOMALY, NORMAL}", !strcmp(ei_classifier_inferencing_categories[0], "ANOMALY") && !strcmp(ei_classifier_inferencing_categories[1], "NORMAL"));
  printf("   axes string: %s\n", EI_CLASSIFIER_FUSION_AXES_STRING);

  printf("== classification (two identical samples per window) ==\n");
  run("report NORMAL test 3.4C/62%/4048", 3.4f, 62, 4048, "NORMAL");
  run("report ANOMALY test 56.2C/60%/300", 56.2f, 60, 300, "ANOMALY");
  run("cold, bright, dry 4C/45%/4048", 4, 45, 4048, "NORMAL");
  run("hot, bright 56.2C/60%/4048", 56.2f, 60, 4048, "ANOMALY");
  run("warm 25C/60%/4048", 25, 60, 4048, "ANOMALY");
  run("cool 15C/60%/4048", 15, 60, 4048, "NORMAL");
  run("light-only drop 3.4C/62%/300", 3.4f, 62, 300, "UNCERTAIN");
  run("humidity high 3.4C/90%/4048", 3.4f, 90, 4048, "NORMAL");

  printf("\n%s (%d failure%s)\n", failures ? "MODEL CHECK FAILED" : "MODEL CHECK PASSED", failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
