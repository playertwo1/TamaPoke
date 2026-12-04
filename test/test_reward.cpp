// Fase 7.14: premio de lider (reward.h + Pet::claimReward + marca "rwd" en la NVS).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../i18n.h"
#include "../reward.h"
#include <set>
#include <string.h>

namespace {

void makeRewardPet(Pet &p) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(4);
  p.eggTap();
  p.eggTap();
  p.eggTap();  // eclosion inmediata
}

bool isHeld(uint8_t item) { return item >= ITEM_HELD_POWER && item <= ITEM_HELD_GUARD_SPEC; }

// el objeto -> su nombre (S_ITEM_*)
StrId nameOf(uint8_t item) {
  switch (item) {
    case ITEM_HELD_POWER: return S_ITEM_HELD_POWER;
    case ITEM_HELD_SASH: return S_ITEM_HELD_SASH;
    case ITEM_HELD_LEFTOVERS: return S_ITEM_HELD_LEFTOVERS;
    case ITEM_HELD_PLATE_FIRE: return S_ITEM_HELD_PLATE_FIRE;
    case ITEM_HELD_PLATE_WATER: return S_ITEM_HELD_PLATE_WATER;
    case ITEM_HELD_PLATE_GRASS: return S_ITEM_HELD_PLATE_GRASS;
    case ITEM_HELD_PLATE_ELECTRIC: return S_ITEM_HELD_PLATE_ELECTRIC;
    case ITEM_HELD_GUARD_PHYS: return S_ITEM_HELD_GUARD_PHYS;
    case ITEM_HELD_GUARD_SPEC: return S_ITEM_HELD_GUARD_SPEC;
    default: return STR_COUNT;
  }
}

// el objeto de cada uno de los 117 indices (0..71 gimnasios, 72..116 liga)
uint8_t itemOfIndex(int idx) {
  if (idx < REWARD_GYMS) return rewardGymItem((uint8_t)(idx / 8), (uint8_t)(idx % 8));
  const int j = idx - REWARD_GYMS;
  return rewardLeagueItem((uint8_t)(j / 5), (uint8_t)(j % 5));
}

int bagTotal(const Pet &p) {
  int n = 0;
  for (int i = ITEM_HELD_POWER; i <= ITEM_HELD_GUARD_SPEC; i++) n += p.bag[i];
  return n;
}

}  // namespace

TEST(reward, son_117_lideres_y_la_marca_cabe_en_15_bytes) {
  CHECK_EQ((int)REWARD_COUNT, 117);
  CHECK_EQ((int)REWARD_GYMS, 72);
  CHECK_EQ((int)REWARD_LEAGUE, 45);
  CHECK_EQ((int)PET_REWARD_COUNT, 117);
  CHECK_EQ((int)PET_REWARD_BYTES, 15);
  // los indices cubren 0..116 sin repetir ni salirse
  std::set<int> seen;
  for (uint8_t r = 0; r < 9; r++) {
    for (uint8_t k = 0; k < 8; k++) seen.insert(rewardGymIndex(r, k));
    for (uint8_t m = 0; m < 5; m++) seen.insert(rewardLeagueIndex(r, m));
  }
  CHECK_EQ((int)seen.size(), 117);
  CHECK_EQ(*seen.begin(), 0);
  CHECK_EQ(*seen.rbegin(), 116);
}

TEST(reward, la_regla_da_un_objeto_valido_a_los_117_lideres) {
  for (int i = 0; i < REWARD_COUNT; i++) {
    const uint8_t it = itemOfIndex(i);
    CHECK_MSG(isHeld(it), "lider " + std::to_string(i) + " sin premio valido");
    CHECK_MSG(it < ITEM_COUNT, "lider " + std::to_string(i));
  }
  CHECK_EQ((int)rewardGymItem(9, 0), 0xFF);  // fuera de rango: nada
  CHECK_EQ((int)rewardGymItem(0, 8), 0xFF);
  CHECK_EQ((int)rewardLeagueItem(0, 5), 0xFF);
}

