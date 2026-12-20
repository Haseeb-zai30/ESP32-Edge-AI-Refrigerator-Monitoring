#pragma once
#include "Arduino.h"
enum { WL_CONNECTED = 3, WL_DISCONNECTED = 6 };
enum { WIFI_STA = 1 };
extern int g_mock_wifi_status;
struct IPAddress { String toString() const { return String("10.10.0.2"); } };
struct MockWiFi {
  void mode(int) {}
  void setAutoReconnect(bool) {}
  void begin(const char *, const char *, int32_t = 0) {}
  int  status() { return g_mock_wifi_status; }
  IPAddress localIP() { return IPAddress(); }
  bool reconnect() { return true; }
};
extern MockWiFi WiFi;
