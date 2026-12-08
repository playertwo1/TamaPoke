#pragma once
#include <stdint.h>

// Botoes laterais fisicos da placa Waveshare ESP32-S3-Touch-AMOLED-2.16.
// Logica pura e deterministica (sem hardware) para testes no PC (test/test_side_btn.cpp).

#define SIDE_BTN_UP_PIN 18
#define SIDE_BTN_DOWN_PIN 0

#define SIDE_BTN_DEBOUNCE_MS 35UL
#define SIDE_BTN_LONG_MS 700UL

struct SideBtn {
  bool armed;
  bool stable;
  bool lastRaw;
  uint32_t debounceSince;
  uint32_t pressStartMs;
};

inline void sideBtnInit(SideBtn &b, bool rawPressed) {
  b.armed = !rawPressed;
  b.stable = false;
  b.lastRaw = false;
  b.debounceSince = 0;
  b.pressStartMs = 0;
}

// Avanca a maquina de estados do botao com a leitura bruta atual (`rawPressed = true`
// quando pressionado). Retorna `true` uma unica vez ao completar um clique curto
// (< SIDE_BTN_LONG_MS) na soltura apos debounce.
inline bool sideBtnStep(SideBtn &b, bool rawPressed, uint32_t nowMs) {
  if (!b.armed) {
    if (!rawPressed) {
      b.armed = true;
      b.stable = false;
      b.lastRaw = false;
      b.debounceSince = nowMs;
    }
    return false;
  }

  if (rawPressed != b.lastRaw) {
    b.lastRaw = rawPressed;
    b.debounceSince = nowMs;
  }

  if (rawPressed != b.stable && (uint32_t)(nowMs - b.debounceSince) >= SIDE_BTN_DEBOUNCE_MS) {
    b.stable = rawPressed;
    if (b.stable) {
      b.pressStartMs = nowMs;
    } else {
      uint32_t heldMs = (uint32_t)(nowMs - b.pressStartMs);
      if (heldMs < SIDE_BTN_LONG_MS) return true;
    }
  }

  return false;
}