TEST(reward, la_regla_por_tipo_es_la_documentada) {
  CHECK_EQ((int)rewardItemOfGymType(TY_FIRE), (int)ITEM_HELD_PLATE_FIRE);
  CHECK_EQ((int)rewardItemOfGymType(TY_WATER), (int)ITEM_HELD_PLATE_WATER);
  CHECK_EQ((int)rewardItemOfGymType(TY_GRASS), (int)ITEM_HELD_PLATE_GRASS);
  CHECK_EQ((int)rewardItemOfGymType(TY_ELECTRIC), (int)ITEM_HELD_PLATE_ELECTRIC);
  const uint8_t fisicos[] = { TY_FIGHTING, TY_ROCK, TY_GROUND, TY_STEEL, TY_BUG, TY_FLYING };
  for (uint8_t t : fisicos) CHECK_EQ((int)rewardItemOfGymType(t), (int)ITEM_HELD_GUARD_PHYS);
  const uint8_t especiales[] = { TY_PSYCHIC, TY_GHOST, TY_DRAGON, TY_ICE, TY_FAIRY, TY_POISON, TY_DARK };
  for (uint8_t t : especiales) CHECK_EQ((int)rewardItemOfGymType(t), (int)ITEM_HELD_GUARD_SPEC);
  CHECK_EQ((int)rewardItemOfGymType(TY_NORMAL), (int)ITEM_HELD_LEFTOVERS);
  CHECK_EQ((int)rewardItemOfGymType(0xFF), (int)ITEM_HELD_LEFTOVERS);
  // todos los tipos tienen premio
  for (uint8_t t = 0; t < TY_COUNT; t++) CHECK(isHeld(rewardItemOfGymType(t)));
  // alto mando: alterna por posicion; campeon: faja de poder
  CHECK_EQ((int)rewardItemOfLeague(0), (int)ITEM_HELD_SASH);
  CHECK_EQ((int)rewardItemOfLeague(1), (int)ITEM_HELD_LEFTOVERS);
  CHECK_EQ((int)rewardItemOfLeague(2), (int)ITEM_HELD_SASH);
  CHECK_EQ((int)rewardItemOfLeague(3), (int)ITEM_HELD_LEFTOVERS);
  CHECK_EQ((int)rewardItemOfLeague(4), (int)ITEM_HELD_POWER);
}

TEST(reward, cada_region_da_objetos_variados) {
  std::set<uint8_t> todos;
  for (uint8_t r = 0; r < 9; r++) {
    std::set<uint8_t> reg;
    for (uint8_t k = 0; k < 8; k++) reg.insert(rewardGymItem(r, k));
    for (uint8_t m = 0; m < 5; m++) reg.insert(rewardLeagueItem(r, m));
    CHECK_MSG(reg.size() >= 5, "region " + std::to_string(r) + " con solo " + std::to_string(reg.size()) + " objetos distintos");
    todos.insert(reg.begin(), reg.end());
  }
  CHECK_EQ((int)todos.size(), 9);  // los 9 objetos del catalogo de 7.10 salen en alguna parte
}

TEST(reward, se_entrega_una_vez_con_la_medalla_nueva) {
  Pet p;
  makeRewardPet(p);
  const uint8_t esperado = rewardGymItem(0, 0);  // Brock
  CHECK(!p.rewardGiven(rewardGymIndex(0, 0)));
  uint8_t regalo;
  const bool nueva = p.winGym(0, 0, regalo);
  CHECK(nueva);
  const uint8_t got = rewardOnGymWin(p, 0, 0, nueva);
  CHECK_EQ((int)got, (int)esperado);
  CHECK_EQ((int)p.bag[esperado], 1);
  CHECK(p.rewardGiven(rewardGymIndex(0, 0)));
  CHECK_EQ((int)p.rewardCountGiven(), 1);
  // la segunda victoria (revancha): ni medalla nueva ni premio
  const bool otra = p.winGym(0, 0, regalo);
  CHECK(!otra);
  CHECK_EQ((int)rewardOnGymWin(p, 0, 0, otra), 0xFF);
  CHECK_EQ((int)p.bag[esperado], 1);
  // y aunque alguien llame al gancho como si fuera nueva, la marca lo para
  CHECK_EQ((int)rewardOnGymWin(p, 0, 0, true), 0xFF);
  CHECK_EQ((int)p.bag[esperado], 1);
  CHECK_EQ((int)p.rewardCountGiven(), 1);
}

