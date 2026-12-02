#include "framework.h"
#include "../battle_data.h"
#include "../sport.h"

TEST(battle_data, las_tablas_caben_en_flash) {
  static_assert(BATTLE_COUNT == DEX_COUNT);
  CHECK(sizeof(BATTLE_TBL) + sizeof(TYPE_CHART) + sizeof(TYPE_DEFAULT_SUPPORT) < 16 * 1024);
}

TEST(battle_data, lee_los_datos_de_especie) {
  CHECK_EQ(battleType1(6), TY_FIRE);
  CHECK_EQ(battleType2(6), TY_FLYING);
  CHECK_EQ(battleBase(6, BATTLE_SPE), 100);
  CHECK_EQ(battleSupport(35), EFF_REDIRECT);
  CHECK_EQ(battlePassive(130), EFF_INTIMIDATE);
  CHECK_EQ(battlePassive(127), EFF_MOXIE);
  CHECK_EQ(battleSupport(437), EFF_TRICK_ROOM);
  CHECK_EQ(battleType2(25), BATTLE_TYPE_NONE);
}

TEST(battle_data, consulta_eficacia_y_soporte_por_tipo) {
  CHECK_EQ(battleTypeEffectiveness(TY_FIRE, TY_GRASS), 3);
  CHECK_EQ(battleTypeEffectiveness(TY_GRASS, TY_FIRE), 1);
  CHECK_EQ(battleDefaultSupport(TY_GHOST), EFF_INTIMIDATE);
}
