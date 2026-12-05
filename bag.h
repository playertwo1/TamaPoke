#pragma once
// 8.17 Bolsa: que objeto va en que pestaña, a quien se puede dar y que lista sale. Logica pura (sin pantalla):
// la tela esta en bag.ino y los tests en test/test_bag.cpp. Lo que hace cada objeto sigue en pet.cpp.
#include "pet.h"

enum : uint8_t { BAGTAB_EVO = 0, BAGTAB_TRAIN, BAGTAB_BERRY, BAGTAB_HELD, BAGTAB_EGG, BAGTAB_OTHER, BAGTAB_COUNT };

// en la pestaña de huevos, ademas de los de la mochila: el de region y el criado (no son objetos de la mochila)
#define BAG_ID_REGION ITEM_COUNT
#define BAG_ID_BRED (ITEM_COUNT + 1)
#define BAG_IDS (ITEM_COUNT + 2)

// a quien se puede dar (mascara)
enum : uint8_t {
  BAGT_PARTNER = 1,  // el compañero
  BAGT_FARM = 2,     // uno de la granja (solo lo que la logica de la ficha de la granja admite: recUseItem)
  BAGT_EGG = 4,      // es un huevo: se abre (con confirmacion)
  BAGT_INFO = 8      // se usa solo (amuleto, trozos) o en otra pantalla (disco): solo avisa
};

static inline bool bagIsEgg(uint8_t id) {
  return id == BAG_ID_REGION || id == BAG_ID_BRED || id == ITEM_EGG_COMMON || id == ITEM_EGG_RARE || id == ITEM_EGG_LEGEND ||
         id == ITEM_EGG_WATER || id == ITEM_EGG_FOSSIL || id == ITEM_EGG_SHINY;
}

static inline uint8_t bagTabOf(uint8_t id) {
  if (bagIsEgg(id)) return BAGTAB_EGG;
  if (id == ITEM_POTION_EVO || id == ITEM_MEGA_STONE || (id >= ITEM_STONE_FIRE && id <= ITEM_STONE_MOON)) return BAGTAB_EVO;
  if (id == ITEM_POTION_STR || id == ITEM_POTION_SPD || id == ITEM_POTION_END || (id >= ITEM_VIT_HP && id <= ITEM_VIT_SPD) ||
      (id >= ITEM_FRUIT_STA && id <= ITEM_FRUIT_GOLD) || id == ITEM_X_ATTACK || id == ITEM_MINT || id == ITEM_SHINY_CANDY)
    return BAGTAB_TRAIN;
  if (id == ITEM_BERRY_HEAL || id == ITEM_BERRY_CURE || (id >= ITEM_BERRY_RESIST_FIRE && id <= ITEM_BERRY_RESIST_GRASS)) return BAGTAB_BERRY;
  if (heldOfItem(id) != HELD_NONE) return BAGTAB_HELD;
  return BAGTAB_OTHER;
}

static inline uint8_t bagTargetsOf(uint8_t id) {
  if (bagIsEgg(id)) return BAGT_EGG;
  if (id == ITEM_SHINY_CHARM || id == ITEM_MEGA_SHARD || id == ITEM_ABILITY_DISC) return BAGT_INFO;
  return bagFarmAccepts(id) ? (uint8_t)(BAGT_PARTNER | BAGT_FARM) : (uint8_t)BAGT_PARTNER;
}

static inline uint16_t bagQty(const Pet &p, uint8_t id) {
  if (id == BAG_ID_REGION) return p.eggQty(EGGSEL_REGION);
  if (id == BAG_ID_BRED) return p.eggQty(EGGSEL_BRED);
  return id < ITEM_COUNT ? p.bag[id] : 0;
}

// del id de la Bolsa al huevo a abrir (EGGSEL_* o tipo 0..EGG_KINDS-1); 0xFF = no es un huevo
static inline uint8_t bagEggSel(uint8_t id) {
  if (id == BAG_ID_REGION) return EGGSEL_REGION;
  if (id == BAG_ID_BRED) return EGGSEL_BRED;
  for (uint8_t k = 0; k < EGG_KINDS; k++)
    if (eggItem(k) == id) return k;
  return 0xFF;
}

// los objetos de una pestaña con cantidad > 0, en el orden de los ids. want: mascara BAGT_* que tiene que admitir
// (0 = todos). Devuelve cuantos entran en out[max]
static inline int bagList(const Pet &p, uint8_t tab, uint8_t want, uint8_t *out, int max) {
  int n = 0;
  for (int id = 0; id < BAG_IDS && n < max; id++) {
    if (bagTabOf((uint8_t)id) != tab || bagQty(p, (uint8_t)id) == 0) continue;
    if (want && !(bagTargetsOf((uint8_t)id) & want)) continue;
    out[n++] = (uint8_t)id;
  }
  return n;
}
