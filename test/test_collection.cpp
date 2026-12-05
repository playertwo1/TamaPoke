// Fase 9.B: bonus de coleccion por tipo (collection.h) y su efecto en los atributos de lucha.
#include "framework.h"
#include "../battle.h"
#include <vector>

namespace {
// n especies distintas de tipo principal t (de la tabla de lucha)
std::vector<int16_t> speciesOfType(uint8_t t, int n) {
  std::vector<int16_t> v;
  for (int16_t d = 1; d <= BATTLE_COUNT && (int)v.size() < n; ++d)
    if (battleType1(d) == t) v.push_back(d);
  return v;
}
}  // namespace

TEST(collection, escalones) {
  CHECK_EQ(colTenths(0), 0);
  CHECK_EQ(colTenths(2), 0);
  CHECK_EQ(colTenths(3), 10);
  CHECK_EQ(colTenths(5), 10);
  CHECK_EQ(colTenths(6), 20);
  CHECK_EQ(colTenths(9), 35);
  CHECK_EQ(colTenths(11), 35);
  CHECK_EQ(colTenths(12), 50);
  CHECK_EQ(colTenths(30), 50);
}

TEST(collection, aplica_redondeo_y_minimo) {
  CHECK_EQ(colApply(100, 0), 100);   // sin bonus no cambia
  CHECK_EQ(colApply(200, 50), 210);  // 5 % de 200
  CHECK_EQ(colApply(100, 35), 103);  // 3,5 % de 100 = 3,5 -> 3 (hacia abajo)
  CHECK_EQ(colApply(10, 10), 11);    // 0,1 -> minimo +1
  CHECK_EQ(colApply(1, 10), 2);
}

TEST(collection, cuenta_por_tipo_y_nivel) {
  const auto fire = speciesOfType(TY_FIRE, 12);
  CHECK_EQ((int)fire.size(), 12);
  int16_t dex[12];
  uint16_t lv[12];
  for (int i = 0; i < 12; ++i) { dex[i] = fire[i]; lv[i] = 10; }
  uint8_t n[TY_COUNT];
  colCount(n, dex, lv, 12);
  CHECK_EQ(n[TY_FIRE], 12);
  CHECK_EQ(colBonusOf(n, fire[0]), 50);
  lv[0] = 9;  // uno por debajo del nivel minimo no cuenta
  colCount(n, dex, lv, 12);
  CHECK_EQ(n[TY_FIRE], 11);
  CHECK_EQ(colBonusOf(n, fire[1]), 35);
  colCount(n, dex, lv, 0);  // granja vacia: nada
  CHECK_EQ(n[TY_FIRE], 0);
  CHECK_EQ(colBonusOf(n, fire[1]), 0);
}

TEST(collection, dos_tipos_el_mayor) {
  // una especie de dos tipos: gana el bonus mayor de los dos
  for (int16_t d = 1; d <= BATTLE_COUNT; ++d) {
    const uint8_t t1 = battleType1(d), t2 = battleType2(d);
    if (t2 >= TY_COUNT || t1 >= TY_COUNT || t1 == t2) continue;
    uint8_t n[TY_COUNT] = {};
    n[t1] = 3;
    n[t2] = 9;
    CHECK_EQ(colBonusOf(n, d), 35);
    n[t1] = 12;
    CHECK_EQ(colBonusOf(n, d), 50);
    return;
  }
  CHECK(false);
}

TEST(collection, sin_coleccion_nada_cambia) {
  for (int16_t d : {1, 4, 25, 150, 384, 1000}) {
    Athlete a = athleteOf(d);
    uint16_t st0[5], st1[5];
    a.col = 0;
    const uint16_t hp0 = battleStatsOf(a, 50, st0);
    Athlete b = a;  // el mismo atleta, el campo por defecto
    const uint16_t hp1 = battleStatsOf(b, 50, st1);
    CHECK_EQ(hp0, hp1);
    for (int i = 0; i < 5; ++i) CHECK_EQ(st0[i], st1[i]);
  }
}

TEST(collection, con_coleccion_suben_los_seis) {
  Athlete a = athleteOf(150);
  uint16_t st0[5], st1[5];
  const uint16_t hp0 = battleStatsOf(a, 50, st0);
  a.col = 50;
  const uint16_t hp1 = battleStatsOf(a, 50, st1);
  CHECK(hp1 > hp0);
  CHECK(hp1 <= hp0 + hp0 * 5 / 100 + 1);
  for (int i = 0; i < 5; ++i) { CHECK(st1[i] > st0[i]); CHECK(st1[i] <= st0[i] + st0[i] * 5 / 100 + 1); }
}
