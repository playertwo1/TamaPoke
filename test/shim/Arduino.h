// Shim minimo de Arduino.h para ejecutar la logica del firmware en el host.
// Solo cubre lo que usan pet.cpp / i18n.cpp. El reloj es falso y controlable
// para que los tests sean deterministas.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- reloj falso -----------------------------------------------------------
uint32_t millis();
void mockSetMillis(uint32_t ms);
void mockAdvanceMillis(uint32_t ms);

// ---- random determinista (misma semantica que Arduino: [0, howbig) ) -------
long random(long howbig);
long random(long howsmall, long howbig);
void randomSeed(unsigned long seed);
// fuerza el siguiente/los siguientes random() a un valor fijo (para tests)
void mockForceRandom(long value);   // todos los random() devuelven value
void mockClearForcedRandom();

// ---- Serial ----------------------------------------------------------------
class String;  // la define el simulador (sim/shim); los tests no la usan
struct MockSerial {
  int printf(const char *fmt, ...);
  void print(const char *s);
  void println(const char *s);
  void begin(unsigned long);
  // lo que sigue solo lo implementa el simulador de PC (sim/): los tests no lo llaman
  size_t write(const uint8_t *b, size_t n);
  size_t write(uint8_t c);
  void flush();
  int available();
  int read();
  size_t readBytes(uint8_t *, size_t) { return 0; }
  size_t readBytes(char *, size_t) { return 0; }
  String readStringUntil(char term);
  void setRxBufferSize(size_t) {}
  void setTxTimeoutMs(int) {}
  void setTimeout(unsigned long) {}
  void println() { println(""); }
  void print(char c) { char t[2] = {c, 0}; print(t); }
  void print(int v) { printf("%d", v); }
  void print(unsigned v) { printf("%u", v); }
  void print(long v) { printf("%ld", v); }
  void print(unsigned long v) { printf("%lu", v); }
  void print(float v) { printf("%g", (double)v); }
  void println(int v) { printf("%d\n", v); }
  void println(unsigned v) { printf("%u\n", v); }
  void println(long v) { printf("%ld\n", v); }
  void println(unsigned long v) { printf("%lu\n", v); }
  void println(float v) { printf("%g\n", (double)v); }
};
extern MockSerial Serial;
void mockSerialSilence(bool quiet);
// el simulador recoge aqui la salida de Serial (si es null, va a stdout como antes)
extern void (*mockSerialSink)(const char *s, size_t n);

// ---- utilidades ------------------------------------------------------------
template <class T> static inline T min(T a, T b) { return a < b ? a : b; }
template <class T> static inline T max(T a, T b) { return a > b ? a : b; }
