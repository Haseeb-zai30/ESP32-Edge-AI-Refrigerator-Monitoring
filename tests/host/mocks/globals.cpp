#include "Arduino.h"
#include "DHT.h"
#include "WiFi.h"
#include "WebServer.h"
uint32_t g_mock_millis = 0;
int      g_mock_adc = 0;
float    g_mock_temp = 0, g_mock_hum = 0;
int      g_mock_wifi_status = WL_DISCONNECTED;
MockSerial Serial;
MockWiFi   WiFi;
std::string g_last_http_body, g_last_http_headers;
