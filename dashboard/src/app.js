// Starter frontend handler expecting JSON payloads shaped like:
// { "temp": 3.4, "humidity": 65.0, "light": 4048, "status": "NORMAL", "confidence": 0.9810 }

function renderTelemetry(data) {
  const tempEl = document.getElementById("temp-value");
  const humEl = document.getElementById("humidity-value");
  const lightEl = document.getElementById("light-value");
  const confEl = document.getElementById("confidence-value");
  const badgeEl = document.getElementById("status-badge");
  const rawEl = document.getElementById("raw-json");

  if (typeof data.temp === "number") {
    tempEl.textContent = `${data.temp.toFixed(1)} °C`;
  }
  if (typeof data.humidity === "number") {
    humEl.textContent = `${data.humidity.toFixed(1)} %`;
  }
  if (typeof data.light === "number") {
    lightEl.textContent = `${data.light} lux`;
  }
  if (typeof data.confidence === "number") {
    confEl.textContent = `${(data.confidence * 100).toFixed(1)}%`;
  }

  const status = String(data.status || "WAITING").toUpperCase();
  badgeEl.textContent = status;
  badgeEl.className = "badge";
  if (status === "NORMAL") badgeEl.classList.add("normal");
  if (status === "ANOMALY") badgeEl.classList.add("anomaly");

  rawEl.textContent = JSON.stringify(data, null, 2);
}

// Example usage with a starter payload until wired to your live backend/endpoint:
renderTelemetry({
  temp: 3.4,
  humidity: 65.0,
  light: 4048,
  status: "NORMAL",
  confidence: 0.981
});
