#pragma once
// Fase 9.B: bonus de coleccion por tipo (docs/battle/fase9/F9-B-BONUS-COLECCION.md). Logica pura.
// Cuenta, por tipo PRINCIPAL, los bichos de la granja con nivel >= COL_MIN_LEVEL; 3/6/9/12 del mismo tipo dan
// +1/+2/+3,5/+5 % en los 6 atributos finales. Un bicho con dos tipos usa el mayor de los dos bonus. Sin campo en el save.
#include <stdint.h>
#include "battle_data.h"
#include "sport.h"

enum : uint8_t { COL_MIN_LEVEL = 10, COL_TIERS = 4 };
static const uint8_t COL_STEP[COL_TIERS] = {3, 6, 9, 12};      // cuantos del tipo para cada escalon
static const uint8_t COL_TENTHS[COL_TIERS] = {10, 20, 35, 50};  // bonus en decimas de % (1 %, 2 %, 3,5 %, 5 %)

// escalon alcanzado (0 = ninguno, 1..4)
static inline uint8_t colTier(uint8_t count) {
  uint8_t t = 0;
  for (int i = 0; i < COL_TIERS; ++i)
    if (count >= COL_STEP[i]) t = i + 1;
  return t;
}
// bonus en decimas de % de un tipo con `count` bichos
static inline uint8_t colTenths(uint8_t count) {
  const uint8_t t = colTier(count);
  return t ? COL_TENTHS[t - 1] : 0;
}
// suma el bonus (decimas de %) a un atributo: redondeado hacia abajo, minimo +1 si hay bonus
static inline int colApply(int v, int tenths) {
  if (tenths <= 0) return v;
  const int add = v * tenths / 1000;
  return v + (add < 1 ? 1 : add);
}

// cuenta por tipo principal: n[TY_COUNT] (puesta a 0 antes). dex/lv: la lista de la granja
static inline void colCount(uint8_t n[TY_COUNT], const int16_t *dex, const uint16_t *lv, int count) {
  for (int i = 0; i < TY_COUNT; ++i) n[i] = 0;
  for (int i = 0; i < count; ++i) {
    if (dex[i] < 1 || dex[i] > BATTLE_COUNT || lv[i] < COL_MIN_LEVEL) continue;
    const uint8_t t = battleType1(dex[i]);
    if (t < TY_COUNT && n[t] < 255) ++n[t];
  }
}
// bonus (decimas de %) de una especie dada la cuenta: el mayor de sus dos tipos
static inline uint8_t colBonusOf(const uint8_t n[TY_COUNT], int16_t dex) {
  if (dex < 1 || dex > BATTLE_COUNT) return 0;
  uint8_t best = 0;
  const uint8_t t1 = battleType1(dex), t2 = battleType2(dex);
  if (t1 < TY_COUNT) best = colTenths(n[t1]);
  if (t2 < TY_COUNT) { const uint8_t b = colTenths(n[t2]); if (b > best) best = b; }
  return best;
}
