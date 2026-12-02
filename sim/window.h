// Janela SDL2 del simulador. Esta unidad no incluye nada de Arduino (SDL y los shims se pisan).
#pragma once
#include <stdint.h>

struct WinInput {
  bool quit = false;
  bool mouseDown = false;   // estado actual del boton izquierdo
  bool mouseChanged = false;
  int mx = 0, my = 0;       // posicion en pixeles de pantalla (ya sin la escala)
  bool pwrPressed = false;  // tecla P
  bool shotPressed = false; // tecla S: captura
};

bool winOpen(int scale, const char *title);
void winPresent(const uint16_t *rgb565, int w, int h);  // sube el framebuffer y lo dibuja
void winPoll(WinInput &in);                              // procesa eventos de SDL
void winClose();
