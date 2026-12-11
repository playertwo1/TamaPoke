// Progressao das 9 regioes (progress.h, docs/battle/PROGRESSAO.md)
#include "framework.h"
#include "../progress.h"
#include "../gyms.h"

TEST(progress, niveis_dos_lideres_sobem_sem_passar_de_100) {
  for (int r = 0; r < MENU_REGIONS; ++r)
    for (int i = 0; i < PROG_FIGHTS; ++i) {
      const int lv = PROG_LEVEL[r][i];
      CHECK(lv >= 1 && lv <= 100);
      if (i) CHECK(lv >= PROG_LEVEL[r][i - 1]);
      if (r) CHECK(lv > PROG_LEVEL[r - 1][i]);
      if (r && i == 0) CHECK(lv >= PROG_LEVEL[r - 1][7]);  // a regiao nova nunca comeca abaixo do ultimo ginasio da anterior
    }
  CHECK_EQ((int)progGymLevel(0, 0), 8);
  CHECK_EQ((int)progGymLevel(77, 99), (int)progGymLevel(0, 7));
  CHECK_EQ((int)progCupLevel(8, 99), 95);
}

TEST(progress, o_ultimo_do_lider_e_o_mais_alto_e_a_liga_e_pareja) {
  CHECK_EQ((int)progSlotLevel(8, 0, false), 6);
  CHECK_EQ((int)progSlotLevel(8, 1, false), 7);
  CHECK_EQ((int)progSlotLevel(8, 2, false), 8);
  CHECK_EQ((int)progSlotLevel(1, 0, false), 1);
  CHECK_EQ((int)progSlotLevel(30, 0, true), 30);
}

// o time (Nv lv, treino 10) contra o ginasio de verdade; o lider nao muda com o time
static double progWin(uint8_t r, uint8_t g, const int16_t team[3], uint16_t lv) {
  const uint16_t lvs[3] = {lv, lv, lv};
  const uint8_t bonds[3] = {};
  const uint8_t diff = gymDifficulty(r, g);
  Athlete a[3], riv[3];
  uint8_t fl[3];
  const BMoveId saved[4] = {};
  for (int i = 0; i < 3; ++i) {
    a[i] = athleteOf(team[i]);
    a[i].trAtk = a[i].trDef = a[i].trSpe = 10;
    athleteApplyMoves(a[i], lv, saved);
    fl[i] = progSlotLevel(progGymLevel(r, g), i, false);
    riv[i] = progGymRival(r, g, i, GYMS[r][g].leader.team[i], diff, fl[i]);
  }
  int w = 0;
  for (int k = 0; k < 200; ++k) {
    static BattleState s;
    static BattleLog log;
    log = {};
    battleGymInit(s, a, lvs, bonds, GYMS[r][g].leader.team, diff, 1000 + k * 7919, fl[2], riv, nullptr, BW_NONE, true, true, -1, fl);
    for (int i = 0; i < 3; ++i) CHECK_EQ((int)battleSlot(s, 3 + i).lv, (int)fl[i]);
    w += battleRun(s, log) == 0;
  }
  return w / 2.0;
}

TEST(progress, treinar_vence_o_lider_que_era_impossivel) {
  const int16_t basico[3] = {4, 16, 25}, medio[3] = {5, 17, 25};  // Charmander/Pidgey/Pikachu e as formas de Nv16+
  const double cedo = progWin(0, 1, basico, 9), certo = progWin(0, 1, basico, 14), forte = progWin(0, 1, medio, 20);
  std::printf("  Misty (Nv%u): time Nv9 %.0f%%, Nv14 %.0f%%, Nv20 %.0f%%\n", progGymLevel(0, 1), cedo, certo, forte);
  CHECK(certo > cedo);
  CHECK(forte >= certo);
  CHECK(certo >= 50.0);
  CHECK(forte >= 90.0);
}

TEST(progress, xp_de_ginasio_usa_o_nivel_do_lider_e_nao_da_para_farmar) {
  CHECK_EQ(progGymXp(20, 20, true, false, XPK_GYM), 360u);   // 9 * 20 * 2
  CHECK_EQ(progGymXp(20, 20, true, true, XPK_GYM), 180u);    // insignia ja ganha: como uma luta de rota
  CHECK_EQ(progGymXp(20, 20, false, false, XPK_GYM), 72u);   // perder: 20 %
  CHECK_EQ(progGymXp(20, 25, true, false, XPK_GYM), 360u);   // ate 5 acima, cheio
  CHECK_EQ(progGymXp(20, 30, true, false, XPK_GYM), 180u);   // 10 acima, metade
  CHECK_EQ(progGymXp(20, 90, true, false, XPK_GYM), 36u);    // muito acima, 10 %
}
