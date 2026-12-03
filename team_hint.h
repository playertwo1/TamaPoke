#pragma once
// Fase 7.6: la dica de ventaja en la pantalla de elegir el equipo. Logica pura (test/test_team_hint.cpp).
// Para un candidato y el equipo rival (3 especies): +1 por cada rival al que uno de sus tipos pega super efectivo
// (x2 o mas), -1 por cada rival cuyo tipo le pega super efectivo a el. Rango -3..+3.
#include <stdint.h>
#include "battle_data.h"

// eficacia en cuartos (0, 1, 2, 4 por tipo del defensor; el producto: 4 = x1, 8 = x2, 16 = x4) de un tipo contra una especie
static inline int teamHintQuarters(uint8_t atkType, uint16_t defDex) {
  const int q[] = {0, 1, 2, 4};
  const uint8_t t1 = battleType1(defDex), t2 = battleType2(defDex);
  return q[battleTypeEffectiveness(atkType, t1)] * (t2 == BATTLE_TYPE_NONE ? 2 : q[battleTypeEffectiveness(atkType, t2)]);
}

static inline bool teamHintHits(uint16_t atkDex, uint16_t defDex) {  // algun tipo de atkDex es super efectivo contra defDex
  if (atkDex < 1 || atkDex > BATTLE_COUNT || defDex < 1 || defDex > BATTLE_COUNT) return false;
  const uint8_t t1 = battleType1(atkDex), t2 = battleType2(atkDex);
  return teamHintQuarters(t1, defDex) >= 8 || (t2 != BATTLE_TYPE_NONE && teamHintQuarters(t2, defDex) >= 8);
}

static inline int teamHintScore(uint16_t candidate, const int16_t foe[3]) {
  int score = 0;
  for (int i = 0; i < 3; ++i) {
    if (foe[i] < 1) continue;
    if (teamHintHits(candidate, (uint16_t)foe[i])) ++score;
    if (teamHintHits((uint16_t)foe[i], candidate)) --score;
  }
  return score;
}
