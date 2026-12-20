// Run with:  node dashboard/tests/telemetry.test.js
const assert = require("assert");
const T = require("../src/telemetry.js");

// firmware payload
let t = T.normalize({ temp: 3.4, humidity: 62.0, light: 4048, status: "NORMAL", confidence: 0.9961, dsp_ms: 0, nn_ms: 1, seq: 7 });
assert.deepStrictEqual(t, { temp: 3.4, humidity: 62, light: 4048, status: "NORMAL", confidence: 0.9961, dspMs: 0, nnMs: 1, seq: 7 });

// report-style payload without humidity/timings still works
t = T.normalize({ temp: 3.4, light: 4048, status: "normal", confidence: 0.981 });
assert.strictEqual(t.status, "NORMAL");
assert.strictEqual(t.humidity, null);
assert.strictEqual(t.dspMs, null);

// invalid readings arrive as null and stay null (never coerced to 0)
t = T.normalize({ temp: null, humidity: null, light: null, status: "SENSOR_ERROR", confidence: 0 });
assert.strictEqual(t.temp, null);
assert.strictEqual(T.formatValue(t.temp, 1, " C"), "--");

// unknown status / junk rejected
assert.strictEqual(T.normalize({ status: "BANANA" }), null);
assert.strictEqual(T.normalize(null), null);
assert.strictEqual(T.normalize("x"), null);
assert.strictEqual(T.normalize({ status: "NORMAL", temp: NaN }).temp, null);

// serial lines
const line = 'TELEMETRY_JSON:{"temp":56.2,"humidity":60.0,"light":300,"status":"ANOMALY","confidence":0.9961,"dsp_ms":0,"nn_ms":0,"seq":3}';
t = T.parseSerialLine(line);
assert.strictEqual(t.status, "ANOMALY");
assert.strictEqual(T.parseSerialLine("[3] T=56.2C H=60.0% -> ANOMALY"), null);
assert.strictEqual(T.parseSerialLine("TELEMETRY_JSON:{broken"), null);
assert.strictEqual(T.parseSerialLine("garbage " + line.slice(0, 40)), null);

// log line
assert.ok(T.logLine(T.normalize({ temp: 3.4, humidity: 62, light: 4048, status: "NORMAL", confidence: 0.98 }), "12:00:00").includes("NORMAL | confidence 98.0%"));

console.log("telemetry.test.js: all assertions passed");
