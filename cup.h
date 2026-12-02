#pragma once
#include <stdint.h>
// Premio de la Copa (docs/battle/MENU.md). Logica pura, sin el motor de batalla (pet.cpp la usa).

// Premio de una Copa ganada (Q-D5): uno sorteado entre cuatro, con la misma probabilidad. El amuleto
// shiny solo se da una vez (charmWon): en su lugar, un huevo shiny.
enum CupPrize : uint8_t { CUP_EGG_LEGEND, CUP_MEGA_STONE, CUP_ABILITY_DISC, CUP_SHINY_CHARM, CUP_EGG_SHINY };

static inline CupPrize menuCupPrize(uint32_t rnd, bool charmWon) {
  switch (rnd % 4) {
    case 0: return CUP_EGG_LEGEND;
    case 1: return CUP_MEGA_STONE;
    case 2: return CUP_ABILITY_DISC;
    default: return charmWon ? CUP_EGG_SHINY : CUP_SHINY_CHARM;
  }
}