TEST(reward, derrota_practica_e_indices_malos_no_entregan) {
  Pet p;
  makeRewardPet(p);
  const int antes = bagTotal(p);
  // gimnasio: sin medalla nueva (derrota o revancha) no hay premio
  CHECK_EQ((int)rewardOnGymWin(p, 2, 3, false), 0xFF);
  CHECK(!p.rewardGiven(rewardGymIndex(2, 3)));
  // liga: derrota y consola (practica) no entregan ni marcan
  CHECK_EQ((int)rewardOnLeagueWin(p, 1, 2, false, false), 0xFF);
  CHECK_EQ((int)rewardOnLeagueWin(p, 1, 2, true, true), 0xFF);
  CHECK(!p.rewardGiven(rewardLeagueIndex(1, 2)));
  CHECK_EQ(bagTotal(p), antes);
  // indices fuera de rango
  CHECK_EQ((int)p.claimReward(117, ITEM_HELD_SASH), 0xFF);
  CHECK_EQ((int)p.claimReward(255, ITEM_HELD_SASH), 0xFF);
  CHECK_EQ((int)p.claimReward(0, ITEM_COUNT), 0xFF);
  CHECK(!p.rewardGiven(0));
  CHECK_EQ((int)rewardOnLeagueWin(p, 9, 0, true, false), 0xFF);
  CHECK_EQ(bagTotal(p), antes);
  // tras una derrota, la victoria de verdad si entrega
  CHECK(rewardOnLeagueWin(p, 1, 2, true, false) != 0xFF);
  CHECK(p.rewardGiven(rewardLeagueIndex(1, 2)));
  CHECK_EQ(bagTotal(p), antes + 1);
}

TEST(reward, la_liga_da_un_premio_por_miembro_una_vez) {
  Pet p;
  makeRewardPet(p);
  int total = 0;
  for (uint8_t m = 0; m < 5; m++) {
    const uint8_t it = rewardOnLeagueWin(p, 3, m, true, false);
    CHECK_EQ((int)it, (int)rewardLeagueItem(3, m));
    total++;
  }
  CHECK_EQ(bagTotal(p), total);
  CHECK_EQ((int)p.bag[ITEM_HELD_POWER], 1);  // el campeon
  CHECK_EQ((int)p.bag[ITEM_HELD_SASH], 2);
  CHECK_EQ((int)p.bag[ITEM_HELD_LEFTOVERS], 2);
  for (uint8_t m = 0; m < 5; m++) CHECK_EQ((int)rewardOnLeagueWin(p, 3, m, true, false), 0xFF);  // revancha
  CHECK_EQ(bagTotal(p), total);
  CHECK_EQ((int)p.rewardCountGiven(), 5);
  CHECK(!p.rewardGiven(rewardLeagueIndex(4, 0)));  // otra region: sigue sin entregar
}

