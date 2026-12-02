// Imitacion de Print de Arduino: Arduino_GFX hereda de ella.
#pragma once
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "WString.h"

class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t c) = 0;
  virtual size_t write(const uint8_t *b, size_t n) { size_t k = 0; while (n--) k += write(*b++); return k; }
  size_t write(const char *s) { return s ? write((const uint8_t *)s, strlen(s)) : 0; }
  size_t write(const char *s, size_t n) { return write((const uint8_t *)s, n); }
  size_t print(const char *s) { return write(s); }
  size_t print(const String &s) { return write(s.c_str()); }
  size_t print(const __FlashStringHelper *s) { return write((const char *)s); }
  size_t println(const __FlashStringHelper *s) { return print(s) + println(); }
  size_t print(char c) { return write((uint8_t)c); }
  size_t print(int v, int base = 10) { return print((long)v, base); }
  size_t print(unsigned v, int base = 10) { return print((unsigned long)v, base); }
  size_t print(long v, int base = 10) { char b[40]; snprintf(b, sizeof b, base == 16 ? "%lx" : "%ld", v); return write(b); }
  size_t print(unsigned long v, int base = 10) { char b[40]; snprintf(b, sizeof b, base == 16 ? "%lx" : "%lu", v); return write(b); }
  size_t print(double v, int dec = 2) { char b[48]; snprintf(b, sizeof b, "%.*f", dec, v); return write(b); }
  size_t println() { return write("\r\n"); }
  size_t println(const char *s) { return print(s) + println(); }
  size_t println(const String &s) { return print(s) + println(); }
  size_t println(char c) { return print(c) + println(); }
  size_t println(int v, int base = 10) { return print(v, base) + println(); }
  size_t println(unsigned v, int base = 10) { return print(v, base) + println(); }
  size_t println(long v, int base = 10) { return print(v, base) + println(); }
  size_t println(double v, int dec = 2) { return print(v, dec) + println(); }
  int printf(const char *fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[512]; va_list ap; va_start(ap, fmt); int n = vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (n > 0) write((const uint8_t *)b, (size_t)(n < (int)sizeof b ? n : (int)sizeof b - 1));
    return n;
  }
};
