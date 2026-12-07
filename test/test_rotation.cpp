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
  CHECK_EQ((int)rotMadctl(CHARGER_RIGHT), 0x00);
  CHECK_EQ((int)rotMadctl(CHARGER_BOTTOM), 0x60);
  CHECK_EQ((int)rotMadctl(CHARGER_LEFT), 0xC0);
  CHECK_EQ((int)rotMadctl(CHARGER_TOP), 0xA0);
  CHECK_EQ((int)rotMadctl(42), 0x00);
}

TEST(rotation, touch_quatro_cantos_e_ponto_assimetrico) {
  // Ponto assimetrico (10, 40) em 480x480
  int16_t x = 10, y = 40;
  rotTouch(CHARGER_RIGHT, x, y, 480);
  CHECK_EQ((int)x, 10);
  CHECK_EQ((int)y, 40);

  x = 10; y = 40;
  rotTouch(CHARGER_BOTTOM, x, y, 480);
  CHECK_EQ((int)x, 40);
  CHECK_EQ((int)y, 469);

  x = 10; y = 40;
  rotTouch(CHARGER_LEFT, x, y, 480);
  CHECK_EQ((int)x, 469);
  CHECK_EQ((int)y, 439);

  x = 10; y = 40;
  rotTouch(CHARGER_TOP, x, y, 480);
  CHECK_EQ((int)x, 439);
  CHECK_EQ((int)y, 10);

  // 4 cantos em 90 graus (CHARGER_BOTTOM): (x,y) -> (y, 479-x)
  struct Pt { int16_t sx, sy, ex, ey; };
  const Pt corners[4] = {
    {   0,   0,   0, 479 },
    { 479,   0,   0,   0 },
    { 479, 479, 479,   0 },
    {   0, 479, 479, 479 },
  };
  for (int i = 0; i < 4; i++) {
    x = corners[i].sx; y = corners[i].sy;
    rotTouch(CHARGER_BOTTOM, x, y, 480);
    CHECK_EQ((int)x, (int)corners[i].ex);
    CHECK_EQ((int)y, (int)corners[i].ey);
  }
}

TEST(rotation, touch_composicao_4x90_e_inversoes) {
  int16_t x = 10, y = 40;
  for (int i = 0; i < 4; i++) rotTouch(CHARGER_BOTTOM, x, y, 480);
  CHECK_EQ((int)x, 10);
  CHECK_EQ((int)y, 40);

  // 90 + 270 = identidade
  x = 123; y = 321;
  rotTouch(CHARGER_BOTTOM, x, y, 480);
  rotTouch(CHARGER_TOP, x, y, 480);
  CHECK_EQ((int)x, 123);
  CHECK_EQ((int)y, 321);

  // 180 + 180 = identidade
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
  rotTouch(CHARGER_BOTTOM, x, y, 480);
  CHECK_EQ((int)x, 479);
  CHECK_EQ((int)y, 479);
}
