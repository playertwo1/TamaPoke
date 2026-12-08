// Testes unitarios de rotation.h (rotSanitize, rotGfx, rotTouch).
#include "framework.h"
#include "../rotation.h"

// Modelo exato de Arduino_Canvas::writePixelPreclipped(lx, ly) -> (px, py)
static void canvasToPhys(uint8_t r, int16_t lx, int16_t ly, int16_t &px, int16_t &py, int16_t n = 480) {
  switch (r) {
    case 1: px = (int16_t)(n - 1 - ly); py = lx; break;
    case 2: px = (int16_t)(n - 1 - lx); py = (int16_t)(n - 1 - ly); break;
    case 3: px = ly;                    py = (int16_t)(n - 1 - lx); break;
    default: px = lx;                   py = ly; break;
  }
}

TEST(rotation, sanitize_limita_faixa_0_a_3) {
  CHECK_EQ((int)rotSanitize(0), (int)CHARGER_RIGHT);
  CHECK_EQ((int)rotSanitize(1), (int)CHARGER_BOTTOM);
  CHECK_EQ((int)rotSanitize(2), (int)CHARGER_LEFT);
  CHECK_EQ((int)rotSanitize(3), (int)CHARGER_TOP);
  CHECK_EQ((int)rotSanitize(-1), (int)CHARGER_RIGHT);
  CHECK_EQ((int)rotSanitize(4), (int)CHARGER_RIGHT);
  CHECK_EQ((int)rotSanitize(99), (int)CHARGER_RIGHT);
}

TEST(rotation, gfx_valores_canvas) {
  CHECK_EQ((int)rotGfx(CHARGER_RIGHT), 0);
  CHECK_EQ((int)rotGfx(CHARGER_TOP), 1);
  CHECK_EQ((int)rotGfx(CHARGER_LEFT), 2);
  CHECK_EQ((int)rotGfx(CHARGER_BOTTOM), 3);
  CHECK_EQ((int)rotGfx(42), 0);
}

TEST(rotation, touch_inversa_exata_do_canvas_nos_4_lados) {
  const int16_t pts[][2] = {
    { 0, 0 }, { 479, 0 }, { 0, 479 }, { 479, 479 }, { 10, 40 }, { 370, 115 }
  };
  for (uint8_t pos = 0; pos < CHARGER_POS_COUNT; pos++) {
    uint8_t r = rotGfx(pos);
    for (int i = 0; i < 6; i++) {
      int16_t lx = pts[i][0], ly = pts[i][1];
      int16_t px = 0, py = 0;
      canvasToPhys(r, lx, ly, px, py, 480);
      rotTouch(pos, px, py, 480);
      CHECK_EQ((int)px, (int)lx);
      CHECK_EQ((int)py, (int)ly);
    }
  }
}

TEST(rotation, touch_composicao_4x90_e_inversoes) {
  int16_t x = 10, y = 40;
  for (int i = 0; i < 4; i++) rotTouch(CHARGER_TOP, x, y, 480);
  CHECK_EQ((int)x, 10);
  CHECK_EQ((int)y, 40);

  // Em cima (+90) + Embaixo (-90) = identidade
  x = 123; y = 321;
  rotTouch(CHARGER_TOP, x, y, 480);
  rotTouch(CHARGER_BOTTOM, x, y, 480);
  CHECK_EQ((int)x, 123);
  CHECK_EQ((int)y, 321);

  // Esquerda (180) + Esquerda (180) = identidade
  x = 77; y = 410;
  rotTouch(CHARGER_LEFT, x, y, 480);
  rotTouch(CHARGER_LEFT, x, y, 480);
  CHECK_EQ((int)x, 77);
  CHECK_EQ((int)y, 410);
}

TEST(rotation, touch_clamp_fora_da_tela) {
  int16_t x = -10, y = 500;
  rotTouch(CHARGER_RIGHT, x, y, 480);
  CHECK_EQ((int)x, 0);
  CHECK_EQ((int)y, 479);

  x = -5; y = 600;
  rotTouch(CHARGER_TOP, x, y, 480);
  CHECK_EQ((int)x, 479);
  CHECK_EQ((int)y, 479);
}
