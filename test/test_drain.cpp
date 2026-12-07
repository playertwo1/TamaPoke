// Fase 10.E fatia 5: golpes de dreno (curan la mitad del dano causado).
#include "framework.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../battle_moveset.h"
#include "../battle_pick.h"
#include "../battle_replay.h"
#include <cstring>

namespace {
BMoveId idxDe(const char* n) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], n)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + n);
  return BATTLE_MOVE_STD;
}
BattleMon mon() {
  BattleMon m = {};
  m.dex = 6; m.lv = 50;
  m.hp = m.maxHp = 300;
  for (uint16_t& st : m.st) st = 120;
  m.type1 = TY_NORMAL; m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  return m;
}
BattleState duelo() {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = 17;
  battleSlot(s, 0) = mon();
  battleSlot(s, 3) = mon();
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 3000;
  return s;
}
int count(const BattleLog& l, uint8_t t) { int n = 0; for (uint16_t i = 0; i < l.n; ++i) n += l.ev[i].type == t; return n; }
}  // namespace

TEST(drain, los_cuatro_golpes_estan_marcados) {
  for (const char* n : {"Leech Life", "Horn Leech", "Drain Punch", "Parabolic Charge"}) {
    const BMoveId m = idxDe(n);
    CHECK(m >= BMOVE_LEGACY && (BMOVES[m].fl & BMF_DRAIN));
    CHECK(battlePickEffectStr(m) != STR_COUNT);
  }
  CHECK(!(BMOVES[idxDe("Giga Drain")].fl & BMF_DRAIN));  // el antiguo sigue siendo dano puro
}

TEST(drain, cura_la_mitad_del_dano_sin_pasar_del_maximo_y_sin_gastar_rng) {
  const BMoveId m = idxDe("Drain Punch"), ref = idxDe("Flamethrower");
  BattleState a = duelo(), b = duelo();
  battleSlot(a, 0).hp = 100;
  BattleLog la = {}, lb = {};
  const int before = battleSlot(a, 3).hp;
  battleAttack(a, la, {0, 3, EFF_NONE, 0, 200, 0, m});
  battleAttack(b, lb, {0, 3, EFF_NONE, 0, 200, 0, ref});
  CHECK_EQ(a.rng, b.rng);
  const int dealt = before - battleSlot(a, 3).hp;
  CHECK(dealt > 0);
  const int heal = dealt / 2 ? dealt / 2 : 1;
  CHECK_EQ((int)battleSlot(a, 0).hp, std::min(300, 100 + heal));
  CHECK_EQ(count(la, BE_HEAL), 1);
  // con la vida llena no cura ni emite
  BattleState c = duelo();
  BattleLog lc = {};
  battleAttack(c, lc, {0, 3, EFF_NONE, 0, 200, 0, m});
  CHECK_EQ((int)battleSlot(c, 0).hp, 300);
  CHECK_EQ(count(lc, BE_HEAL), 0);
}

TEST(drain, replay_ve_la_cura_y_el_golpe_bloqueado_no_cura) {
  BattleState s = duelo();
  battleSlot(s, 0).hp = 50;
  BattleLog log = {};
  battleAttack(s, log, {0, 3, EFF_NONE, 0, 200, 0, idxDe("Horn Leech")});
  bool present[6] = {true, false, false, true, false, false};
  Replay r;
  replayInit(r, log, present);
  uint16_t head;
  int actions = 0;
  while (replayNext(r, head)) ++actions;
  CHECK_EQ(actions, 1);
  CHECK_EQ((int)r.view.hp[0], (int)battleHpValue(battleSlot(s, 0)));
  BattleState p = duelo();
  battleSlot(p, 0).hp = 50;
  battleSlot(p, 3).protectT = 1;
  BattleLog lp = {};
  battleAttack(p, lp, {0, 3, EFF_NONE, 0, 200, 0, idxDe("Horn Leech")});
  CHECK_EQ((int)battleSlot(p, 0).hp, 50);
  for (uint16_t dex = 1; dex <= BATTLE_COUNT; dex += 3) {
    BMoveId a[4];
    battleAutoMoves(dex, 100, 0, a);
    for (int k = 0; k < 4; ++k) CHECK(a[k] == BATTLE_MOVE_STD || !(BMOVES[a[k]].fl & BMF_DRAIN));
  }
}
