#include "framework.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include <cstring>

namespace {

BMoveId findMoveByName(const char* name) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], name)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + name);
  return BATTLE_MOVE_STD;
}

BattleMon makeMon(uint8_t type1 = TY_NORMAL, uint16_t hp = 200) {
  BattleMon m = {};
  m.dex = 6;
  m.lv = 50;
  m.hp = m.maxHp = hp;
  for (uint16_t& st : m.st) st = 100;
  m.type1 = type1;
  m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  return m;
}

}  // namespace

TEST(backline, dois_ou_um_na_frente_vivos_reduz_acc_a_60_pct_e_zero_vivos_volta_a_100_pct) {
  BattleSide defSide = {};
  defSide.mon[0] = makeMon();
  defSide.mon[1] = makeMon();
  defSide.mon[2] = makeMon();

  // (a) 2 vivos na frente -> slot 2 sofre penalidade de 60/100 (-40% precisao)
  CHECK_EQ(battleBacklineAcc(100, defSide, 2), 60);
  CHECK_EQ(battleBacklineAcc(90, defSide, 2), 54);
  CHECK_EQ(battleBacklineAcc(80, defSide, 2), 48);
  CHECK_EQ(battleBacklineAcc(1, defSide, 2), 1);

  // Slots da frente (0 e 1) e golpes que nunca erram (acc == 0) nao sofrem penalidade
  CHECK_EQ(battleBacklineAcc(100, defSide, 0), 100);
  CHECK_EQ(battleBacklineAcc(100, defSide, 1), 100);
  CHECK_EQ(battleBacklineAcc(0, defSide, 2), 0);

  // (b) Apenas 1 vivo na frente (slot 0 ou slot 1) -> ainda 60%
  defSide.mon[0].hp = 0;
  CHECK_EQ(battleBacklineAcc(100, defSide, 2), 60);
  CHECK_EQ(battleBacklineAcc(90, defSide, 2), 54);

  defSide.mon[0].hp = 200;
  defSide.mon[1].hp = 0;
  CHECK_EQ(battleBacklineAcc(100, defSide, 2), 60);
  CHECK_EQ(battleBacklineAcc(80, defSide, 2), 48);

  // (c) Ambos da frente desmaiados -> volta a 100% da precisao original
  defSide.mon[0].hp = 0;
  defSide.mon[1].hp = 0;
  CHECK_EQ(battleBacklineAcc(100, defSide, 2), 100);
  CHECK_EQ(battleBacklineAcc(90, defSide, 2), 90);
  CHECK_EQ(battleBacklineAcc(80, defSide, 2), 80);
  CHECK_EQ(battleBacklineAcc(0, defSide, 2), 0);
}

TEST(backline, golpe_que_nunca_erra_e_ataque_no_proprio_lado_nao_sofrem_penalidade) {
  const BMoveId neverMiss = findMoveByName("Aerial Ace");
  const BMoveId acc100 = findMoveByName("Flamethrower");
  CHECK_EQ((int)BMOVES[neverMiss].acc, 0);
  CHECK_EQ((int)BMOVES[acc100].acc, 100);

  int missesNeverMissBack = 0, missesNeverMissFront = 0, missesSelfSide = 0;
  for (uint32_t seed = 1; seed <= 200; ++seed) {
    // Golpe acc == 0 contra slot 5 com frente viva nao sofre penalidade de backline (mesma taxa que frente)
    BattleState back = {};
    back.winner = BATTLE_ONGOING;
    back.rng = seed;
    battleSlot(back, 0) = makeMon(TY_FLYING, 500);
    battleSlot(back, 0).move = neverMiss;
    battleSlot(back, 3) = makeMon(TY_NORMAL, 500);
    battleSlot(back, 4) = makeMon(TY_NORMAL, 500);
    battleSlot(back, 5) = makeMon(TY_NORMAL, 500);
    BattleLog logBack = {};
    battleAttackAt(back, logBack, 0, 5);
    for (uint16_t i = 0; i < logBack.n; ++i) missesNeverMissBack += logBack.ev[i].type == BE_MISS;

    BattleState front = {};
    front.winner = BATTLE_ONGOING;
    front.rng = seed;
    battleSlot(front, 0) = makeMon(TY_FLYING, 500);
    battleSlot(front, 0).move = neverMiss;
    battleSlot(front, 3) = makeMon(TY_NORMAL, 500);
    battleSlot(front, 4) = makeMon(TY_NORMAL, 500);
    battleSlot(front, 5) = makeMon(TY_NORMAL, 500);
    BattleLog logFront = {};
    battleAttackAt(front, logFront, 0, 3);
    for (uint16_t i = 0; i < logFront.n; ++i) missesNeverMissFront += logFront.ev[i].type == BE_MISS;

    // Ataque no proprio lado (slot 0 -> slot 2) com frente viva: nao sofre penalidade
    BattleState self = {};
    self.winner = BATTLE_ONGOING;
    self.rng = seed;
    battleSlot(self, 0) = makeMon(TY_FIRE, 500);
    battleSlot(self, 0).move = acc100;
    battleSlot(self, 1) = makeMon(TY_NORMAL, 500);
    battleSlot(self, 2) = makeMon(TY_NORMAL, 500);
    battleSlot(self, 3) = makeMon(TY_NORMAL, 500);
    BattleLog selfLog = {};
    battleAttackAt(self, selfLog, 0, 2);
    for (uint16_t i = 0; i < selfLog.n; ++i) missesSelfSide += selfLog.ev[i].type == BE_MISS;
  }
  CHECK_EQ(missesNeverMissBack, missesNeverMissFront);
  CHECK_EQ(missesSelfSide, 0);
}