TEST(reward, los_117_premios_se_dan_una_sola_vez_cada_uno) {
  Pet p;
  makeRewardPet(p);
  uint8_t regalo;
  for (uint8_t r = 0; r < 9; r++) {
    for (uint8_t k = 0; k < 8; k++) CHECK(rewardOnGymWin(p, r, k, p.winGym(r, k, regalo)) != 0xFF);
    for (uint8_t m = 0; m < 5; m++) CHECK(rewardOnLeagueWin(p, r, m, true, false) != 0xFF);
  }
  CHECK_EQ((int)p.rewardCountGiven(), 117);
  CHECK_EQ(bagTotal(p), 117);
  for (uint8_t r = 0; r < 9; r++) {
    for (uint8_t k = 0; k < 8; k++) CHECK_EQ((int)rewardOnGymWin(p, r, k, p.winGym(r, k, regalo)), 0xFF);
    for (uint8_t m = 0; m < 5; m++) CHECK_EQ((int)rewardOnLeagueWin(p, r, m, true, false), 0xFF);
  }
  CHECK_EQ(bagTotal(p), 117);
}

TEST(reward, persiste_en_el_save_y_vive_en_el_espacio_que_copia_el_backup) {
  Pet a;
  makeRewardPet(a);
  uint8_t regalo;
  rewardOnGymWin(a, 1, 4, a.winGym(1, 4, regalo));
  rewardOnLeagueWin(a, 8, 4, true, false);  // el ultimo indice (116)
  a.rename("RWD");  // rename persiste todo el estado
  const uint8_t gymItem = rewardGymItem(1, 4), champItem = rewardLeagueItem(8, 4);

  Pet b;
  b.begin();  // mismo "NVS": un reinicio
  CHECK(b.rewardGiven(rewardGymIndex(1, 4)));
  CHECK(b.rewardGiven(rewardLeagueIndex(8, 4)));
  CHECK_EQ((int)b.rewardCountGiven(), 2);
  CHECK_EQ((int)b.bag[champItem], champItem == gymItem ? 2 : 1);
  CHECK_EQ((int)b.bag[gymItem], champItem == gymItem ? 2 : 1);
  CHECK_EQ((int)rewardOnGymWin(b, 1, 4, true), 0xFF);  // tras reiniciar sigue sin repetir
  CHECK_EQ((int)rewardOnLeagueWin(b, 8, 4, true, false), 0xFF);

  // la clave "rwd" va en el espacio "tamapoke", el que backup.cpp copia entero (NS[0]): 15 bytes
  Preferences pr;
  pr.begin("tamapoke", true);
  CHECK(pr.isKey("rwd"));
  CHECK_EQ((int)pr.getBytesLength("rwd"), 15);
  uint8_t raw[15] = {};
  pr.getBytes("rwd", raw, sizeof(raw));
  pr.end();
  CHECK((raw[116 >> 3] >> (116 & 7)) & 1);
  CHECK((raw[(8 * 1 + 4) >> 3] >> ((8 * 1 + 4) & 7)) & 1);
}

// la migracion: un save de antes de la 7.14 (con medallas y titulos, sin "rwd") NO recibe premios retroactivos
TEST(reward, un_save_antiguo_con_medallas_no_recibe_premio_retroactivo) {
  Pet a;
  makeRewardPet(a);
  uint8_t regalo;
  a.winGym(0, 0, regalo);  // medallas de Kanto: 0, 1 y 2
  a.winGym(0, 1, regalo);
  a.winGym(0, 2, regalo);
  a.winGym(2, 5, regalo);  // y una de Hoenn
  a.setLeagueWon(1u << 1);  // campeon de Johto (liga entera)
  a.rename("OLD");
  Preferences pr;
  pr.begin("tamapoke", false);
  CHECK(pr.remove("rwd"));  // como el save de antes: la clave no existe
  pr.end();

  Pet b;
  b.begin();
  CHECK(b.hasBadge(0, 2));
  for (uint8_t k = 0; k < 3; k++) CHECK(b.rewardGiven(rewardGymIndex(0, k)));  // ya ganadas: marcadas como entregadas
  CHECK(b.rewardGiven(rewardGymIndex(2, 5)));
  for (uint8_t m = 0; m < 5; m++) CHECK(b.rewardGiven(rewardLeagueIndex(1, m)));  // el campeon de Johto: sus 5
  CHECK_EQ((int)b.rewardCountGiven(), 3 + 1 + 5);
  const int antes = bagTotal(b);
  CHECK_EQ(antes, 0);  // y no cayo ningun objeto
  CHECK_EQ((int)rewardOnGymWin(b, 0, 0, b.winGym(0, 0, regalo)), 0xFF);  // revancha de una medalla vieja: nada
  CHECK_EQ((int)rewardOnLeagueWin(b, 1, 3, true, false), 0xFF);          // revancha de la Copa vieja: nada
  CHECK_EQ(bagTotal(b), antes);
  // lo nuevo si da premio
  CHECK_EQ((int)rewardOnGymWin(b, 0, 3, b.winGym(0, 3, regalo)), (int)rewardGymItem(0, 3));
  CHECK_EQ((int)rewardOnLeagueWin(b, 0, 0, true, false), (int)rewardLeagueItem(0, 0));
  CHECK_EQ(bagTotal(b), 2);
  // una vez migrado y guardado, lo marcado se conserva y ya hay clave
  b.rename("OLD2");
  Pet c;
  c.begin();
  CHECK_EQ((int)c.rewardCountGiven(), 9 + 2);
  Preferences pr2;
  pr2.begin("tamapoke", true);
  CHECK_EQ((int)pr2.getBytesLength("rwd"), 15);
  pr2.end();
}

