#!/usr/bin/env python3
"""Browser smoke test for the dashboard (optional; needs `pip install playwright` + `playwright install chromium`).

Starts a fake ESP32 endpoint (GET /data with CORS) and the static dashboard, drives the page in headless
Chromium and checks banner/cards for NORMAL, ANOMALY, SENSOR_ERROR (null values), an unreachable device,
and demo mode. Saves screenshots next to this file if --shots is given.
"""
import json, sys, threading, time, functools
from http.server import BaseHTTPRequestHandler, HTTPServer, SimpleHTTPRequestHandler
from pathlib import Path
from playwright.sync_api import sync_playwright

SRC = Path(__file__).resolve().parent.parent / "src"
STATE = {"payload": {}}

class FakeEsp(BaseHTTPRequestHandler):
    def do_GET(self):
        body = json.dumps(STATE["payload"]).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Access-Control-Allow-Origin", "*")
        self.end_headers()
        self.wfile.write(body)
    def log_message(self, *a): pass

class Quiet(SimpleHTTPRequestHandler):
    def log_message(self, *a): pass

def serve(handler, port):
    s = HTTPServer(("127.0.0.1", port), handler)
    threading.Thread(target=s.serve_forever, daemon=True).start()
    return s

def main():
    shots = "--shots" in sys.argv
    out = Path(__file__).resolve().parent
    esp = serve(FakeEsp, 8099)
    web = serve(functools.partial(Quiet, directory=str(SRC)), 8098)
    failures = 0
    def check(what, cond):
        nonlocal failures
        print(("  PASS " if cond else "  FAIL ") + what)
        failures += 0 if cond else 1

    with sync_playwright() as p:
        b = p.chromium.launch()
        page = b.new_page(viewport={"width": 1000, "height": 900})
        errors = []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.goto("http://127.0.0.1:8098/index.html")
        page.fill("#esp-url", "http://127.0.0.1:8099/data")

        STATE["payload"] = {"temp": 3.4, "humidity": 62.0, "light": 4048, "status": "NORMAL", "confidence": 0.9961, "dsp_ms": 0, "nn_ms": 1, "seq": 1}
        page.click("#btn-http"); page.wait_for_function("document.getElementById('banner').textContent === 'NORMAL'", timeout=5000)
        check("NORMAL banner", page.inner_text("#banner") == "NORMAL")
        check("temperature card", page.inner_text("#temp-value") == "3.4 °C")
        check("confidence card", page.inner_text("#confidence-value") == "99.6%")
        check("light shown as raw ADC", page.inner_text("#light-value") == "4048")
        if shots: page.screenshot(path=str(out / "shot_normal.png"))

        STATE["payload"] = {"temp": 56.2, "humidity": 60.0, "light": 300, "status": "ANOMALY", "confidence": 0.9961, "dsp_ms": 0, "nn_ms": 1, "seq": 2}
        page.wait_for_function("document.getElementById('banner').textContent.startsWith('ALERT')", timeout=5000)
        check("ANOMALY alert banner", "ANOMALY DETECTED" in page.inner_text("#banner"))
        check("banner has anomaly class", "anomaly" in page.get_attribute("#banner", "class"))
        if shots: page.screenshot(path=str(out / "shot_anomaly.png"))

        STATE["payload"] = {"temp": None, "humidity": None, "light": None, "status": "SENSOR_ERROR", "confidence": 0.0, "dsp_ms": 0, "nn_ms": 0, "seq": 3}
        page.wait_for_function("document.getElementById('banner').textContent.startsWith('SENSOR ERROR')", timeout=5000)
        check("SENSOR_ERROR shows '--' (null never shown as 0)", page.inner_text("#temp-value") == "--" and page.inner_text("#light-value") == "--")

        STATE["payload"] = {"temp": 3.4, "humidity": 62.0, "light": 300, "status": "UNCERTAIN", "confidence": 0.5352, "dsp_ms": 0, "nn_ms": 0, "seq": 4}
        page.wait_for_function("document.getElementById('banner').textContent.startsWith('UNCERTAIN')", timeout=5000)
        check("UNCERTAIN banner", page.inner_text("#banner").startswith("UNCERTAIN") and "uncertain" in page.get_attribute("#banner", "class"))
        check("log has entries", len(page.inner_text("#log").splitlines()) >= 4)

        page.fill("#esp-url", "http://127.0.0.1:9/data")
        page.click("#btn-http"); page.wait_for_function("document.getElementById('conn-msg').textContent.length > 0", timeout=6000)
        check("unreachable ESP32 -> helpful message", "Cannot read" in page.inner_text("#conn-msg"))

        page.click("#btn-demo"); page.wait_for_function("document.getElementById('source-badge').textContent.includes('DEMO')", timeout=3000)
        page.wait_for_function("document.getElementById('banner').textContent === 'NORMAL'", timeout=4000)
        check("demo mode labelled as not from device", "NOT FROM THE DEVICE" in page.inner_text("#source-badge"))
        page.click("#btn-stop")
        check("disconnect resets banner", page.inner_text("#banner") == "WAITING FOR DATA")
        check("no JavaScript errors", not errors)
        if errors: print(errors)
        b.close()
    esp.shutdown(); web.shutdown()
    print("UI SMOKE TEST", "FAILED" if failures else "PASSED")
    sys.exit(1 if failures else 0)

if __name__ == "__main__":
    main()
