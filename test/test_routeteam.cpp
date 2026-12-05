// Fase 10.A: resolucion del equipo de las Rotas (routeteam.h).
#include "framework.h"
#include "../routeteam.h"

namespace {
const RtCand FARM[] = { {10, 20, false}, {20, 35, true}, {30, 50, false}, {40, 35, true}, {50, 5, false} };
const int N = 5;
}  // namespace

TEST(routeteam, automatico_favoritos_y_luego_mas_nivel) {
  const int16_t none[2] = {0, 0};
  int pick[2];
  CHECK(!rtIsManual(none));
  CHECK_EQ(rtResolve(none, FARM, N, 1, pick), 2);
  CHECK_EQ(pick[0], 1);  // los dos favoritos, en el orden de la lista
  CHECK_EQ(pick[1], 3);
  const RtCand sinFav[] = { {10, 20, false}, {20, 35, false}, {30, 50, false} };
  CHECK_EQ(rtResolve(none, sinFav, 3, 1, pick), 2);
  CHECK_EQ(pick[0], 2);  // el de mas nivel, luego el siguiente
  CHECK_EQ(pick[1], 1);
  const RtCand uno[] = { {10, 20, false} };
  CHECK_EQ(rtResolve(none, uno, 1, 1, pick), 1);
  CHECK_EQ(pick[1], -1);
  CHECK_EQ(rtResolve(none, FARM, 0, 1, pick), 0);
}

TEST(routeteam, elegido_manda_y_no_rellena) {
  int pick[2];
  uint8_t miss;
  int16_t m[2] = {50, 10};  // dos de la granja que no son los favoritos ni los de mas nivel
  CHECK(rtIsManual(m));
  CHECK_EQ(rtResolve(m, FARM, N, 1, pick, &miss), 2);
  CHECK_EQ(pick[0], 4);
  CHECK_EQ(pick[1], 0);
  CHECK_EQ((int)miss, 0);
  int16_t uno[2] = {30, 0};  // solo uno elegido: va solo uno (no exige dos)
  CHECK_EQ(rtResolve(uno, FARM, N, 1, pick, &miss), 1);
  CHECK_EQ(pick[0], 2);
  CHECK_EQ(pick[1], -1);
}

TEST(routeteam, ficha_ausente_se_avisa_y_no_se_sustituye) {
  int pick[2];
  uint8_t miss;
  int16_t m[2] = {99, 20};  // la 99 ya no esta (soltada o evolucionada)
  CHECK_EQ(rtResolve(m, FARM, N, 1, pick, &miss), 1);
  CHECK_EQ(pick[0], 1);
  CHECK_EQ((int)miss, 1);
  CHECK_EQ(rtResolve(m, FARM, 0, 1, pick, &miss), 0);  // sin granja (sin SD): nadie y 2 ausentes
  CHECK_EQ((int)miss, 2);
}

TEST(routeteam, sin_especie_repetida) {
  int pick[2];
  uint8_t miss;
  int16_t dup[2] = {20, 20};
  CHECK_EQ(rtResolve(dup, FARM, N, 1, pick, &miss), 1);  // la segunda repetida se ignora
  CHECK_EQ(pick[0], 1);
  int16_t conCompanero[2] = {20, 30};
  CHECK_EQ(rtResolve(conCompanero, FARM, N, 20, pick, &miss), 1);  // 20 es el companero: no va dos veces
  CHECK_EQ(pick[0], 2);
}
