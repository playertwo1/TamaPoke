#pragma once
// Sorte del dia del Ocio (docs/battle/LAZER.md, D12): sorteada por (semilla del save, dia local).
// Logica pura, sin Arduino (test/test_lazer.cpp). Los tres niveles son los de siempre: los usan
// el huerto, la pesca, la mina y la expedicion (fun.h).
#include <stdint.h>

enum : uint8_t { LUCK_NONE = 0, LUCK_PLAYED, LUCK_WON };  // normal / buena / muy buena

static inline uint32_t luckMix(uint32_t x) {  // splitmix32
  x += 0x9e3779b9u;
  x = (x ^ (x >> 16)) * 0x85ebca6bu;
  x = (x ^ (x >> 13)) * 0xc2b2ae35u;
  return x ^ (x >> 16);
}

// day = dia local (epoch local / 86400); 0 = sin reloj: sin suerte. 40 % normal, 40 % buena, 20 % muy buena.
// Determinista: el mismo (seed, day) da lo mismo todo el dia y tras reiniciar.
static inline uint8_t luckOfDay(uint32_t seed, uint32_t day) {
  if (!day) return LUCK_NONE;
  const uint32_t r = luckMix(seed ^ luckMix(day)) % 100;
  return r < 40 ? LUCK_NONE : r < 80 ? LUCK_PLAYED : LUCK_WON;
}
