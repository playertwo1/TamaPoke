// Fase 8.13: huella de lutas SIN terreno (golpes 0..157, que ya existian antes de los terrenos). El valor esperado de
// test_terrain.cpp salio del motor de la 8.12 (HEAD de la rama antes de la 8.13: `golden_terrain.cpp` compilado contra ese arbol).
// Si el motor sin terreno cambia un solo evento, un solo rng o un solo HP final, la huella cambia.
#pragma once
#include <cstdint>
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../pet.h"
#include "../battle_moveset.h"
#include "../battle_replay.h"

struct TerrainGolden {
  uint64_t hash = 1469598103934665603ull;
  int fights = 0, maxLog = 0;
  uint32_t winners[2] = {0, 0};
  void mix(uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      hash ^= (v >> (8 * i)) & 0xff;
      hash *= 1099511628211ull;
    }
  }
};

// n lutas 3v3 de equipos al azar, con objetos, bayas, clima, golpes elegidos entre los 158 de la 8.12 (apoyos incluidos) y status de rival.
static inline TerrainGolden terrainGoldenRun(int n) {
  TerrainGolden g;
  for (uint32_t seed = 1; seed <= (uint32_t)n; ++seed) {
    uint32_t rng = seed * 2654435761u ^ 0x5bd1e995u;
    Athlete team[2][3];
    uint8_t lv[2][3];
    for (int slot = 0; slot < 6; ++slot) {
      Athlete& a = team[slot / 3][slot % 3];
      a = athleteOf(1 + battleRandom(rng) % BATTLE_COUNT);
      a.held = (uint8_t)(battleRandom(rng) % 3 == 0 ? HELD_SASH : battleRandom(rng) % 2 ? HELD_LEFTOVERS : HELD_NONE);
      a.kit = (uint8_t)(battleRandom(rng) % 2 ? (KIT_BERRY_HEAL | KIT_BERRY_CURE) : 0);
      for (int k = 0; k < 4; ++k) a.moves[k] = (uint8_t)(1 + battleRandom(rng) % 158);
      lv[slot / 3][slot % 3] = (uint8_t)(35 + battleRandom(rng) % 60);
    }
    BattleState s;
    battleInit(s, team, lv, seed, nullptr, (uint8_t)(battleRandom(rng) % BW_COUNT), true);
    BattleLog log = {};
    const uint8_t winner = battleRun(s, log);
    g.mix(winner);
    g.mix(s.turn);
    g.mix(s.rng);
    g.mix(log.n);
    for (uint16_t i = 0; i < log.n; ++i) g.mix(uint64_t(log.ev[i].turn) | uint64_t(log.ev[i].actor) << 8 | uint64_t(log.ev[i].type) << 16 | uint64_t(log.ev[i].value) << 24);
    for (int slot = 0; slot < 6; ++slot) g.mix(battleSlot(s, slot).hp);
    ++g.fights;
    ++g.winners[winner & 1];
    if (log.n > g.maxLog) g.maxLog = log.n;
  }
  return g;
}

// Segunda huella: los conjuntos automaticos de golpes (battleAutoMoves) de las 1025 especies a seis niveles. El terreno solo puede
// entrar en el hueco de un conjunto (terrainSetHasTerrain); todos los demas deben ser los de la 8.12, bit a bit.
static inline uint64_t terrainSetHash(uint16_t dex, uint16_t lv, const BMoveId m[4]) {
  uint64_t h = 1469598103934665603ull;
  auto enc = [](BMoveId id) -> uint64_t { return id == BATTLE_MOVE_STD ? 255u : id; };
  const uint64_t v[6] = {dex, lv, enc(m[0]), enc(m[1]), enc(m[2]), enc(m[3])};
  for (uint64_t x : v) {
    h ^= x;
    h *= 1099511628211ull;
  }
  return h;
}
static const uint16_t TERRAIN_SET_LEVELS[6] = {1, 15, 30, 50, 70, 100};
