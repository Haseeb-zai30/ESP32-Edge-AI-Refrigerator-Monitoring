// Tiny Arduino-core stand-in so the sketches can be compiled and exercised on a PC.
// This is test infrastructure only; it is not part of the firmware.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <algorithm>
#include <string>

using std::isnan;   // the Arduino core exposes isnan() globally
#define INPUT 0
#define OUTPUT 1

struct String : std::string {
  String() = default;
  String(const char *s) : std::string(s) {}
  String(const std::string &s) : std::string(s) {}
};

// ---- controllable fake hardware (set by the test driver) ----
extern uint32_t g_mock_millis;
extern int      g_mock_adc;
inline uint32_t millis() { return g_mock_millis; }
inline void delay(uint32_t ms) { g_mock_millis += ms; }
inline int  analogRead(uint8_t) { return g_mock_adc; }
inline void analogReadResolution(int) {}
inline void pinMode(uint8_t, uint8_t) {}

struct MockSerial {
  void begin(unsigned long) {}
  void print(const char *s) { fputs(s, stdout); }
  void println(const char *s = "") { puts(s); }
  void printf(const char *fmt, ...) __attribute__((format(printf, 2, 3))) {
    va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a);
  }
};
extern MockSerial Serial;
