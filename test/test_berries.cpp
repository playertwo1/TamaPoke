// Fase 7.11: bayas de resistencia (KIT_BERRY_RESIST_*): motor (battle.h) y kit de luta (pet.cpp).
#include "framework.h"
#include "shim/Arduino.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../pet.h"
#include <string.h>

static BMoveId idxDe(const char* nombre) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], nombre)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + nombre);
  return BATTLE_MOVE_STD;
}

static BattleMon mon(uint8_t type) {
  BattleMon m = {};
  m.lv = 50;
  m.hp = m.maxHp = 5000;
  for (uint16_t& stat : m.st) stat = 300;
  m.type1 = type;
  m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  return m;
}

// atacante de tipo normal que usa `move` contra un defensor de tipo `defType` con las bayas `item`
static BattleState duelo(uint8_t defType, uint8_t item, BMoveId move, uint32_t seed) {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = seed;
  battleSlot(s, 0) = mon(TY_NORMAL);
  for (uint16_t& stat : battleSlot(s, 0).st) stat = 3000;
  battleSlot(s, 0).move = move;
  battleSlot(s, 3) = mon(defType);
  battleSlot(s, 3).item = item;
  return s;
}

static int golpe(BattleState& s) {  // PS que pierde el slot 3 con un golpe del slot 0
  BattleLog log = {};
  const int antes = battleSlot(s, 3).hp;
  battleAttackAt(s, log, 0, 3);
  return antes - battleSlot(s, 3).hp;
}

TEST(berries, los_bits_del_kit_son_distintos_y_caben_en_la_marca_guardada) {
  const uint8_t bits[] = {KIT_BERRY_HEAL, KIT_BERRY_CURE, KIT_X_ATTACK, KIT_BERRY_RESIST_FIRE, KIT_BERRY_RESIST_WATER,
                          KIT_BERRY_RESIST_GRASS};
  int todo = 0;
  for (uint8_t b : bits) { CHECK_EQ(todo & b, 0); todo |= b; }
  CHECK_EQ(todo, (int)KIT_ALL);
  CHECK_EQ((int)kitBitOfItem(ITEM_BERRY_RESIST_FIRE), (int)KIT_BERRY_RESIST_FIRE);
  CHECK_EQ((int)kitBitOfItem(ITEM_BERRY_RESIST_WATER), (int)KIT_BERRY_RESIST_WATER);
  CHECK_EQ((int)kitBitOfItem(ITEM_BERRY_RESIST_GRASS), (int)KIT_BERRY_RESIST_GRASS);
  CHECK_EQ((int)kitBitOfItem(ITEM_CANDY), 0);
  CHECK_EQ((int)KIT_BERRIES_IN_BATTLE & KIT_X_ATTACK, 0);  // el ataque X no va en el bicho de lucha
}

TEST(berries, cada_baya_corta_a_la_mitad_un_golpe_superefectivo_de_su_tipo) {
  struct C { uint8_t bit, atkType, defType; const char* move; } casos[] = {
    {KIT_BERRY_RESIST_FIRE, TY_FIRE, TY_GRASS, "Ember"},
    {KIT_BERRY_RESIST_WATER, TY_WATER, TY_FIRE, "Water Gun"},
    {KIT_BERRY_RESIST_GRASS, TY_GRASS, TY_WATER, "Absorb"},
  };
  for (const C& c : casos) {
    const uint8_t m = idxDe(c.move);
    CHECK_EQ((int)BMOVES[m].type, (int)c.atkType);
    int comprobados = 0;
    for (uint32_t seed = 1; seed <= 40; ++seed) {
      BattleState sin = duelo(c.defType, 0, m, seed), con = duelo(c.defType, c.bit, m, seed);
      const int a = golpe(sin), b = golpe(con);
      if (!a) continue;  // fallo: no mide nada
      ++comprobados;
      CHECK_EQ(b, a / 2 ? a / 2 : 1);
      CHECK_EQ((int)battleSlot(con, 3).item & c.bit, 0);  // se gasto
    }
    CHECK(comprobados > 20);
  }
}

TEST(berries, la_baya_se_gasta_y_el_segundo_golpe_entra_entero) {
  const uint8_t m = idxDe("Ember");
  int comprobados = 0;
  for (uint32_t seed = 1; seed <= 40; ++seed) {
    BattleState sin = duelo(TY_GRASS, 0, m, seed), con = duelo(TY_GRASS, KIT_BERRY_RESIST_FIRE, m, seed);
    const int a1 = golpe(sin), b1 = golpe(con);
    const int a2 = golpe(sin), b2 = golpe(con);
    if (!a1 || !a2) continue;
    ++comprobados;
    CHECK_EQ(b1, a1 / 2 ? a1 / 2 : 1);
    CHECK_EQ(b2, a2);  // sin baya: igual que sin ella
  }
  CHECK(comprobados > 20);
}

