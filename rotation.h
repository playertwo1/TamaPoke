// Display rotation (Arduino_Canvas software rotation for CO5300) and touch
// coordinate remapping (exact inverse of Canvas writePixelPreclipped).
// Pure deterministic logic, testable on PC without hardware.
#pragma once
#include <stdint.h>

enum ChargerPos : uint8_t {
  CHARGER_RIGHT  = 0,  // 0 deg (nativo, cabo a direita)
  CHARGER_BOTTOM = 1,  // 270 deg CW (cabo embaixo)
  CHARGER_LEFT   = 2,  // 180 deg (cabo a esquerda)
  CHARGER_TOP    = 3,  // 90 deg CW (cabo em cima)
  CHARGER_POS_COUNT = 4
};

static inline uint8_t rotSanitize(int32_t v) {
  if (v < 0 || v >= CHARGER_POS_COUNT) return CHARGER_RIGHT;
  return (uint8_t)v;
}

// CO5300 nao suporta rotacao 90/270 via MADCTL 0x36; a rotacao e feita no
// Arduino_Canvas (PSRAM) mantendo o painel fisico em r=0 (cabo a direita).
static inline uint8_t rotGfx(uint8_t pos) {
  switch (rotSanitize(pos)) {
    case CHARGER_RIGHT:  return 0;  // 0 deg:   px = x,       py = y
    case CHARGER_TOP:    return 1;  // 90 CW:   px = n-1-y,   py = x
    case CHARGER_LEFT:   return 2;  // 180 deg: px = n-1-x,   py = n-1-y
    case CHARGER_BOTTOM: return 3;  // 270 CW:  px = y,       py = n-1-x
    default:             return 0;
  }
}

// Inversa exata de Arduino_Canvas::writePixelPreclipped(x, y) para cada rotGfx.
static inline void rotTouch(uint8_t pos, int16_t &x, int16_t &y, int16_t n = 480) {
  if (n <= 0) return;
  int16_t nx = x;
  int16_t ny = y;
  switch (rotSanitize(pos)) {
    case CHARGER_TOP:     // r=1: px = n-1-y, py = x  =>  x = py, y = n-1-px
      nx = y;
      ny = (int16_t)(n - 1 - x);
      break;
    case CHARGER_LEFT:    // r=2: px = n-1-x, py = n-1-y  =>  x = n-1-px, y = n-1-py
      nx = (int16_t)(n - 1 - x);
      ny = (int16_t)(n - 1 - y);
      break;
    case CHARGER_BOTTOM:  // r=3: px = y, py = n-1-x  =>  x = n-1-py, y = px
      nx = (int16_t)(n - 1 - y);
      ny = x;
      break;
    case CHARGER_RIGHT:   // r=0: identidade
    default:
      break;
  }
  if (nx < 0) nx = 0;
  else if (nx >= n) nx = (int16_t)(n - 1);
  if (ny < 0) ny = 0;
  else if (ny >= n) ny = (int16_t)(n - 1);
  x = nx;
  y = ny;
}
