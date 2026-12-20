// Minimal POSIX porting layer so the exported Edge Impulse SDK builds and runs on a Linux host.
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <time.h>
#include "edge-impulse-sdk/porting/ei_classifier_porting.h"
__attribute__((weak)) EI_IMPULSE_ERROR ei_run_impulse_check_canceled() { return EI_IMPULSE_OK; }
__attribute__((weak)) EI_IMPULSE_ERROR ei_sleep(int32_t) { return EI_IMPULSE_OK; }
uint64_t ei_read_timer_ms() { return 0; }
uint64_t ei_read_timer_us() { return 0; }
void ei_putchar(char c) { putchar(c); }
char ei_getchar() { return 0; }
__attribute__((weak)) void ei_printf(const char *fmt, ...) { va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a); }
__attribute__((weak)) void ei_printf_float(float f) { printf("%f", f); }
__attribute__((weak)) void *ei_malloc(size_t s) { return malloc(s); }
__attribute__((weak)) void *ei_calloc(size_t n, size_t s) { return calloc(n, s); }
__attribute__((weak)) void ei_free(void *p) { free(p); }
void ei_serial_set_baudrate(int) {}
