#pragma once
// Trilha de nos das Rotas (Fase 6, passo 3, docs/battle/FASE6-MAPA.md). Logica pura: so o sorteio
// do layout, do item e do mais forte dos 3 selvagens (testada em test/test_idle_trail.cpp).
#include <stdint.h>
#include "idle_trainer.h"  // idleHash, battle_data.h (battleBase)

constexpr uint8_t TRAIL_LEN = 10;
enum : uint8_t { NODE_TRAINER = 0, NODE_ITEM, NODE_WILD, NODE_LEADER, NODE_KINDS };

constexpr uint8_t IDLE_ITEM_KINDS = 5;  // 0..3 itens basicos de cuidado, 4 = ovo raro (idle_battle.h mapeia para ITEM_*)

// Layout de (region, lap): out[0..8] = 6 treinadores, 1 item e 2 selvagens embaralhados
// (Fisher-Yates com idleHash encadeado); out[9] = lider. lap usa so 4 bits.
static inline void trailLayout(uint8_t region, uint8_t lap, uint8_t out[TRAIL_LEN]) {
  uint8_t n = 0;
  for (int i = 0; i < 6; ++i) out[n++] = NODE_TRAINER;
  out[n++] = NODE_ITEM;
  out[n++] = NODE_WILD;
  out[n++] = NODE_WILD;
  uint32_t r = idleHash(0x7A11C0DEu ^ ((uint32_t)region << 4) ^ (lap & 15));
  for (int i = 8; i > 0; --i) {
    r = idleHash(r);
    const int j = (int)(r % (uint32_t)(i + 1));
    const uint8_t tmp = out[i];
    out[i] = out[j];
    out[j] = tmp;
  }
  out[TRAIL_LEN - 1] = NODE_LEADER;
}

// Premio do no de item (e do lider): ovo raro com eggPct % de chance (kind 4), senao um dos 4
// itens basicos (kind 0..3) por sorteio.
static inline uint8_t trailItemRoll(uint32_t rnd, uint8_t eggPct) {
  if (rnd % 100 < eggPct) return IDLE_ITEM_KINDS - 1;
  return (uint8_t)((rnd / 100) % (IDLE_ITEM_KINDS - 1));
}

// Forca de uma especie: soma das 6 bases (0 fora de 1..BATTLE_COUNT).
static inline uint16_t trailStrength(int16_t dex) {
  if (dex < 1 || dex > BATTLE_COUNT) return 0;
  uint16_t sum = 0;
  for (int k = 0; k < 6; ++k) sum += battleBase((uint16_t)dex, (uint8_t)k);
  return sum;
}

// Indices 0..2 dos 3 selvagens do mais forte ao menos forte; empate: o menor indice primeiro.
static inline void trailStrongestOrder(const int16_t foes[3], uint8_t order[3]) {
  order[0] = 0;
  order[1] = 1;
  order[2] = 2;
  for (int i = 1; i < 3; ++i)  // insercao estavel
    for (int j = i; j > 0 && trailStrength(foes[order[j]]) > trailStrength(foes[order[j - 1]]); --j) {
      const uint8_t tmp = order[j];
      order[j] = order[j - 1];
      order[j - 1] = tmp;
    }
}