TEST(backline, luta_real_mostra_significativamente_mais_desvios_no_slot_2_enquanto_frente_vive) {
  // (d) Luta real 3v3 via battleRun: slot 5 (backline) tem fraqueza 4x ao atacante para atrair o foco
  // mesmo quando a frente (slots 3 e 4) esta viva; comparamos com a frente ja desmaiada.
  const BMoveId flamethrower = findMoveByName("Flamethrower");  // acc 100, especial
  const BMoveId tackle = findMoveByName("Tackle");
  CHECK_EQ((int)BMOVES[flamethrower].acc, 100);

  int hitsBackAlive = 0, missesBackAlive = 0;
  int hitsBackDead = 0, missesBackDead = 0;

  for (uint32_t seed = 1; seed <= 200; ++seed) {
    for (bool frontAlive : {true, false}) {
      BattleState s = {};
      s.winner = BATTLE_ONGOING;
      s.rng = seed;
      battleSlot(s, 0) = makeMon(TY_FIRE, 600);
      battleSlot(s, 0).st[2] = 130;
      battleSlot(s, 0).moves[0] = flamethrower;

      // Frente resistente ao fogo (Agua/Pedra) e slot 2 (5) fraco 4x (Planta/Gelo) para ser alvo na luta real
      battleSlot(s, 3) = makeMon(TY_WATER, frontAlive ? 600 : 0);
      battleSlot(s, 4) = makeMon(TY_WATER, frontAlive ? 600 : 0);
      battleSlot(s, 3).moves[0] = tackle;
      battleSlot(s, 4).moves[0] = tackle;

      battleSlot(s, 5) = makeMon(TY_GRASS, 600);
      battleSlot(s, 5).type2 = TY_ICE;
      battleSlot(s, 5).moves[0] = tackle;

      BattleLog log = {};
      battleRun(s, log);
      for (uint16_t i = 0; i < log.n; ++i) {
        const BattleEvent& e = log.ev[i];
        const int actor = e.actor & 15;
        const int target = e.actor >> 4;
        if (actor != 0 || target != 5) continue;
        if (e.type == BE_MISS) {
          if (frontAlive) ++missesBackAlive;
          else ++missesBackDead;
        } else if (e.type >= BE_ATTACK && e.type < BE_HEAL) {
          if (frontAlive) ++hitsBackAlive;
          else ++hitsBackDead;
        }
      }
    }
  }
  const int totalAlive = hitsBackAlive + missesBackAlive;
  const int totalDead = hitsBackDead + missesBackDead;
  CHECK(totalAlive >= 200);
  CHECK(totalDead >= 200);
  // Com frente viva (~40% desvios), sem frente (0% desvios com golpe acc 100)
  CHECK(missesBackAlive * 100 >= totalAlive * 30);
  CHECK_EQ(missesBackDead, 0);
}
