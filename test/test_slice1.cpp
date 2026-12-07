// Fase 10.E fatia 1: golpes de dano puro al FIN del catalogo; lo automatico no cambia, el jugador los elige.
#include "framework.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../battle_moveset.h"
#include "../battle_pick.h"

TEST(slice1, catalogo_crece_al_fin_y_los_162_primeros_no_se_mueven) {
  CHECK_EQ(BMOVE_COUNT, 920);
  CHECK(BMOVE_COUNT > BMOVE_LEGACY);
  CHECK_EQ(BMOVE_LEGACY, 162);
  CHECK_STREQ(BMOVE_NAME_EN[161], "Psychic Terrain");
  for (int i = BMOVE_LEGACY; i < 312; ++i) {
    const BMove &m = BMOVES[i];
    CHECK(m.cat < 2);          // fatia 1: solo dano
    CHECK(m.power > 0);
    CHECK_EQ((int)m.eff, 255);  // sin efecto de estado
    CHECK_EQ((int)(m.fl & BMF_RECHARGE), 0);
    CHECK_EQ(i >= 271 && i < 281, battleRecoilPct(i) > 0);  // 271..280 fatia 2 con recuo; el resto no
    CHECK_EQ(i >= 281 && i < 302, (m.fl & (BMF_HITS_2 | BMF_HITS_2_5)) != 0);  // 281..301 fatia 3 multigolpe
    CHECK_EQ(i >= 302 && i < 308, (m.fl & BMF_SELF) != 0);  // 302..307 fatia 4 autoajuste
    CHECK_EQ(i >= 308 && i < 312, (m.fl & BMF_DRAIN) != 0);  // 308..311 fatia 5 dreno
    CHECK(m.prio >= 0);
  }
}

TEST(slice1, lo_automatico_no_usa_golpes_nuevos) {
  for (uint16_t dex = 1; dex <= BATTLE_COUNT; dex += 7) {
    for (uint16_t lv : {5, 30, 60, 100}) {
      BMoveId l[40], a[4];
      const int n = battleLearned(dex, lv, l);
      for (int i = 0; i < n; ++i) CHECK(l[i] < BMOVE_LEGACY);
      battleAutoMoves(dex, lv, 0, a);
      for (int k = 0; k < 4; ++k) CHECK(a[k] == BATTLE_MOVE_STD || a[k] < BMOVE_LEGACY);
    }
  }
}

TEST(slice1, el_jugador_ve_y_puede_elegir_un_golpe_nuevo_aprendido) {
  int found = 0;
  for (uint16_t dex = 1; dex <= BATTLE_COUNT && !found; ++dex) {
    BMoveId all[40];
    const int n = battleLearned(dex, 100, all, true);
    for (int i = 0; i < n; ++i) {
      if (all[i] < BMOVE_LEGACY) continue;
      BMoveId cur[4];
      battleAutoMoves(dex, 100, 0, cur);
      cur[1] = BATTLE_MOVE_STD;
      CHECK(battlePickCanApply(dex, 100, cur, 1, all[i], 0));
      CHECK(!battlePickCanApply(dex, 1, cur, 1, all[i], 0) || battleMoveLearnLevel(dex, all[i]) <= 1);
      BMoveId res[4];
      BMoveId saved[4] = {BMoveId(all[i] + 1), 0, 0, 0};
      battleResolveMoves(dex, 100, saved, 0, res);
      CHECK_EQ((int)res[0], (int)all[i]);
      found = 1;
      break;
    }
  }
  CHECK(found);
}
