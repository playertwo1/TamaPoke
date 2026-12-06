#pragma once
#include <stdint.h>
#include "dex.h"
#include "regions.h"
#include "battle_data.h"

// Treinador de rota ocioso: 3 especies distintas da regiao, sorteadas de forma
// determinista a partir de uma semente. Header puro (sem Arduino) para o teste no PC.

// splitmix32 (finalizador)
static inline uint32_t idleHash(uint32_t x) {
  x += 0x9e3779b9u;
  x = (x ^ (x >> 16)) * 0x85ebca6bu;
  x = (x ^ (x >> 13)) * 0xc2b2ae35u;
  return x ^ (x >> 16);
}

// dex elegivel para treinador de rota na regiao: dentro de REGIONS[region],
// 1 <= dex <= BATTLE_COUNT, rarity != R_LEGENDARIO e != R_NONE
static inline bool idleTrainerOk(uint8_t region, int16_t dex) {
  if (region >= REGION_COUNT) return false;
  if (dex < REGIONS[region].first || dex > REGIONS[region].last) return false;
  if (dex < 1 || dex > BATTLE_COUNT) return false;
  const uint8_t rarity = DEX_TBL[dex].rarity;
  return rarity != R_LEGENDARIO && rarity != R_NONE;
}

// elegivel no bioma pedido (biome < 0 = qualquer bioma) e ainda nao tomado em taken[0..nTaken)
static inline bool idleCandidate(uint8_t region, int16_t dex, int biome,
                                 const int16_t *taken, int nTaken) {
  if (!idleTrainerOk(region, dex)) return false;
  if (biome >= 0 && DEX_TBL[dex].biome != biome) return false;
  for (int i = 0; i < nTaken; ++i)
    if (taken[i] == dex) return false;
  return true;
}

// escolhe o candidato de indice r % total, na ordem da dex; 0 se nao houver nenhum.
// Sem array auxiliar: duas passadas sobre o intervalo da regiao.
static inline int16_t idlePick(uint8_t region, int biome, const int16_t *taken,
                               int nTaken, uint32_t r) {
  const int16_t lo = REGIONS[region].first, hi = REGIONS[region].last;
  int total = 0;
  for (int16_t d = lo; d <= hi; ++d)
    if (idleCandidate(region, d, biome, taken, nTaken)) ++total;
  if (total == 0) return 0;
  int k = (int)(r % (uint32_t)total);
  for (int16_t d = lo; d <= hi; ++d)
    if (idleCandidate(region, d, biome, taken, nTaken) && k-- == 0) return d;
  return 0;
}

// Sorteia 3 dex DIFERENTES e elegiveis da regiao.
// Bioma: entre os biomas 0..5 com pelo menos 3 elegiveis na regiao, escolhe um com
// idleHash(seed) % (numero de biomas validos) e sorteia dentro dele; se nenhum bioma
// tiver 3, sorteia na regiao toda. Cada sorteio encadeia r = idleHash(r) e escolhe
// pelo indice r % n entre os candidatos ainda nao usados.
// Determinista: mesma (region, seed) da o mesmo out. region invalida: out = {0,0,0}.
// forceBiome >= 0 (10.B: el terreno de una ruta): ese bioma si tiene 3 elegibles; si no, como siempre.
static inline void idleTrainer(uint8_t region, uint32_t seed, int16_t out[3], int8_t forceBiome = -1) {
  out[0] = out[1] = out[2] = 0;
  if (region >= REGION_COUNT) return;
  const int16_t lo = REGIONS[region].first, hi = REGIONS[region].last;

  int cnt[6] = {0, 0, 0, 0, 0, 0};
  for (int16_t d = lo; d <= hi; ++d)
    if (idleTrainerOk(region, d) && DEX_TBL[d].biome < 6) ++cnt[DEX_TBL[d].biome];

  int valid = 0;
  for (int b = 0; b < 6; ++b)
    if (cnt[b] >= 3) ++valid;

  uint32_t r = idleHash(seed);
  int biome = -1;  // -1 = regiao toda
  if (forceBiome >= 0 && forceBiome < 6 && cnt[forceBiome] >= 3) {
    biome = forceBiome;
  } else if (valid > 0) {
    int pick = (int)(r % (uint32_t)valid);
    for (int b = 0; b < 6 && biome < 0; ++b)
      if (cnt[b] >= 3 && pick-- == 0) biome = b;
  }

  for (int k = 0; k < 3; ++k) {
    r = idleHash(r);
    out[k] = idlePick(region, biome, out, k, r);
  }
}
