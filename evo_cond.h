#pragma once
// Condiciones reales de evolucion (docs/questionario/2026-12-02-moedas-e-dados-pokemon.md D7, D8): piedra, hora del
// dia y vinculo alto. Solo estan las aristas que EXIGEN algo; una evolucion que no sale aqui sigue siendo por
// nivel como siempre. Tabla curada a mano de las lineas mas conocidas (Gen 1-5): las demas siguen por nivel.
//
// Piedra: la usa el jugador sobre el companero y evoluciona al momento (sin nivel). Hora/vinculo: ademas del
// nivel, de dia (6-18 h) o de noche, y/o con vinculo >= EVO_BOND_MIN. Sin hora (RTC sin dato) la condicion de hora
// no se cumple. Una especie con varias salidas va a la que cumple; sin gatilho, a la de siempre (evolvesTo).
#include <stdint.h>
#include "dex.h"

#define EVO_BOND_MIN 70  // vinculo (0..100) que pide la "amistad"
enum : uint8_t { STONE_FIRE = 0, STONE_WATER, STONE_THUNDER, STONE_LEAF, STONE_MOON, STONE_COUNT };
enum : uint8_t { EC_STONE = 1, EC_BOND, EC_DAY_BOND, EC_NIGHT_BOND, EC_NIGHT };

struct EvoCond { uint16_t from, to; uint8_t kind, arg; };  // arg: piedra (EC_STONE)
static const EvoCond EVO_RULES[] = {
  // piedra de fuego
  {37, 38, EC_STONE, STONE_FIRE}, {58, 59, EC_STONE, STONE_FIRE}, {133, 136, EC_STONE, STONE_FIRE},
  // piedra de agua
  {61, 62, EC_STONE, STONE_WATER}, {90, 91, EC_STONE, STONE_WATER}, {120, 121, EC_STONE, STONE_WATER},
  {271, 272, EC_STONE, STONE_WATER},
  // piedra del trueno
  {25, 26, EC_STONE, STONE_THUNDER}, {133, 135, EC_STONE, STONE_THUNDER}, {603, 604, EC_STONE, STONE_THUNDER},
  // piedra hoja
  {44, 45, EC_STONE, STONE_LEAF}, {70, 71, EC_STONE, STONE_LEAF}, {102, 103, EC_STONE, STONE_LEAF},
  {274, 275, EC_STONE, STONE_LEAF}, {511, 512, EC_STONE, STONE_LEAF}, {133, 470, EC_STONE, STONE_LEAF},
  // piedra lunar
  {30, 31, EC_STONE, STONE_MOON}, {33, 34, EC_STONE, STONE_MOON}, {35, 36, EC_STONE, STONE_MOON},
  {39, 40, EC_STONE, STONE_MOON}, {300, 301, EC_STONE, STONE_MOON}, {517, 518, EC_STONE, STONE_MOON}, {133, 471, EC_STONE, STONE_MOON},
  // hora del dia + vinculo, o solo vinculo
  {133, 196, EC_DAY_BOND, 0}, {133, 197, EC_NIGHT_BOND, 0}, {133, 700, EC_BOND, 0},
  {406, 315, EC_DAY_BOND, 0}, {433, 358, EC_NIGHT_BOND, 0}, {447, 448, EC_DAY_BOND, 0}, {215, 461, EC_NIGHT, 0},
  {172, 25, EC_BOND, 0}, {173, 35, EC_BOND, 0}, {174, 39, EC_BOND, 0}, {175, 176, EC_BOND, 0}, {42, 169, EC_BOND, 0},
  {113, 242, EC_BOND, 0}, {298, 183, EC_BOND, 0}, {446, 143, EC_BOND, 0}, {427, 428, EC_BOND, 0},
  {541, 542, EC_BOND, 0}, {527, 528, EC_BOND, 0},
};
#define EVO_RULE_COUNT ((int)(sizeof(EVO_RULES) / sizeof(EVO_RULES[0])))

static inline const EvoCond *evoCondOf(uint16_t from, uint16_t to) {
  for (int i = 0; i < EVO_RULE_COUNT; ++i)
    if (EVO_RULES[i].from == from && EVO_RULES[i].to == to) return &EVO_RULES[i];
  return nullptr;
}

// la especie a la que lleva usar esa piedra sobre `from` (0 = no hace nada)
static inline uint16_t evoStoneTarget(uint16_t from, uint8_t stone) {
  for (int i = 0; i < EVO_RULE_COUNT; ++i)
    if (EVO_RULES[i].from == from && EVO_RULES[i].kind == EC_STONE && EVO_RULES[i].arg == stone) return EVO_RULES[i].to;
  return 0;
}

// de dia: 6:00-17:59 hora local; hour -1 = no se sabe (RTC sin dato)
static inline bool evoIsDay(int hour) { return hour >= 6 && hour < 18; }

enum : uint8_t { EW_OK = 0, EW_CLOCK, EW_DAY, EW_NIGHT, EW_BOND };

// ¿se cumple la condicion de hora/vinculo de esta arista (no de piedra)? Si no, EW_* dice la que falta
static inline uint8_t evoCondWhy(const EvoCond *c, int hour, uint8_t bond) {
  if (!c) return EW_OK;
  const bool needTime = c->kind == EC_DAY_BOND || c->kind == EC_NIGHT_BOND || c->kind == EC_NIGHT;
  const bool needBond = c->kind == EC_DAY_BOND || c->kind == EC_NIGHT_BOND || c->kind == EC_BOND;
  const bool wantDay = c->kind == EC_DAY_BOND;
  if (needTime) {
    if (hour < 0) return EW_CLOCK;
    if (wantDay != evoIsDay(hour)) return wantDay ? EW_DAY : EW_NIGHT;
  }
  if (needBond && bond < EVO_BOND_MIN) return EW_BOND;
  return EW_OK;
}

// Destinos de `from` por nivel (sin piedra) que cumplen sus condiciones ahora: los de condicion cumplida primero.
// out recibe de las salidas candidatas (de entre `cand[0..nCand)`); devuelve cuantos. why recibe, si ninguno sirve, el
// motivo de la primera que falla (EW_OK si no hay ninguna salida por nivel: solo piedra).
static inline int evoLevelTargets(uint16_t from, const int16_t *cand, int nCand, int hour, uint8_t bond,
                                  int16_t *out, uint8_t *why, bool *stoneOnly) {
  int n = 0;
  uint8_t firstWhy = EW_OK;
  bool anyLevelEdge = false;
  for (int pass = 0; pass < 2; ++pass) {  // 0: las de condicion cumplida; 1: las llanas (solo si ninguna de la 0 sirve)
    if (pass == 1 && n > 0) break;
    for (int i = 0; i < nCand; ++i) {
      const EvoCond *c = evoCondOf(from, cand[i]);
      if (c && c->kind == EC_STONE) continue;
      if (pass == 0 && !c) continue;
      if (pass == 1 && c) continue;
      anyLevelEdge = true;
      const uint8_t w = evoCondWhy(c, hour, bond);
      if (w == EW_OK) out[n++] = cand[i];
      else if (firstWhy == EW_OK) firstWhy = w;
    }
  }
  if (why) *why = n ? (uint8_t)EW_OK : firstWhy;
  if (stoneOnly) *stoneOnly = !anyLevelEdge;
  return n;
}
