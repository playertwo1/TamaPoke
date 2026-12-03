#pragma once
// Naturaleza real de los juegos (docs/questionario/2026-12-02-moedas-e-dados-pokemon.md D6, D9): 25 naturezas,
// cada una sube un 10 % un atributo y baja otro 10 % (las 5 neutras no cambian nada). Convive con la "manía"
// de cuidado (NAT_EASY..NAT_LAZY, pet.h), que sigue afectando al cuidado.
//
// Se guarda como natReal 1..25 (0 = sin tirar: un save viejo; se le da una por semilla y ya queda). El indice
// de los juegos es 0..24 = sube * 5 + baja, con los atributos en el orden de los juegos: Atq, Def, Vel, AtqEsp, DefEsp.
#include <stdint.h>

#define NATURE_COUNT 25
static const uint8_t NATURE_STAT_OF_GAME_ORDER[5] = { 0, 1, 4, 2, 3 };  // orden de los juegos -> indice del motor (Atq,Def,AtqE,DefE,Vel)

static inline uint8_t natureUp(uint8_t natReal) { return natReal >= 1 && natReal <= NATURE_COUNT ? (natReal - 1) / 5 : 0; }
static inline uint8_t natureDown(uint8_t natReal) { return natReal >= 1 && natReal <= NATURE_COUNT ? (natReal - 1) % 5 : 0; }
static inline bool natureNeutral(uint8_t natReal) { return natureUp(natReal) == natureDown(natReal); }

// % que multiplica al atributo stat (0..4 en el orden del motor: Atq, Def, AtqE, DefE, Vel): 90, 100 o 110
static inline int natureMulPct(uint8_t natReal, int stat) {
  if (natureNeutral(natReal)) return 100;
  if (stat == NATURE_STAT_OF_GAME_ORDER[natureUp(natReal)]) return 110;
  if (stat == NATURE_STAT_OF_GAME_ORDER[natureDown(natReal)]) return 90;
  return 100;
}

static const char *const NATURE_NAME[NATURE_COUNT] = {
  "Hardy", "Lonely", "Brave", "Adamant", "Naughty",
  "Bold", "Docile", "Relaxed", "Impish", "Lax",
  "Timid", "Hasty", "Serious", "Jolly", "Naive",
  "Modest", "Mild", "Quiet", "Bashful", "Rash",
  "Calm", "Gentle", "Sassy", "Careful", "Quirky",
};
static inline const char *natureName(uint8_t natReal) { return natReal >= 1 && natReal <= NATURE_COUNT ? NATURE_NAME[natReal - 1] : "-"; }

// nombres cortos de los atributos para la ficha: "+Atq -AtqE"
static const char *const NATURE_STAT_TAG[5] = { "Atk", "Def", "Spe", "SpA", "SpD" };  // orden de los juegos
static inline const char *natureUpTag(uint8_t natReal) { return NATURE_STAT_TAG[natureUp(natReal)]; }
static inline const char *natureDownTag(uint8_t natReal) { return NATURE_STAT_TAG[natureDown(natReal)]; }

// la naturaleza que le toca a un individuo sin ella (save viejo, recluta): estable para la misma semilla
static inline uint8_t natureOfSeed(uint32_t seed) {
  uint32_t h = seed * 2654435761u;
  h ^= h >> 15;
  return (uint8_t)(1 + h % NATURE_COUNT);
}
