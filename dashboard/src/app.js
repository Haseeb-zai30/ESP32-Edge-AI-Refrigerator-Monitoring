// Dashboard UI. Data sources (pick one):
//   1. Wi-Fi / HTTP : polls GET <esp32>/data once per second
//   2. USB serial   : Web Serial (Chromium-based browsers) reading "TELEMETRY_JSON:{...}" lines
//   3. Demo data    : synthetic values, clearly labelled, for trying the UI without hardware
// Parsing/validation lives in telemetry.js (unit-tested in dashboard/tests).

const $ = (id) => document.getElementById(id);
const POLL_MS = 1000;
const STALE_MS = 5000;        // no fresh data for this long -> show OFFLINE
const MAX_LOG_LINES = 200;

let source = null;            // "http" | "serial" | "demo" | null
let pollTimer = null;
let staleTimer = null;
let demoTimer = null;
let serialPort = null;
let serialReader = null;
let lastUpdate = 0;
let logLines = [];

const BANNER_TEXT = {
  NORMAL: "NORMAL",
  ANOMALY: "ALERT: ANOMALY DETECTED",
  UNCERTAIN: "UNCERTAIN (model confidence below threshold)",
  WARMUP: "COLLECTING FIRST SAMPLES",
  SENSOR_ERROR: "SENSOR ERROR (no valid reading)",
  OFFLINE: "NO RECENT DATA",
  WAITING: "WAITING FOR DATA",
};

function setBanner(status) {
  const el = $("banner");
  el.textContent = BANNER_TEXT[status] || status;
  el.className = "banner " + status.toLowerCase();
}

function setSource(name, label) {
  source = name;
  $("source-badge").textContent = label;
}

function render(t) {
  lastUpdate = Date.now();
  $("temp-value").textContent = Telemetry.formatValue(t.temp, 1, " °C");
  $("humidity-value").textContent = Telemetry.formatValue(t.humidity, 1, " %");
  $("light-value").textContent = t.light === null ? "--" : String(t.light);
  $("confidence-value").textContent = t.confidence === null ? "--" : `${(t.confidence * 100).toFixed(1)}%`;
  $("dsp-value").textContent = Telemetry.formatValue(t.dspMs, 0, " ms");
  $("nn-value").textContent = Telemetry.formatValue(t.nnMs, 0, " ms");
  $("raw-json").textContent = JSON.stringify(t, null, 2);
  setBanner(t.status);

  const time = new Date().toLocaleTimeString([], { hour12: false });
  logLines.push(Telemetry.logLine(t, time));
  if (logLines.length > MAX_LOG_LINES) logLines = logLines.slice(-MAX_LOG_LINES);
  const log = $("log");
  log.textContent = logLines.join("\n");
  log.scrollTop = log.scrollHeight;
}

function message(text) { $("conn-msg").textContent = text || ""; }

async function stopAll() {
  clearInterval(pollTimer); pollTimer = null;
  clearInterval(demoTimer); demoTimer = null;
  clearInterval(staleTimer); staleTimer = null;
  if (serialReader) { try { await serialReader.cancel(); } catch (_) {} serialReader = null; }
  if (serialPort) { try { await serialPort.close(); } catch (_) {} serialPort = null; }
  setSource(null, "NOT CONNECTED");
  setBanner("WAITING");
}

function startStaleWatch() {
  clearInterval(staleTimer);
  staleTimer = setInterval(() => {
    if (source && source !== "demo" && Date.now() - lastUpdate > STALE_MS) setBanner("OFFLINE");
  }, 1000);
}

// ---- Source 1: HTTP polling -------------------------------------------------
async function pollOnce(url) {
  const ctl = new AbortController();
  const timer = setTimeout(() => ctl.abort(), 3000);
  try {
    const res = await fetch(url, { cache: "no-store", signal: ctl.signal });
    if (!res.ok) throw new Error("HTTP " + res.status);
    const t = Telemetry.normalize(await res.json());
    if (!t) throw new Error("unexpected payload");
    message("");
    render(t);
  } catch (err) {
    message(`Cannot read ${url} (${err.message}). Is the ESP32 on the network and is this page opened over http:// or file:// ?`);
  } finally {
    clearTimeout(timer);
  }
}

async function connectHttp() {
  await stopAll();
  const url = $("esp-url").value.trim();
  setSource("http", "WI-FI / HTTP");
  lastUpdate = Date.now();
  startStaleWatch();
  pollOnce(url);
  pollTimer = setInterval(() => pollOnce(url), POLL_MS);
}

// ---- Source 2: Web Serial ---------------------------------------------------
async function connectSerial() {
  if (!("serial" in navigator)) {
    message("Web Serial is not available in this browser. Use Chrome or Edge, served from http://localhost.");
    return;
  }
  await stopAll();
  try {
    serialPort = await navigator.serial.requestPort();
    await serialPort.open({ baudRate: 115200 });
  } catch (err) {
    message("Serial connection cancelled or failed: " + err.message);
    serialPort = null;
    return;
  }
  setSource("serial", "USB SERIAL");
  lastUpdate = Date.now();
  startStaleWatch();
  message("");

  const decoder = new TextDecoderStream();
  serialPort.readable.pipeTo(decoder.writable).catch(() => {});
  serialReader = decoder.readable.getReader();
  let buffer = "";
  try {
    for (;;) {
      const { value, done } = await serialReader.read();
      if (done) break;
      buffer += value;
      let nl;
      while ((nl = buffer.indexOf("\n")) >= 0) {
        const line = buffer.slice(0, nl).trim();
        buffer = buffer.slice(nl + 1);
        const t = Telemetry.parseSerialLine(line);
        if (t) render(t);
      }
    }
  } catch (err) {
    message("Serial read stopped: " + err.message);
  }
}

// ---- Source 3: demo data (NOT from the device) ------------------------------
function startDemo() {
  stopAll().then(() => {
    setSource("demo", "DEMO DATA - NOT FROM THE DEVICE");
    let n = 0;
    demoTimer = setInterval(() => {
      n++;
      const anomaly = Math.floor(n / 10) % 3 === 2;          // 10 s normal, 10 s normal, 10 s anomaly
      const jitter = (Math.random() - 0.5) * 0.4;
      render(Telemetry.normalize({
        temp: anomaly ? 28 + jitter * 4 : 3.4 + jitter,
        humidity: 62 + jitter * 3,
        light: anomaly ? 300 : 4048,
        status: anomaly ? "ANOMALY" : "NORMAL",
        confidence: anomaly ? 0.94 : 0.98,
        dsp_ms: 0, nn_ms: 1, seq: n,
      }));
    }, 1000);
  });
}

$("btn-http").addEventListener("click", connectHttp);
$("btn-serial").addEventListener("click", connectSerial);
$("btn-demo").addEventListener("click", startDemo);
$("btn-stop").addEventListener("click", () => { stopAll(); message(""); });
setBanner("WAITING");
