# Dashboard

A static web page (no build step) that shows the ESP32's live classification.

![Dashboard, anomaly state](../images/dashboard-anomaly.png)

*These screenshots were rendered from a fake ESP32 endpoint during testing. `images/report-dashboard-anomaly-alert.png` is the dashboard shown in the project report.*

## Run

Serve it locally (needed for Web Serial and avoids mixed-content blocking):

```bash
cd dashboard/src && python3 -m http.server 8000     # then open http://localhost:8000
```

Choose a data source:

| Button | Source |
|---|---|
| Connect (Wi-Fi / HTTP) | Polls `GET <url>` (default `http://10.10.0.2/data`) every second. Use your ESP32's IP. The page must not be served over https, otherwise browsers block the http request. |
| Connect (USB serial) | Web Serial (Chrome/Edge). Reads the `TELEMETRY_JSON:` lines at 115200 baud. |
| Demo data | Synthetic values, labelled "NOT FROM THE DEVICE". |

States shown: `NORMAL`, `ANOMALY` (red alert banner), `UNCERTAIN`, `WARMUP`, `SENSOR_ERROR` (values shown as `--`, never as 0)
and `NO RECENT DATA` when nothing has arrived for 5 s. Illumination is shown as raw ADC counts.

## Files

* `src/telemetry.js`: payload parsing and formatting (no DOM)
* `src/app.js`: UI and data sources
* `tests/telemetry.test.js`: `node dashboard/tests/telemetry.test.js`
* `tests/ui_smoke_test.py`: optional headless-Chromium test (`pip install playwright && playwright install chromium`)

## Not included

The report's dashboard source (with its own log and timing cards) was not provided; this page was rebuilt from the
starter in the repository to match the firmware's JSON. Web Serial and the real ESP32 HTTP link were not
exercised in tests (a fake HTTP endpoint was).
