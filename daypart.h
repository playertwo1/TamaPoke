#pragma once
// Faixas do dia e clima regional (F11-C, docs/planos/2026-12-10-f11-c-surto-horarios.md).
// Logica pura: sem Arduino nem NVS (testada em test/test_outbreak.cpp).
#include <stdint.h>
#include "battle_data.h"
#include "battle_wx.h"
#include "idle_trainer.h"
#include "regions.h"
#include "sport.h"

enum : uint8_t { DP_MORNING = 0, DP_DAY, DP_DUSK, DP_NIGHT, DP_COUNT };
constexpr uint8_t DP_SWAP_PCT = 60;

// Faixa do dia pela hora local (epoch local em segundos). 0 = sem relogio -> DP_DAY.
// Manha 6-11h, Dia 12-17h, Tarde 18-20h, Noite 21-5h.
static inline uint8_t dpOf(uint32_t localEpoch) {
  if (!localEpoch) return DP_DAY;
  const uint32_t h = (localEpoch / 3600u) % 24u;
  if (h >= 6u && h <= 11u) return DP_MORNING;
  if (h >= 12u && h <= 17u) return DP_DAY;
  if (h >= 18u && h <= 20u) return DP_DUSK;
  return DP_NIGHT;
}

// Tipos preferidos por faixa (tipo 1 da especie). DP_DAY aceita todos.
static inline bool dpTypeFits(uint8_t dp, uint8_t type) {
  switch (dp) {
    case DP_MORNING:
      return type == TY_GRASS || type == TY_BUG || type == TY_FLYING ||
             type == TY_NORMAL || type == TY_FAIRY;
    case DP_DAY:
      return true;
    case DP_DUSK:
      return type == TY_FIRE || type == TY_GROUND || type == TY_ROCK ||
             type == TY_FIGHTING;
    case DP_NIGHT:
      return type == TY_DARK || type == TY_GHOST || type == TY_POISON ||
             type == TY_PSYCHIC || type == TY_ICE;
    default:
      return false;
  }
}

// Ajusta os 3 rivais de um no selvagem para a faixa do dia:
// - DP_DAY nao altera nada;
// - so troca foes[i] != 0, com DP_SWAP_PCT % de chance cada;
// - os 3 continuam distintos e validos na regiao (e no bioma quando >= 0);
// - sem candidato, mantem o original.
static inline void dpApply(uint8_t dp, uint8_t region, int8_t biome, uint32_t seed, int16_t foes[3]) {
  if (dp == DP_DAY || dp >= DP_COUNT || region >= REGION_COUNT) return;
  const int16_t lo = REGIONS[region].first, hi = REGIONS[region].last;
  uint32_t r = idleHash(seed);
  for (int i = 0; i < 3; ++i) {
    if (!foes[i]) continue;
    r = idleHash(r);
    if (r % 100u >= DP_SWAP_PCT) continue;
    r = idleHash(r);
    int total = 0;
    for (int16_t d = lo; d <= hi; ++d) {
      if (idleCandidate(region, d, biome, foes, 3) && dpTypeFits(dp, battleType1((uint16_t)d)))
        ++total;
    }
    if (!total) continue;
    int k = (int)(r % (uint32_t)total);
    for (int16_t d = lo; d <= hi; ++d) {
      if (idleCandidate(region, d, biome, foes, 3) && dpTypeFits(dp, battleType1((uint16_t)d)) &&
          k-- == 0) {
        foes[i] = d;
        break;
      }
    }
  }
}

// Clima regional deterministico por (region, day): BW_NONE 60%, SUN 20%, RAIN 15%, SNOW 5%.
// day == 0 -> BW_NONE.
static inline uint8_t dpRegionWx(uint8_t region, uint32_t day) {
  if (!day || region >= REGION_COUNT) return BW_NONE;
  const uint32_t h = idleHash(day ^ ((uint32_t)region * 0x9E3779B9u) ^ 0x57EA74u) % 100u;
  if (h < 60u) return BW_NONE;
  if (h < 80u) return BW_SUN;
  if (h < 95u) return BW_RAIN;
  return BW_SNOW;
}
