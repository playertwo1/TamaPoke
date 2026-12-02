// Tactil CST92xx falso: lo que "toca" es el raton de la ventana (sim/main.cpp).
// getPoint() devuelve lo que el controlador real: coordenadas ya en pixeles de pantalla.
#pragma once
#include <stdint.h>
#include "Wire.h"

struct SimPointer {  // lo rellena sim/main.cpp
  bool down = false;
  int16_t x = 0, y = 0;
};
extern SimPointer simPointer;

class TouchDrvCST92xx {
 public:
  void setPins(int, int) {}
  bool begin(TwoWire &, uint8_t, int, int) { return true; }
  void reset() {}
  void setMaxCoordinates(uint16_t, uint16_t) {}
  void setSwapXY(bool) {}
  void setMirrorXY(bool, bool) {}
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t) {
    if (!simPointer.down) return 0;
    *x = simPointer.x;
    *y = simPointer.y;
    return 1;
  }
};
