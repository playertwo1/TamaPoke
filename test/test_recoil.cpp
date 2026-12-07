// Fase 10.E fatia 2: golpes con recuo (% del dano causado), BE_RECOIL, replay y que el automatico no los use.
#include "framework.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../battle_moveset.h"
#include "../battle_replay.h"
#include <cstring>

namespace {
BMoveId idxDe(const char* n) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], n)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + n);
  return BATTLE_MOVE_STD;
}
BattleMon mon(uint8_t t) {
  BattleMon m = {};
  m.dex = 6; m.lv = 50;
  m.hp = m.maxHp = 300;
  for (uint16_t& st : m.st) st = 120;
  m.type1 = t; m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  return m;
}
BattleState duelo() {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = 17;
  battleSlot(s, 0) = mon(TY_NORMAL);
  battleSlot(s, 3) = mon(TY_NORMAL);
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 3000;
  return s;
}
int count(const BattleLog& l, uint8_t t) { int n = 0; for (uint16_t i = 0; i < l.n; ++i) n += l.ev[i].type == t; return n; }
}  // namespace

TEST(recoil, los_diez_golpes_con_su_porcentaje_y_sin_efecto_de_estado) {
  struct { const char* n; int pct; } t[] = {{"Take Down", 25}, {"Double-Edge", 33}, {"Submission", 25}, {"Volt Tackle", 33},
    {"Flare Blitz", 33}, {"Brave Bird", 33}, {"Wood Hammer", 33}, {"Head Smash", 50}, {"Wild Charge", 25}, {"Wave Crash", 33}};
  for (auto& x : t) {
    const BMoveId m = idxDe(x.n);
    CHECK(m >= BMOVE_LEGACY);
    CHECK_EQ(battleRecoilPct(m), x.pct);
    CHECK(BMOVES[m].cat < 2 && BMOVES[m].power > 0);
  }
  CHECK_EQ(battleRecoilPct(idxDe("Flamethrower")), 0);
  CHECK_EQ(battleRecoilPct(BATTLE_MOVE_STD), 0);
}

TEST(recoil, el_golpe_con_recuo_quita_el_porcentaje_del_dano_causado) {
  const BMoveId m = idxDe("Double-Edge");
  BattleState s = duelo();
  BattleLog log = {};
  const int before = battleSlot(s, 3).hp;
  battleAttack(s, log, {0, 3, EFF_NONE, 0, 200, 0, m});
  const int dealt = before - battleSlot(s, 3).hp;
  CHECK(dealt > 0);
  CHECK_EQ(count(log, BE_RECOIL), 1);
  CHECK_EQ(battleSlot(s, 0).hp, 300 - dealt * 33 / 100);
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_RECOIL) {
      CHECK_EQ((int)(log.ev[i].actor & 15), 0);
      CHECK_EQ((int)log.ev[i].value, (int)battleHpValue(battleSlot(s, 0)));
    }
}

TEST(recoil, el_golpe_sin_recuo_no_emite_y_el_recuo_no_gasta_rng) {
  BattleState a = duelo(), b = duelo();
  BattleLog la = {}, lb = {};
  battleAttack(a, la, {0, 3, EFF_NONE, 0, 200, 0, idxDe("Flamethrower")});
  CHECK_EQ(count(la, BE_RECOIL), 0);
  battleAttack(b, lb, {0, 3, EFF_NONE, 0, 200, 0, idxDe("Double-Edge")});
  CHECK_EQ(a.rng, b.rng);  // mismo gasto de rng: el recuo no tira
}

TEST(recoil, el_recuo_puede_derribar_al_atacante_y_el_replay_lo_ve) {
  const BMoveId m = idxDe("Head Smash");
  BattleState s = duelo();
  battleSlot(s, 0).hp = 5;
  battleSlot(s, 0).st[4] = 300;
  BattleLog log = {};
  battleAttack(s, log, {0, 3, EFF_NONE, 0, 200, 0, m});
  CHECK_EQ((int)battleSlot(s, 0).hp, 0);
  CHECK_EQ(count(log, BE_RECOIL), 1);
  bool present[6] = {true, false, false, true, false, false};
  Replay r;
  replayInit(r, log, present);
  uint16_t head;
  int actions = 0;
  while (replayNext(r, head)) ++actions;
  CHECK_EQ(actions, 1);  // el recuo va pegado a la accion del golpe
  CHECK_EQ((int)r.view.hp[0], 0);
}

TEST(recoil, lo_automatico_nunca_elige_un_golpe_de_recuo) {
  for (uint16_t dex = 1; dex <= BATTLE_COUNT; dex += 3) {
    BMoveId a[4];
    battleAutoMoves(dex, 100, 0, a);
    for (int k = 0; k < 4; ++k) CHECK_EQ(battleRecoilPct(a[k]), 0);
  }
}
