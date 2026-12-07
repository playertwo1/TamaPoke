// Fase 10.E fatia 4: golpes que cambian los atributos de quien los lanza tras causar dano.
#include "framework.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../battle_moveset.h"
#include "../battle_pick.h"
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

TEST(selfstage, tabla_de_los_seis_golpes) {
  struct { const char* n; int stat, d; } t[] = {{"Overheat", 2, -2}, {"Leaf Storm", 2, -2}, {"Hammer Arm", 4, -1},
                                                 {"Ice Hammer", 4, -1}, {"Power-Up Punch", 0, 1}, {"Rapid Spin", 4, 1}};
  CHECK_EQ(BSELF_COUNT, 24);
  CHECK(BSELF_COUNT >= 6);
  for (auto& x : t) {
    const BMoveId m = idxDe(x.n);
    CHECK(m >= BMOVE_LEGACY && (BMOVES[m].fl & BMF_SELF));
    int found = 0;
    for (int i = 0; i < BSELF_COUNT; ++i)
      if (BSELF[i].move == m) { ++found; for (int s = 0; s < 5; ++s) CHECK_EQ((int)BSELF[i].d[s], s == x.stat ? x.d : 0); }
    CHECK_EQ(found, 1);
    CHECK(battlePickEffectStr(m) != STR_COUNT);
  }
}

TEST(selfstage, el_golpe_que_entra_cambia_el_estadio_sin_gastar_rng_y_con_tope) {
  const BMoveId m = idxDe("Overheat"), ref = idxDe("Flamethrower");
  BattleState a = duelo(), b = duelo();
  BattleLog la = {}, lb = {};
  battleAttack(a, la, {0, 3, EFF_NONE, 0, 200, 0, m});
  battleAttack(b, lb, {0, 3, EFF_NONE, 0, 200, 0, ref});
  CHECK_EQ(a.rng, b.rng);
  CHECK_EQ((int)battleSlot(a, 0).stage[2], -2);
  CHECK_EQ(count(la, BE_STAGE), 1);
  BattleLog l2 = {};
  battleAttack(a, l2, {0, 3, EFF_NONE, 0, 200, 0, m});  // ya en el tope: no cambia ni emite
  CHECK_EQ((int)battleSlot(a, 0).stage[2], -2);
  CHECK_EQ(count(l2, BE_STAGE), 0);
  BattleState c = duelo();
  BattleLog l3 = {};
  battleAttack(c, l3, {0, 3, EFF_NONE, 0, 200, 0, idxDe("Power-Up Punch")});
  CHECK_EQ((int)battleSlot(c, 0).stage[0], 1);
}

TEST(selfstage, el_golpe_que_falla_no_cambia_y_lo_automatico_no_los_usa) {
  BattleState s = duelo();
  BattleLog log = {};
  battleSlot(s, 3).protectT = 1;  // Proteger: el golpe no entra
  battleAttack(s, log, {0, 3, EFF_NONE, 0, 200, 0, idxDe("Hammer Arm")});
  CHECK_EQ((int)battleSlot(s, 0).stage[4], 0);
  for (uint16_t dex = 1; dex <= BATTLE_COUNT; dex += 3) {
    BMoveId a[4];
    battleAutoMoves(dex, 100, 0, a);
    for (int k = 0; k < 4; ++k) CHECK(a[k] == BATTLE_MOVE_STD || !(BMOVES[a[k]].fl & BMF_SELF));
  }
}
