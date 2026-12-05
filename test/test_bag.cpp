// Fase 8.17: la Bolsa. Pestañas y blancos (bag.h), objetos sobre la ficha de la granja (recUseItem) y huevos que
// se abren con compañero (Pet::eggOpenCheck / openEggAnywhere), con una granja de mentira.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../bag.h"
#include <string.h>
#include <vector>

namespace {

const uint32_t DAY = 86400;
const uint32_t T0 = 1000u * DAY + 3600;

// una granja de mentira: lo que guarda y si falla
struct FakeFarm {
  std::vector<PetRec> recs;
  bool fail = false;
};
FakeFarm gFarm;
bool fakePut(Pet &p, const PetRec &r) {
  if (gFarm.fail) return false;
  gFarm.recs.push_back(r);
  p.farmReg[(r.speciesId - 1) >> 3] |= (uint8_t)(1 << ((r.speciesId - 1) & 7));  // como farmPut: lo marca
  return true;
}
FarmPort port(bool ready = true, int count = 0) {
  FarmPort fp;
  fp.ready = ready;
  fp.count = count;
  fp.put = fakePut;
  return fp;
}

void makeBagPet(Pet &p, int16_t dex = 4) {
  mockNvsReset();
  mockSetMillis(0);
  gFarm = FakeFarm();
  p.begin();
  if (p.awaitingStarter()) p.chooseStarter(dex);
  p.eggTap();
  p.eggTap();
  p.eggTap();  // 3 toques = eclosion inmediata
  p.setClock(T0);
}

void makeVacantPet(Pet &p) {
  makeBagPet(p);
  p.startCollect();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

PetRec farmRec(int16_t dex) {
  PetRec r;
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = dex;
  r.nature = NAT_EASY;
  r.natReal = 3;
  return r;
}

int count(const uint8_t *l, int n, uint8_t id) {
  int c = 0;
  for (int i = 0; i < n; i++) c += l[i] == id;
  return c;
}

}  // namespace

// ---------- pestañas y blancos ----------

TEST(bag, cada_objeto_cae_en_una_pestana_y_los_huevos_en_la_de_huevos) {
  for (int id = 0; id < BAG_IDS; id++) {
    const uint8_t tab = bagTabOf((uint8_t)id);
    CHECK_MSG(tab < BAGTAB_COUNT, "pestana valida");
    CHECK_EQ(bagIsEgg((uint8_t)id), tab == BAGTAB_EGG);
  }
  CHECK_EQ((int)bagTabOf(ITEM_POTION_EVO), (int)BAGTAB_EVO);
  CHECK_EQ((int)bagTabOf(ITEM_STONE_MOON), (int)BAGTAB_EVO);
  CHECK_EQ((int)bagTabOf(ITEM_MEGA_STONE), (int)BAGTAB_EVO);
  CHECK_EQ((int)bagTabOf(ITEM_VIT_SPD), (int)BAGTAB_TRAIN);
  CHECK_EQ((int)bagTabOf(ITEM_X_ATTACK), (int)BAGTAB_TRAIN);
  CHECK_EQ((int)bagTabOf(ITEM_MINT), (int)BAGTAB_TRAIN);
  CHECK_EQ((int)bagTabOf(ITEM_SHINY_CANDY), (int)BAGTAB_TRAIN);
  CHECK_EQ((int)bagTabOf(ITEM_POTION_END), (int)BAGTAB_TRAIN);
  CHECK_EQ((int)bagTabOf(ITEM_BERRY_HEAL), (int)BAGTAB_BERRY);
  CHECK_EQ((int)bagTabOf(ITEM_BERRY_RESIST_GRASS), (int)BAGTAB_BERRY);
  CHECK_EQ((int)bagTabOf(ITEM_HELD_PLATE_FIRE), (int)BAGTAB_HELD);
  CHECK_EQ((int)bagTabOf(ITEM_HELD_GUARD_SPEC), (int)BAGTAB_HELD);
  CHECK_EQ((int)bagTabOf(ITEM_CANDY), (int)BAGTAB_OTHER);
  CHECK_EQ((int)bagTabOf(ITEM_ABILITY_DISC), (int)BAGTAB_OTHER);
  CHECK_EQ((int)bagTabOf(BAG_ID_REGION), (int)BAGTAB_EGG);
  CHECK_EQ((int)bagTabOf(BAG_ID_BRED), (int)BAGTAB_EGG);
}

TEST(bag, la_lista_solo_trae_lo_que_tiene_cantidad) {
  Pet p;
  makeBagPet(p);
  memset(p.bag, 0, sizeof(p.bag));
  p.regionEggs = 0;
  uint8_t l[32];
  for (uint8_t t = 0; t < BAGTAB_COUNT; t++) CHECK_EQ(bagList(p, t, 0, l, 32), 0);
  p.bag[ITEM_STONE_FIRE] = 2;
  p.bag[ITEM_MINT] = 1;
  p.bag[ITEM_EGG_RARE] = 3;
  CHECK_EQ(bagList(p, BAGTAB_EVO, 0, l, 32), 1);
  CHECK_EQ((int)l[0], (int)ITEM_STONE_FIRE);
  CHECK_EQ(bagList(p, BAGTAB_TRAIN, 0, l, 32), 1);
  CHECK_EQ(bagList(p, BAGTAB_EGG, 0, l, 32), 1);
  p.bag[ITEM_STONE_FIRE] = 0;  // gastada: ya no sale
  CHECK_EQ(bagList(p, BAGTAB_EVO, 0, l, 32), 0);
  p.regionEggs = 0x5;  // dos huevos de region: sale la fila de region con su cantidad
  const int n = bagList(p, BAGTAB_EGG, 0, l, 32);
  CHECK_EQ(n, 2);
  CHECK_EQ(count(l, n, BAG_ID_REGION), 1);
  CHECK_EQ((int)bagQty(p, BAG_ID_REGION), 2);
}

TEST(bag, alvo_valido_por_objeto) {
  // solo el compañero
  const uint8_t soloSocio[] = { ITEM_POTION_EVO, ITEM_MEGA_STONE, ITEM_STONE_FIRE, ITEM_STONE_WATER, ITEM_STONE_THUNDER,
                                ITEM_STONE_LEAF, ITEM_STONE_MOON, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_POTION_END,
                                ITEM_X_ATTACK, ITEM_SHINY_CANDY, ITEM_BERRY_HEAL, ITEM_BERRY_CURE, ITEM_BERRY_RESIST_FIRE,
                                ITEM_CANDY, ITEM_MEDICINE, ITEM_FISH, ITEM_PEARL };
  for (uint8_t id : soloSocio) {
    CHECK_EQ((int)bagTargetsOf(id), (int)BAGT_PARTNER);
    CHECK(!bagFarmAccepts(id));
  }
  // compañero y granja: lo que la ficha de la granja sabe aplicar
  const uint8_t ambos[] = { ITEM_FRUIT_STA, ITEM_FRUIT_RES, ITEM_FRUIT_VIT, ITEM_FRUIT_GOLD, ITEM_VIT_HP, ITEM_VIT_SPA,
                            ITEM_VIT_SPD, ITEM_MINT, ITEM_HELD_POWER, ITEM_HELD_SASH, ITEM_HELD_GUARD_SPEC };
  for (uint8_t id : ambos) {
    CHECK_EQ((int)bagTargetsOf(id), (int)(BAGT_PARTNER | BAGT_FARM));
    CHECK(bagFarmAccepts(id));
  }
  // se usan solos o en otra pantalla
  CHECK_EQ((int)bagTargetsOf(ITEM_SHINY_CHARM), (int)BAGT_INFO);
  CHECK_EQ((int)bagTargetsOf(ITEM_MEGA_SHARD), (int)BAGT_INFO);
  CHECK_EQ((int)bagTargetsOf(ITEM_ABILITY_DISC), (int)BAGT_INFO);
  // huevos
  for (int id = 0; id < BAG_IDS; id++)
    if (bagIsEgg((uint8_t)id)) CHECK_EQ((int)bagTargetsOf((uint8_t)id), (int)BAGT_EGG);
}

TEST(bag, desde_la_ficha_la_lista_se_filtra_por_blanco) {
  Pet p;
  makeBagPet(p);
  memset(p.bag, 0, sizeof(p.bag));
  p.bag[ITEM_STONE_FIRE] = 1;
  p.bag[ITEM_FRUIT_STA] = 1;
  p.bag[ITEM_VIT_HP] = 1;
  p.bag[ITEM_EGG_RARE] = 1;
  p.bag[ITEM_SHINY_CHARM] = 1;
  uint8_t l[32];
  int n = bagList(p, BAGTAB_TRAIN, BAGT_FARM, l, 32);  // la granja: fruta y vitamina
  CHECK_EQ(n, 2);
  CHECK_EQ(bagList(p, BAGTAB_EVO, BAGT_FARM, l, 32), 0);          // la piedra no es para la granja
  CHECK_EQ(bagList(p, BAGTAB_EVO, BAGT_PARTNER, l, 32), 1);       // pero si para el compañero
  CHECK_EQ(bagList(p, BAGTAB_EGG, BAGT_PARTNER, l, 32), 0);       // los huevos no salen con blanco fijo
  CHECK_EQ(bagList(p, BAGTAB_OTHER, BAGT_PARTNER, l, 32), 0);     // el amuleto tampoco
  CHECK_EQ(bagList(p, BAGTAB_OTHER, 0, l, 32), 1);                // pero si en la Bolsa libre
}

// ---------- objetos sobre la ficha de la granja ----------

TEST(bag, fruta_en_la_ficha_sube_el_entrenamiento_y_cuenta_las_del_dia) {
  Pet p;
  makeBagPet(p);
  p.bag[ITEM_FRUIT_STA] = 5;
  PetRec r = farmRec(25);
  const uint16_t hoy = 1000;
  for (int i = 0; i < FRUITS_PER_DAY; i++) {
    const RecUse u = recUseItem(p, r, ITEM_FRUIT_STA, hoy);
    CHECK_EQ((int)u.res, (int)RU_OK);
    CHECK_EQ((int)u.spend, 1);
  }
  CHECK_EQ((int)r.trAtk, FRUITS_PER_DAY * FRUIT_GAIN);
  CHECK_EQ((int)recUseItem(p, r, ITEM_FRUIT_STA, hoy).res, (int)RU_FRUIT_FULL);  // tope del dia: no gasta
  CHECK_EQ((int)recUseItem(p, r, ITEM_FRUIT_STA, hoy + 1).res, (int)RU_OK);      // otro dia, otra vez
  CHECK_EQ((int)p.bag[ITEM_FRUIT_STA], 5);  // recUseItem nunca toca la mochila: lo hace quien graba la ficha
}

TEST(bag, vitamina_en_la_ficha_sube_hasta_100_y_no_pasa) {
  Pet p;
  makeBagPet(p);
  p.bag[ITEM_VIT_HP] = 20;
  p.bag[ITEM_VIT_SPA] = 1;
  PetRec r = farmRec(25);
  r.trHp = 95;
  CHECK_EQ((int)recUseItem(p, r, ITEM_VIT_HP, 1).res, (int)RU_OK);
  CHECK_EQ((int)r.trHp, 100);
  const RecUse u = recUseItem(p, r, ITEM_VIT_HP, 1);
  CHECK_EQ((int)u.res, (int)RU_MAXED);
  CHECK_EQ((int)u.spend, 0);
  CHECK_EQ((int)r.trHp, 100);
  CHECK_EQ((int)recUseItem(p, r, ITEM_VIT_SPA, 1).res, (int)RU_OK);
  CHECK_EQ((int)r.trSpA, VITAMIN_GAIN);
  CHECK_EQ((int)r.trSpD, 0);
}

TEST(bag, objeto_que_se_lleva_en_la_ficha_cambia_y_devuelve_el_anterior) {
  Pet p;
  makeBagPet(p);
  p.bag[ITEM_HELD_POWER] = 1;
  p.bag[ITEM_HELD_SASH] = 1;
  PetRec r = farmRec(25);
  RecUse u = recUseItem(p, r, ITEM_HELD_POWER, 1);
  CHECK_EQ((int)u.res, (int)RU_OK);
  CHECK_EQ((int)r.heldItem, (int)heldOfItem(ITEM_HELD_POWER));
  CHECK_EQ((int)u.spend, 1);
  CHECK_EQ((int)u.give, 0xFF);
  u = recUseItem(p, r, ITEM_HELD_SASH, 1);  // otro: el primero vuelve a la mochila
  CHECK_EQ((int)r.heldItem, (int)heldOfItem(ITEM_HELD_SASH));
  CHECK_EQ((int)u.spend, 1);
  CHECK_EQ((int)u.give, (int)ITEM_HELD_POWER);
  p.bag[ITEM_HELD_SASH] = 1;
  u = recUseItem(p, r, ITEM_HELD_SASH, 1);  // el mismo: se lo quita, sin gastar
  CHECK_EQ((int)r.heldItem, (int)HELD_NONE);
  CHECK_EQ((int)u.spend, 0);
  CHECK_EQ((int)u.give, (int)ITEM_HELD_SASH);
}

TEST(bag, menta_en_la_ficha_cambia_las_dos_naturalezas) {
  Pet p;
  makeBagPet(p);
  p.bag[ITEM_MINT] = 3;
  for (int i = 0; i < 20; i++) {
    PetRec r = farmRec(25);
    const uint8_t n0 = r.nature, nr0 = r.natReal;
    CHECK_EQ((int)recUseItem(p, r, ITEM_MINT, 1).res, (int)RU_OK);
    CHECK(r.nature != n0);
    CHECK(r.natReal != nr0 && r.natReal >= 1 && r.natReal <= NATURE_COUNT);
  }
}

TEST(bag, lo_que_la_granja_no_acepta_ni_sin_cantidad_no_toca_la_ficha) {
  Pet p;
  makeBagPet(p);
  memset(p.bag, 0, sizeof(p.bag));
  p.bag[ITEM_STONE_FIRE] = 1;
  PetRec r = farmRec(25), antes = r;
  CHECK_EQ((int)recUseItem(p, r, ITEM_STONE_FIRE, 1).res, (int)RU_CANT);  // la piedra: solo el compañero
  CHECK_EQ((int)recUseItem(p, r, ITEM_VIT_HP, 1).res, (int)RU_NO_QTY);    // sin vitaminas
  CHECK_EQ((int)recUseItem(p, r, ITEM_COUNT, 1).res, (int)RU_CANT);
  CHECK_MSG(memcmp(&r, &antes, sizeof(r)) == 0, "la ficha queda igual");
}

// ---------- huevos con compañero ----------

TEST(bag_egg, con_compañero_se_va_a_la_granja_y_el_huevo_es_el_nuevo) {
  Pet p;
  makeBagPet(p, 4);
  CHECK(!p.isEgg() && !p.vacant);
  p.bag[ITEM_EGG_RARE] = 2;
  p.heldItem = HELD_POWER;
  const FarmPort fp = port();
  CHECK_EQ((int)p.eggOpenCheck(EGG_RARE, fp), (int)EGGOPEN_OK);
  CHECK_EQ((int)p.openEggAnywhere(EGG_RARE, fp), (int)EGGOPEN_OK);
  CHECK(p.isEgg() && !p.vacant);
  CHECK_EQ((int)p.bag[ITEM_EGG_RARE], 1);  // se gasta uno solo
  CHECK_EQ((int)gFarm.recs.size(), 1);
  CHECK_EQ((int)gFarm.recs[0].speciesId, 4);   // el compañero, tal cual, a la granja
  CHECK_EQ((int)gFarm.recs[0].heldItem, (int)HELD_POWER);  // y con su objeto
  CHECK(p.inFarm(4));
  CHECK_EQ((int)p.heldItem, (int)HELD_NONE);
  CHECK_EQ((int)p.bag[ITEM_HELD_POWER], 0);  // el objeto se fue con el, no vuelve a la mochila
  p.eggTap(); p.eggTap(); p.eggTap();        // y el huevo nace
  CHECK(!p.isEgg());
}

TEST(bag_egg, sin_companero_abre_directo_sin_tocar_la_granja) {
  Pet p;
  makeVacantPet(p);
  p.bag[ITEM_EGG_LEGEND] = 1;
  FarmPort fp = port(false, 0);  // aunque no haya granja
  CHECK_EQ((int)p.eggOpenCheck(EGG_LEGEND, fp), (int)EGGOPEN_OK);
  CHECK_EQ((int)p.openEggAnywhere(EGG_LEGEND, fp), (int)EGGOPEN_OK);
  CHECK(p.isEgg() && !p.vacant);
  CHECK_EQ((int)p.bag[ITEM_EGG_LEGEND], 0);
  CHECK_EQ((int)gFarm.recs.size(), 0);
}

TEST(bag_egg, confirmar_es_aparte_comprobar_no_gasta_nada) {
  Pet p;
  makeBagPet(p, 4);
  p.bag[ITEM_EGG_RARE] = 1;
  for (int i = 0; i < 5; i++) CHECK_EQ((int)p.eggOpenCheck(EGG_RARE, port()), (int)EGGOPEN_OK);  // la pregunta
  CHECK(!p.isEgg());
  CHECK_EQ((int)p.speciesId, 4);
  CHECK_EQ((int)p.bag[ITEM_EGG_RARE], 1);
  CHECK_EQ((int)gFarm.recs.size(), 0);
}

TEST(bag_egg, no_cabe_o_no_se_puede_guardar_no_gasta_el_huevo) {
  Pet p;
  makeBagPet(p, 4);
  p.bag[ITEM_EGG_RARE] = 1;
  CHECK_EQ((int)p.openEggAnywhere(EGG_RARE, port(true, PET_DEX_MAX)), (int)EGGOPEN_FULL);   // fazenda cheia
  CHECK_EQ((int)p.openEggAnywhere(EGG_RARE, port(false, 0)), (int)EGGOPEN_NO_SD);           // sin SD
  gFarm.fail = true;                                                                         // la SD falla al escribir
  CHECK_EQ((int)p.openEggAnywhere(EGG_RARE, port()), (int)EGGOPEN_NO_SD);
  gFarm.fail = false;
  CHECK(!p.isEgg() && !p.vacant);
  CHECK_EQ((int)p.speciesId, 4);
  CHECK_EQ((int)p.bag[ITEM_EGG_RARE], 1);
  CHECK_EQ((int)gFarm.recs.size(), 0);
  // ya hay uno de su especie en la granja: tampoco
  p.farmReg[(4 - 1) >> 3] |= (uint8_t)(1 << ((4 - 1) & 7));
  CHECK_EQ((int)p.openEggAnywhere(EGG_RARE, port()), (int)EGGOPEN_HAS_ONE);
  CHECK_EQ((int)p.bag[ITEM_EGG_RARE], 1);
}

TEST(bag_egg, sin_huevos_o_con_un_huevo_de_companero_o_despidiendose) {
  Pet p;
  makeBagPet(p, 4);
  CHECK_EQ((int)p.openEggAnywhere(EGG_RARE, port()), (int)EGGOPEN_NONE);  // no tiene
  CHECK_EQ((int)p.openEggAnywhere(EGGSEL_REGION, port()), (int)EGGOPEN_NONE);
  CHECK_EQ((int)p.openEggAnywhere(EGGSEL_BRED, port()), (int)EGGOPEN_NONE);
  p.bag[ITEM_EGG_COMMON] = 1;
  p.startCollect();  // en plena despedida
  CHECK_EQ((int)p.eggOpenCheck(EGG_COMMON, port()), (int)EGGOPEN_BUSY);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK(p.vacant);
  CHECK_EQ((int)p.openEggAnywhere(EGG_COMMON, port()), (int)EGGOPEN_OK);
  // un huevo sin abrir como compañero: no se guarda
  p.bag[ITEM_EGG_RARE] = 1;
  CHECK(p.isEgg() && !p.vacant);
  CHECK_EQ((int)p.eggOpenCheck(EGG_RARE, port()), (int)EGGOPEN_EGG);
  CHECK_EQ((int)p.bag[ITEM_EGG_RARE], 1);
}

TEST(bag_egg, los_de_region_y_los_criados_tambien_abren_con_companero) {
  Pet p;
  makeBagPet(p, 4);
  p.regionEggs = 0x2;  // un huevo de region
  CHECK_EQ((int)p.eggQty(EGGSEL_REGION), 1);
  CHECK_EQ((int)p.openEggAnywhere(EGGSEL_REGION, port()), (int)EGGOPEN_OK);
  CHECK(p.isEgg());
  CHECK_EQ((int)p.regionEggs, 0);
  CHECK_EQ((int)gFarm.recs.size(), 1);
}