TEST(reward, un_save_sin_medallas_empieza_con_todo_por_entregar_y_una_clave_rota_migra) {
  Pet a;
  makeRewardPet(a);
  a.rename("NEW");
  Preferences pr;
  pr.begin("tamapoke", false);
  pr.remove("rwd");
  pr.end();
  Pet b;
  b.begin();
  CHECK_EQ((int)b.rewardCountGiven(), 0);
  for (int i = 0; i < 117; i++) CHECK(!b.rewardGiven((uint8_t)i));
  // una clave de largo malo se trata como ausente: se rehace desde las medallas, no se lee basura
  uint8_t regalo;
  b.winGym(4, 0, regalo);
  b.rename("BAD");
  uint8_t basura[7] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  pr.begin("tamapoke", false);
  pr.putBytes("rwd", basura, sizeof(basura));
  pr.end();
  Pet c;
  c.begin();
  CHECK_EQ((int)c.rewardCountGiven(), 1);
  CHECK(c.rewardGiven(rewardGymIndex(4, 0)));
}

TEST(reward, las_cadenas_existen_en_ingles_y_portugues_y_el_objeto_tiene_nombre) {
  const StrId ids[] = { S_LEADER_PRIZE_FMT, S_LEADER_PRIZE_GOT_FMT, S_LEADER_PRIZE_WON_FMT, S_LEADER_PRIZES_WON_FMT };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (StrId id : ids) {
      const char *s = T(id);
      CHECK(s != NULL && s[0] != 0);
      for (const char *c = s; c && *c; c++) CHECK_MSG(((unsigned char)*c) < 128, "ASCII sin acento");
    }
    CHECK(strstr(T(S_LEADER_PRIZE_FMT), "%s") != NULL);
    CHECK(strstr(T(S_LEADER_PRIZE_GOT_FMT), "%s") != NULL);
    CHECK(strstr(T(S_LEADER_PRIZE_WON_FMT), "%s") != NULL);
    CHECK(strstr(T(S_LEADER_PRIZES_WON_FMT), "%u") != NULL);
    for (int i = 0; i < REWARD_COUNT; i++) {
      const StrId n = nameOf(itemOfIndex(i));
      CHECK(n != STR_COUNT);
      CHECK(T(n)[0] != 0);
    }
  }
  gLang = LANG_DEFAULT;
  gLang = LANG_EN;
  CHECK_STREQ(T(S_LEADER_PRIZE_FMT), "Prize: %s");
  gLang = LANG_PT;
  CHECK_STREQ(T(S_LEADER_PRIZE_FMT), "Premio: %s");
  gLang = LANG_DEFAULT;
}