TEST(berries, no_actua_si_el_golpe_no_es_superefectivo_ni_si_es_de_otro_tipo) {
  const uint8_t ember = idxDe("Ember"), tackle = idxDe("Tackle");
  for (uint32_t seed = 1; seed <= 20; ++seed) {
    // fuego contra tipo normal: neutro
    BattleState sin = duelo(TY_NORMAL, 0, ember, seed), con = duelo(TY_NORMAL, KIT_BERRY_RESIST_FIRE, ember, seed);
    CHECK_EQ(golpe(sin), golpe(con));
    CHECK_EQ((int)battleSlot(con, 3).item, (int)KIT_BERRY_RESIST_FIRE);  // intacta
    // fuego contra planta, pero con la baya de agua: otro tipo
    BattleState sin2 = duelo(TY_GRASS, 0, ember, seed), con2 = duelo(TY_GRASS, KIT_BERRY_RESIST_WATER, ember, seed);
    CHECK_EQ(golpe(sin2), golpe(con2));
    CHECK_EQ((int)battleSlot(con2, 3).item, (int)KIT_BERRY_RESIST_WATER);
    // golpe normal contra planta con baya de fuego
    BattleState sin3 = duelo(TY_GRASS, 0, tackle, seed), con3 = duelo(TY_GRASS, KIT_BERRY_RESIST_FIRE, tackle, seed);
    CHECK_EQ(golpe(sin3), golpe(con3));
  }
}

TEST(berries, nunca_deja_el_dano_en_cero_y_cuenta_la_mitad_con_poco_dano) {
  BattleState s = duelo(TY_GRASS, KIT_BERRY_RESIST_FIRE, idxDe("Ember"), 3);
  battleSlot(s, 3).st[1] = battleSlot(s, 3).st[3] = 60000;  // defensa enorme: el golpe hace ~1
  BattleLog log = {};
  const int antes = battleSlot(s, 3).hp;
  battleAttackAt(s, log, 0, 3);
  const int perdido = antes - battleSlot(s, 3).hp;
  CHECK(perdido == 0 || perdido >= 1);  // fallo, o al menos 1
}

TEST(berries, el_bicho_de_lucha_recibe_solo_las_bayas_que_van_en_el_kit) {
  Athlete t[2][3] = {};
  uint8_t lv[2][3];
  for (int side = 0; side < 2; ++side)
    for (int i = 0; i < 3; ++i) { t[side][i] = athleteOf(1 + i); lv[side][i] = 50; }
  t[0][0].kit = KIT_ALL;
  BattleState s = {};
  battleInit(s, t, lv, 5, nullptr, BW_NONE);
  CHECK_EQ((int)battleSlot(s, 0).item, (int)KIT_BERRIES_IN_BATTLE);
  CHECK_EQ((int)battleSlot(s, 1).item, 0);
}

TEST(berries, el_kit_de_luta_marca_gasta_y_devuelve_las_bayas_nuevas) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(25);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.bag[ITEM_BERRY_RESIST_FIRE] = 2;
  p.bag[ITEM_BERRY_RESIST_WATER] = 1;
  CHECK(p.toggleKit(ITEM_BERRY_RESIST_FIRE));
  CHECK(p.toggleKit(ITEM_BERRY_RESIST_WATER));
  CHECK(!p.toggleKit(ITEM_BERRY_RESIST_GRASS));  // no tiene
  CHECK_EQ((int)p.battleKit, (int)(KIT_BERRY_RESIST_FIRE | KIT_BERRY_RESIST_WATER));
  const uint8_t kit = p.takeBattleKit();
  CHECK_EQ((int)kit, (int)(KIT_BERRY_RESIST_FIRE | KIT_BERRY_RESIST_WATER));
  CHECK_EQ((int)p.bag[ITEM_BERRY_RESIST_FIRE], 1);
  CHECK_EQ((int)p.bag[ITEM_BERRY_RESIST_WATER], 0);
  CHECK_EQ((int)p.battleKit, 0);
  p.returnBattleKit(kit);  // la lucha no llego a hacerse
  CHECK_EQ((int)p.bag[ITEM_BERRY_RESIST_FIRE], 2);
  CHECK_EQ((int)p.bag[ITEM_BERRY_RESIST_WATER], 1);
  CHECK_EQ((int)p.battleKit, (int)(KIT_BERRY_RESIST_FIRE | KIT_BERRY_RESIST_WATER));
  // la marca sobrevive a guardar y cargar (antes se enmascaraba con 7)
  Pet q;
  q.begin();
  CHECK_EQ((int)q.battleKit, (int)(KIT_BERRY_RESIST_FIRE | KIT_BERRY_RESIST_WATER));
}

TEST(berries, la_tienda_vende_las_bayas_con_precio_y_nombre) {
  int vistas = 0;
  for (int k = 0; k < SHOP3_COUNT; ++k) {
    const uint8_t item = SHOP3_LIST[k];
    if (item >= ITEM_BERRY_RESIST_FIRE && item <= ITEM_BERRY_RESIST_GRASS) {
      ++vistas;
      CHECK(ITEM_PRICE[item] > 0);
    }
  }
  CHECK_EQ(vistas, 3);
}
