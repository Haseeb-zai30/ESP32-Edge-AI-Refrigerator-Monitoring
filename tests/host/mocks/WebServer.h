#pragma once
#include "Arduino.h"
#include <map>
#include <functional>
enum HTTPMethod { HTTP_GET = 1 };
extern std::string g_last_http_body;
extern std::string g_last_http_headers;
class WebServer {
 public:
  explicit WebServer(int) {}
  void on(const char *uri, HTTPMethod, std::function<void()> fn) { handlers[uri] = fn; }
  void begin() { begun = true; }
  void handleClient() {}
  void sendHeader(const char *k, const char *v) { g_last_http_headers += std::string(k) + ": " + v + "\n"; }
  void send(int, const char *, const char *body) { g_last_http_body = body; }
  std::map<std::string, std::function<void()>> handlers;
  bool begun = false;
};
