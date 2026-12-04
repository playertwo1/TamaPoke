#pragma once
// Fase 7.14 - Premio de lider. La primera victoria contra cada uno de los 117 lideres (72 gimnasios, 36
// miembros del alto mando y 9 campeones) entrega 1 objeto del catalogo existente (7.10 HELD_*, faja de
// poder), una sola vez. Aqui, la regla (pura, sin pantalla) y el gancho que la llama; la marca de lo ya
// entregado vive en Pet (rewardDone, NVS "rwd").
//
// Regla (por el tipo del lider; sin objeto nuevo en el motor):
//   gimnasio:  Fuego/Agua/Planta/Electrico -> la placa de su tipo (+20 % a ese tipo)
//              fisicos (Lucha, Roca, Tierra, Acero, Bicho, Volador) -> Chaleco Solido (-20 % fisico)
//              especiales (Psiquico, Fantasma, Dragon, Hielo, Hada, Veneno, Siniestro) -> Chaleco Especial
//              Normal (y sin tipo) -> Sobras
//   alto mando: Faja Focal (1o y 3o) o Sobras (2o y 4o): alterna por posicion
//   campeon:    Faja de Poder
// Las bayas de resistencia (7.11) no entran: se gastan en la lucha, no son un premio "raro".
#include <stdint.h>
#include "pet.h"
#include "sport.h"
#include "gyms.h"

#define REWARD_GYMS (9 * 8)                        // 72: indices 0..71 = region * 8 + gimnasio
#define REWARD_LEAGUE (9 * 5)                      // 45: indices 72..116 = 72 + region * 5 + miembro (4 = campeon)
#define REWARD_COUNT (REWARD_GYMS + REWARD_LEAGUE)  // 117 lideres
static_assert(REWARD_COUNT == PET_REWARD_COUNT, "la marca de Pet cubre a los 117");

static inline uint8_t rewardGymIndex(uint8_t region, uint8_t gym) { return (uint8_t)(region * 8 + gym); }
static inline uint8_t rewardLeagueIndex(uint8_t region, uint8_t member) {
  return (uint8_t)(REWARD_GYMS + region * 5 + member);
}

// el objeto de un gimnasio segun el tipo de su lider (TY_*; 0xFF u otro: Sobras)
static inline uint8_t rewardItemOfGymType(uint8_t type) {
  switch (type) {
    case TY_FIRE: return ITEM_HELD_PLATE_FIRE;
    case TY_WATER: return ITEM_HELD_PLATE_WATER;
    case TY_GRASS: return ITEM_HELD_PLATE_GRASS;
    case TY_ELECTRIC: return ITEM_HELD_PLATE_ELECTRIC;
    case TY_FIGHTING: case TY_ROCK: case TY_GROUND: case TY_STEEL: case TY_BUG: case TY_FLYING:
      return ITEM_HELD_GUARD_PHYS;
    case TY_PSYCHIC: case TY_GHOST: case TY_DRAGON: case TY_ICE: case TY_FAIRY: case TY_POISON: case TY_DARK:
      return ITEM_HELD_GUARD_SPEC;
    default: return ITEM_HELD_LEFTOVERS;
  }
}

// el objeto del miembro m de la liga de la region (0..3 alto mando, 4 campeon)
static inline uint8_t rewardItemOfLeague(uint8_t member) {
  if (member >= 4) return ITEM_HELD_POWER;
  return member % 2 == 0 ? ITEM_HELD_SASH : ITEM_HELD_LEFTOVERS;
}

static inline uint8_t rewardGymItem(uint8_t region, uint8_t gym) {
  return region < 9 && gym < 8 ? rewardItemOfGymType(GYMS[region][gym].leader.type) : (uint8_t)0xFF;
}
static inline uint8_t rewardLeagueItem(uint8_t region, uint8_t member) {
  return region < 9 && member < 5 ? rewardItemOfLeague(member) : (uint8_t)0xFF;
}

// Ganchos: se llaman en la MISMA condicion en que se da la medalla (newBadge = winGym devolvio true: la
// primera vez) o en que se vence a un miembro de la liga (practice = lucha de la consola: nada). Devuelven el
// objeto entregado, o 0xFF (ya entregado antes, derrota, practica o indice fuera de rango).
static inline uint8_t rewardOnGymWin(Pet &p, uint8_t region, uint8_t gym, bool newBadge) {
  return newBadge ? p.claimReward(rewardGymIndex(region, gym), rewardGymItem(region, gym)) : (uint8_t)0xFF;
}
static inline uint8_t rewardOnLeagueWin(Pet &p, uint8_t region, uint8_t member, bool won, bool practice) {
  if (!won || practice) return 0xFF;
  return p.claimReward(rewardLeagueIndex(region, member), rewardLeagueItem(region, member));
}
