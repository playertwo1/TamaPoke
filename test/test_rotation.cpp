// Testes unitarios de rotation.h (rotSanitize, rotMadctl, rotTouch).
#include "framework.h"
#include "../rotation.h"

TEST(rotation, sanitize_limita_faixa_0_a_3) {
  CHECK_EQ((int)rotSanitize(0), (int)CHARGER_RIGHT);
  CHECK_EQ((int)rotSanitize(1), (int)CHARGER_BOTTOM);
  CHECK_EQ((int)rotSanitize(2), (int)CHARGER_LEFT);
  CHECK_EQ((int)rotSanitize(3), (int)CHARGER_TOP);
  CHECK_EQ((int)rotSanitize(-1), (int)CHARGER_RIGHT);
  CHECK_EQ((int)rotSanitize(4), (int)CHARGER_RIGHT);
  CHECK_EQ((int)rotSanitize(99), (int)CHARGER_RIGHT);
}

TEST(rotation, madctl_valores_co5300) {
  CHECK_EQ((int)rotMadctl(CHARGER_RIGHT), 0x60);
  CHECK_EQ((int)rotMadctl(CHARGER_BOTTOM), 0x00);
  CHECK_EQ((int)rotMadctl(CHARGER_LEFT), 0xA0);
  CHECK_EQ((int)rotMadctl(CHARGER_TOP), 0xC0);
  CHECK_EQ((int)rotMadctl(42), 0x60);
}

TEST(rotation, touch_quatro_cantos_e_ponto_assimetrico) {
  // Ponto assimetrico (10, 40) em 480x480
  int16_t x = 10, y = 40;
  rotTouch(CHARGER_BOTTOM, x, y, 480);  // nativo 0x00 (cabo embaixo)
  CHECK_EQ((int)x, 10);
  CHECK_EQ((int)y, 40);

  x = 10; y = 40;
  rotTouch(CHARGER_RIGHT, x, y, 480);   // 0x60 (cabo a direita): (479-y, x)
  CHECK_EQ((int)x, 439);
  CHECK_EQ((int)y, 10);

  x = 10; y = 40;
  rotTouch(CHARGER_LEFT, x, y, 480);    // 0xA0 (cabo a esquerda): (y, 479-x)
  CHECK_EQ((int)x, 40);
  CHECK_EQ((int)y, 469);

  x = 10; y = 40;
  rotTouch(CHARGER_TOP, x, y, 480);     // 0xC0 (cabo em cima): (479-x, 479-y)
  CHECK_EQ((int)x, 469);
  CHECK_EQ((int)y, 439);

  // 4 cantos em CHARGER_RIGHT (0x60): (x,y) -> (479-y, x)
  struct Pt { int16_t sx, sy, ex, ey; };
  const Pt corners[4] = {
    {   0, 479,   0,   0 },
    {   0,   0, 479,   0 },
    { 479,   0, 479, 479 },
    { 479, 479,   0, 479 },
  };
  for (int i = 0; i < 4; i++) {
    x = corners[i].sx; y = corners[i].sy;
    rotTouch(CHARGER_RIGHT, x, y, 480);
    CHECK_EQ((int)x, (int)corners[i].ex);
    CHECK_EQ((int)y, (int)corners[i].ey);
  }
}

TEST(rotation, touch_composicao_4x90_e_inversoes) {
  int16_t x = 10, y = 40;
  for (int i = 0; i < 4; i++) rotTouch(CHARGER_RIGHT, x, y, 480);
  CHECK_EQ((int)x, 10);
  CHECK_EQ((int)y, 40);

  // Direita (+90) + Esquerda (-90) = identidade
  x = 123; y = 321;
  rotTouch(CHARGER_RIGHT, x, y, 480);
  rotTouch(CHARGER_LEFT, x, y, 480);
  CHECK_EQ((int)x, 123);
  CHECK_EQ((int)y, 321);

  // Em cima (180) + Em cima (180) = identidade
  x = 77; y = 410;
  rotTouch(CHARGER_TOP, x, y, 480);
  rotTouch(CHARGER_TOP, x, y, 480);
  CHECK_EQ((int)x, 77);
  CHECK_EQ((int)y, 410);
}

TEST(rotation, touch_clamp_fora_da_tela) {
  int16_t x = -10, y = 500;
  rotTouch(CHARGER_BOTTOM, x, y, 480);
  CHECK_EQ((int)x, 0);
  CHECK_EQ((int)y, 479);

  x = -5; y = 600;
  rotTouch(CHARGER_LEFT, x, y, 480);
  CHECK_EQ((int)x, 479);
  CHECK_EQ((int)y, 479);
}
