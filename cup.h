#pragma once
#include <stdint.h>
// Premio de la Copa (docs/battle/MENU.md). Logica pura, sin el motor de batalla (pet.cpp la usa).

// Premio de una Copa ganada: uno sorteado entre diez casillas con la misma probabilidad (Q-D5; 9.C: +6 objetos de campo).
// El amuleto shiny solo se da una vez (charmWon): en su lugar, un huevo shiny.
enum CupPrize : uint8_t { CUP_EGG_LEGEND, CUP_MEGA_STONE, CUP_ABILITY_DISC, CUP_SHINY_CHARM, CUP_EGG_SHINY,
                          CUP_UMBRELLA, CUP_CRYSTAL, CUP_CAPE_RAIN, CUP_CAPE_SUN, CUP_CAPE_SNOW, CUP_CAPE_STORM };
enum : uint8_t { CUP_SLOTS = 10 };

static inline CupPrize menuCupPrize(uint32_t rnd, bool charmWon) {
  switch (rnd % CUP_SLOTS) {
    case 0: return CUP_EGG_LEGEND;
    case 1: return CUP_MEGA_STONE;
    case 2: return CUP_ABILITY_DISC;
    case 3: return charmWon ? CUP_EGG_SHINY : CUP_SHINY_CHARM;
    default: return (CupPrize)(CUP_UMBRELLA + (rnd % CUP_SLOTS) - 4);
  }
}
static inline bool menuCupPrizeIsField(CupPrize p) { return p >= CUP_UMBRELLA; }
