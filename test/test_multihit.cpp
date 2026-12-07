// Fase 10.E fatia 3: golpes multiples (2 fijos o 2..5): dano por acerto, BE_HITS, una sola tirada extra, replay.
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
BattleMon mon() {
  BattleMon m = {};
  m.dex = 6; m.lv = 50;
  m.hp = m.maxHp = 300;
  for (uint16_t& st : m.st) st = 120;
  m.type1 = TY_NORMAL; m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  return m;
}
BattleState duelo(uint32_t seed) {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = seed;
  battleSlot(s, 0) = mon();
  battleSlot(s, 3) = mon();
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 3000;
  return s;
}
int hitsOf(const BattleLog& l) { for (uint16_t i = 0; i < l.n; ++i) if (l.ev[i].type == BE_HITS) return l.ev[i].value; return 0; }
}  // namespace

TEST(multihit, los_21_golpes_con_su_numero_de_acertos) {
  const char* fijos[] = {"Double Kick", "Twineedle", "Bonemerang", "Double Hit", "Dual Chop", "Gear Grind", "Dual Wingbeat"};
  const char* rango[] = {"Double Slap", "Comet Punch", "Fury Attack", "Pin Missile", "Spike Cannon", "Barrage", "Fury Swipes", "Bone Rush",
                         "Arm Thrust", "Bullet Seed", "Icicle Spear", "Rock Blast", "Tail Slap", "Water Shuriken"};
  for (const char* n : fijos) { const BMoveId m = idxDe(n); CHECK(m >= BMOVE_LEGACY); CHECK(BMOVES[m].fl & BMF_HITS_2); CHECK(!(BMOVES[m].fl & BMF_HITS_2_5)); }
  for (const char* n : rango) { const BMoveId m = idxDe(n); CHECK(m >= BMOVE_LEGACY); CHECK(BMOVES[m].fl & BMF_HITS_2_5); }
  CHECK(!(BMOVES[idxDe("Flamethrower")].fl & (BMF_HITS_2 | BMF_HITS_2_5)));
}

TEST(multihit, el_fijo_hace_dos_acertos_y_el_dano_es_la_suma_sin_tirada_extra) {
  const BMoveId m = idxDe("Double Kick"), ref = idxDe("Flamethrower");
  BattleState a = duelo(17), b = duelo(17);
  BattleLog la = {}, lb = {};
  battleAttack(a, la, {0, 3, EFF_NONE, 0, 200, 0, m});
  battleAttack(b, lb, {0, 3, EFF_NONE, 0, 200, 0, ref});
  CHECK_EQ(hitsOf(la), 2);
  CHECK_EQ(a.rng, b.rng);  // el fijo no gasta rng de mas
  const int dealt = 3000 - battleSlot(a, 3).hp;
  BattleMon at = mon();
  at.move = m;
  const BattleMon df = mon();
  CHECK(dealt >= 2 * battleDamage(at, df, false, 85));
  CHECK(dealt <= 2 * battleDamage(at, df, false, 100) * 3 / 2 + 2);
}

TEST(multihit, el_rango_gasta_una_tirada_y_reparte_2_3_4_5) {
  const BMoveId m = idxDe("Fury Swipes"), ref = idxDe("Flamethrower");
  int cnt[6] = {};
  for (uint32_t seed = 1; seed <= 400; ++seed) {
    BattleState a = duelo(seed), b = duelo(seed);
    BattleLog la = {}, lb = {};
    battleAttack(a, la, {0, 3, EFF_NONE, 0, 200, 0, m});
    battleAttack(b, lb, {0, 3, EFF_NONE, 0, 200, 0, ref});
    const int h = hitsOf(la);
    if (!h) continue;  // fallo (precision 80 %)
    CHECK(h >= 2 && h <= 5);
    ++cnt[h];
  }
  CHECK(cnt[2] > cnt[4] && cnt[3] > cnt[5]);
  CHECK(cnt[5] > 0);
  // misma seed: la tirada extra mueve el rng exactamente una vez mas
  BattleState a = duelo(17), b = duelo(17);
  BattleLog la = {}, lb = {};
  battleAttack(a, la, {0, 3, EFF_NONE, 0, 200, 0, m});
  battleAttack(b, lb, {0, 3, EFF_NONE, 0, 200, 0, ref});
  if (hitsOf(la)) { uint32_t r = b.rng; battleRandom(r); CHECK_EQ(a.rng, r); }
}

TEST(multihit, replay_pega_los_acertos_a_la_accion_y_lo_automatico_no_los_usa) {
  BattleState s = duelo(17);
  BattleLog log = {};
  battleAttack(s, log, {0, 3, EFF_NONE, 0, 200, 0, idxDe("Double Kick")});
  bool present[6] = {true, false, false, true, false, false};
  Replay r;
  replayInit(r, log, present);
  uint16_t head;
  int actions = 0;
  while (replayNext(r, head)) ++actions;
  CHECK_EQ(actions, 1);
  for (uint16_t dex = 1; dex <= BATTLE_COUNT; dex += 3) {
    BMoveId a[4];
    battleAutoMoves(dex, 100, 0, a);
    for (int k = 0; k < 4; ++k) CHECK(a[k] == BATTLE_MOVE_STD || !(BMOVES[a[k]].fl & (BMF_HITS_2 | BMF_HITS_2_5)));
  }
}
