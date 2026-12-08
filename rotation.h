// Hardware display rotation (CO5300 MADCTL) and touch coordinate remapping.
// Pure deterministic logic, testable on PC without hardware.
#pragma once
#include <stdint.h>

enum ChargerPos : uint8_t {
  CHARGER_RIGHT  = 0,  // 0 deg
  CHARGER_BOTTOM = 1,  // 90 deg
  CHARGER_LEFT   = 2,  // 180 deg
  CHARGER_TOP    = 3,  // 270 deg
  CHARGER_POS_COUNT = 4
};

static inline uint8_t rotSanitize(int32_t v) {
  if (v < 0 || v >= CHARGER_POS_COUNT) return CHARGER_RIGHT;
  return (uint8_t)v;
}

static inline uint8_t rotMadctl(uint8_t pos) {
  switch (rotSanitize(pos)) {
    case CHARGER_RIGHT:  return 0x00;  // tela a direita
    case CHARGER_TOP:    return 0x60;  // tela para cima (+90)
    case CHARGER_LEFT:   return 0xC0;  // tela a esquerda (+180)
    case CHARGER_BOTTOM: return 0xA0;  // tela para baixo (+270)
    default:             return 0x00;
  }
}

static inline void rotTouch(uint8_t pos, int16_t &x, int16_t &y, int16_t n = 480) {
  if (n <= 0) return;
  int16_t nx = x;
  int16_t ny = y;
  switch (rotSanitize(pos)) {
    case CHARGER_RIGHT:
      nx = (int16_t)(n - 1 - y);
      ny = x;
      break;
    case CHARGER_TOP:
      nx = (int16_t)(n - 1 - x);
      ny = (int16_t)(n - 1 - y);
      break;
    case CHARGER_LEFT:
      nx = y;
      ny = (int16_t)(n - 1 - x);
      break;
    case CHARGER_BOTTOM:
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
