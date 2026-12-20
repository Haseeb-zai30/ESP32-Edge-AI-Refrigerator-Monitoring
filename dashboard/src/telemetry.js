// Pure telemetry helpers (no DOM) so they can be unit-tested with Node.
// Works as a browser global (window.Telemetry) and as a CommonJS module.
(function (root, factory) {
  if (typeof module === "object" && module.exports) module.exports = factory();
  else root.Telemetry = factory();
})(typeof self !== "undefined" ? self : this, function () {
  const STATUSES = ["NORMAL", "ANOMALY", "UNCERTAIN", "WARMUP", "SENSOR_ERROR"];
  const SERIAL_PREFIX = "TELEMETRY_JSON:";

  const num = (v) => (typeof v === "number" && Number.isFinite(v) ? v : null);

  // Accepts the firmware payload:
  //   {"temp":3.4,"humidity":62.0,"light":4048,"status":"NORMAL","confidence":0.9961,
  //    "dsp_ms":0,"nn_ms":0,"seq":12}
  // Older payloads without humidity / timings are accepted too. Invalid values arrive as null.
  function normalize(raw) {
    if (!raw || typeof raw !== "object") return null;
    const status = String(raw.status || "").toUpperCase();
    if (!STATUSES.includes(status)) return null;
    return {
      temp: num(raw.temp),
      humidity: num(raw.humidity),
      light: num(raw.light),            // raw ADC counts (0-4095), not lux
      status,
      confidence: num(raw.confidence),
      dspMs: num(raw.dsp_ms),
      nnMs: num(raw.nn_ms),
      seq: num(raw.seq),
    };
  }

  // Extracts telemetry from one serial-monitor line, or returns null.
  function parseSerialLine(line) {
    const i = String(line).indexOf(SERIAL_PREFIX);
    if (i < 0) return null;
    try {
      return normalize(JSON.parse(String(line).slice(i + SERIAL_PREFIX.length)));
    } catch (_) {
      return null;
    }
  }

  function formatValue(v, digits, unit) {
    return v === null || v === undefined ? "--" : `${v.toFixed(digits)}${unit || ""}`;
  }

  function logLine(t, time) {
    const conf = t.confidence === null ? "n/a" : `${(t.confidence * 100).toFixed(1)}%`;
    return `[${time}] ${t.status} | confidence ${conf} | T ${formatValue(t.temp, 1, " C")} | ` +
           `H ${formatValue(t.humidity, 1, " %")} | light ${t.light === null ? "--" : t.light}`;
  }

  return { STATUSES, SERIAL_PREFIX, normalize, parseSerialLine, formatValue, logLine };
});
