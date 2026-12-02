// Arduino.h del simulador: el shim de los tests (test/shim/Arduino.h: reloj, random, Serial)
// mas lo que necesita el sketch entero (String, Print, pines, FreeRTOS, ESP...).
#pragma once
#include_next <Arduino.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <algorithm>
#include "WString.h"
#include "Print.h"

#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define FALLING 2
#define RISING 1
#define CHANGE 3
#define PROGMEM
#define PSTR(s) (s)
#define IRAM_ATTR
#define DRAM_ATTR
#define RTC_DATA_ATTR
#define F(s) (s)
#define pgm_read_byte(a) (*(const uint8_t *)(a))
#define pgm_read_sbyte(a) (*(const int8_t *)(a))
#define pgm_read_word(a) (*(const uint16_t *)(a))
#define pgm_read_dword(a) (*(const uint32_t *)(a))
#define pgm_read_ptr(a) (*(void *const *)(a))
#define strcpy_P strcpy
#define strlen_P strlen
#define strcmp_P strcmp
#define memcpy_P memcpy
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define sq(x) ((x) * (x))
#define lowByte(w) ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))
#define _BV(b) (1UL << (b))
typedef bool boolean;
typedef uint8_t byte;
typedef unsigned int uint;

void delay(uint32_t ms);          // en el simulador avanza el reloj virtual (o duerme)
void delayMicroseconds(uint32_t us);
uint32_t micros();
static inline void yield() {}
static inline void pinMode(int, int) {}
int digitalRead(int pin);          // TP_INT baja mientras el raton esta pulsado
static inline void digitalWrite(int, int) {}
static inline int analogRead(int) { return 0; }
void attachInterrupt(int pin, void (*fn)(), int mode);  // el simulador la llama al pulsar el raton
static inline void detachInterrupt(int) {}
#define digitalPinToInterrupt(p) (p)
static inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
uint32_t esp_random();
static inline void disableCore0WDT() {}

// ---- ESP / FreeRTOS ----
struct EspClass {
  uint32_t getFreeHeap() { return 200000; }
  uint32_t getMinFreeHeap() { return 150000; }
  uint32_t getFreePsram() { return 6000000; }
  uint32_t getMinFreePsram() { return 5000000; }
  uint32_t getHeapSize() { return 300000; }
  void restart() { exit(0); }
  uint64_t getEfuseMac() { return 0x0000a1b2c3d4e5f6ULL; }
};
extern EspClass ESP;
typedef int BaseType_t;
typedef void *TaskHandle_t;
typedef void *SemaphoreHandle_t;
#define portMAX_DELAY 0xffffffffUL
#define pdTRUE 1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) (ms)
static inline void vTaskDelay(uint32_t ms) { delay(ms); }
static inline uint32_t uxTaskGetStackHighWaterMark(void *) { return 4096; }
static inline SemaphoreHandle_t xSemaphoreCreateMutex() { return (void *)1; }
static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t, uint32_t) { return pdTRUE; }
static inline BaseType_t xSemaphoreGive(SemaphoreHandle_t) { return pdTRUE; }
static inline BaseType_t xTaskCreatePinnedToCore(void (*)(void *), const char *, uint32_t, void *, int, TaskHandle_t *, int) { return pdTRUE; }
static inline TaskHandle_t xTaskGetCurrentTaskHandle() { return nullptr; }
#define ps_malloc malloc
#define ps_calloc calloc
#define ps_realloc realloc
static inline bool psramFound() { return true; }
