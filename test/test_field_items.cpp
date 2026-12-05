// Fase 9.C: objetos de campo que se llevan: Sombrinha, Cristal de terreno y las 4 Capas del tiempo.
#include "framework.h"
#include "../battle.h"
#include "../pet.h"
#include "../bag.h"

namespace {
BattleMon mon(uint8_t type1, uint8_t held = HELD_NONE) {
  BattleMon m = {};
  m.lv = 50;
  m.hp = m.maxHp = 1000;
  for (uint16_t& st : m.st) st = 300;
  m.type1 = type1;
  m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  m.held = held;
  return m;
}
// golpe de dano normal de un tipo
uint8_t moveOf(uint8_t type) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (BMOVES[i].type == type && BMOVES[i].cat != 2 && BMOVES[i].power > 0 && BMOVES[i].eff == EFF_NONE && !battleIsRechargeMove(i) &&
        BMOVES[i].prio == 0)
      return (uint8_t)i;
  CHECK(false);
  return BATTLE_MOVE_STD;
}
// factor num/den del golpe del tipo `type` de A (con held a) contra D (held d) en el clima wx
void fx(uint8_t wx, uint8_t type, uint8_t ha, uint8_t hd, int& n, int& d) {
  BattleState s = {};
  s.wx = wx;
  BattleMon a = mon(type, ha), df = mon(TY_NORMAL, hd);
  a.move = moveOf(type);
  battleFx(s, a, df, n, d);
}
bool same(int n1, int d1, int n2, int d2) { return n1 * d2 == n2 * d1; }
}  // namespace

TEST(field_items, enums_y_mapas) {
  CHECK_EQ((int)heldBagItem(HELD_UMBRELLA), (int)ITEM_HELD_UMBRELLA);
  CHECK_EQ((int)heldBagItem(HELD_CAPE_STORM), (int)ITEM_HELD_CAPE_STORM);
  CHECK_EQ((int)heldOfItem(ITEM_HELD_CRYSTAL), (int)HELD_CRYSTAL);
  CHECK_EQ((int)heldOfItem(ITEM_HELD_CAPE_SNOW), (int)HELD_CAPE_SNOW);
  CHECK_EQ((int)heldOfItem(ITEM_HELD_GUARD_SPEC), (int)HELD_GUARD_SPEC);  // los de antes no cambian
  CHECK_EQ((int)heldBagItem(HELD_GUARD_SPEC), (int)ITEM_HELD_GUARD_SPEC);
  CHECK_EQ((int)HELD_POWER, 1);
  for (uint8_t h = 1; h < HELD_COUNT; ++h) CHECK_EQ((int)heldOfItem(heldBagItem(h)), (int)h);
}

TEST(field_items, sombrinha_ignora_el_clima) {
  int n, d;
  fx(BW_RAIN, TY_FIRE, HELD_NONE, HELD_NONE, n, d);
  CHECK(!same(n, d, 1, 1));  // la lluvia apaga el fuego
  fx(BW_RAIN, TY_FIRE, HELD_UMBRELLA, HELD_NONE, n, d);
  CHECK(same(n, d, 1, 1));   // con sombrinha, sin castigo
  fx(BW_RAIN, TY_WATER, HELD_UMBRELLA, HELD_NONE, n, d);
  CHECK(same(n, d, 1, 1));   // ni bonus
  fx(BW_RAIN, TY_WATER, HELD_NONE, HELD_UMBRELLA, n, d);  // y el que la lleva tampoco recibe el bonus del clima
  CHECK(same(n, d, 1, 1));
  fx(BW_NONE, TY_FIRE, HELD_UMBRELLA, HELD_NONE, n, d);   // sin clima no cambia nada
  CHECK(same(n, d, 1, 1));
}

TEST(field_items, capa_suma_10_solo_en_su_clima_y_su_tipo) {
  const struct { uint8_t held, wx, type; } C[] = { { HELD_CAPE_RAIN, BW_RAIN, TY_WATER }, { HELD_CAPE_SUN, BW_SUN, TY_FIRE },
                                                  { HELD_CAPE_SNOW, BW_SNOW, TY_ICE }, { HELD_CAPE_STORM, BW_STORM, TY_ELECTRIC } };
  for (const auto& c : C) {
    int n0, d0, n1, d1;
    fx(c.wx, c.type, HELD_NONE, HELD_NONE, n0, d0);
    fx(c.wx, c.type, c.held, HELD_NONE, n1, d1);
    CHECK(same(n1, d1, n0 * 11, d0 * 10));  // +10 % encima del clima (x3/2 x11/10)
    fx(BW_NONE, c.type, c.held, HELD_NONE, n1, d1);  // sin su clima no hace nada
    CHECK(same(n1, d1, 1, 1));
    fx(c.wx, TY_NORMAL, c.held, HELD_NONE, n1, d1);  // otro tipo no la usa
    CHECK(same(n1, d1, 1, 1));
  }
}

TEST(field_items, cristal_dura_8_turnos) {
  BattleState s = {};
  battleSlot(s, 0) = mon(TY_NORMAL, HELD_CRYSTAL);
  battleSlot(s, 1) = mon(TY_NORMAL);
  battleSlot(s, 3) = mon(TY_NORMAL, HELD_CRYSTAL);  // el del rival tambien cuenta para su lado
  CHECK_EQ((int)battleTerrainTurnsOf(s, 0), 8);
  CHECK_EQ((int)battleTerrainTurnsOf(s, 1), (int)BATTLE_TERRAIN_TURNS);
  CHECK_EQ((int)battleTerrainTurnsOf(s, 3), 8);
  CHECK_EQ((int)battleTerrainTurnsOf(s, -1), (int)BATTLE_TERRAIN_TURNS);
}

TEST(field_items, la_bolsa_los_pone_en_la_pestana_de_objetos) {
  for (uint8_t it = ITEM_HELD_UMBRELLA; it <= ITEM_HELD_CAPE_STORM; ++it) CHECK_EQ((int)bagTabOf(it), (int)BAGTAB_HELD);
}
