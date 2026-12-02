#pragma once
#include "sport.h"

// Gimnasios (gyms.ino): luchas 3 contra 3 (battle_gym.h). Cada region tiene 8, en orden, y al final
// su liga (alto mando + campeon: la Copa). Los datos (lideres, medallas, equipos) estan en gyms.h.

#define GYMS_PER_REGION 8
#define LEAGUE_SIZE 5  // alto mando (4) + campeon

// dificultad 0..: gimnasio k de la region r = r*8+k; los de la liga, por encima del 8º
static inline uint8_t gymDifficulty(uint8_t region, uint8_t gym) { return region * GYMS_PER_REGION + gym; }
static inline uint8_t leagueDifficulty(uint8_t region, uint8_t member) {
  return region * GYMS_PER_REGION + GYMS_PER_REGION + member;
}

// un pokemon del lider: mejores genes y mas entrenamiento cuanto mas avanzado el gimnasio
static inline Athlete leaderAthlete(int16_t dex, uint8_t difficulty) {
  Athlete a = athleteOf(dex);
  uint8_t g = (uint8_t)(100 + (difficulty / 7 > 10 ? 10 : difficulty / 7));
  a.geneAtk = a.geneDef = a.geneSpe = g;
  uint16_t tr = 8 + difficulty * 13 / 10;
  a.trAtk = a.trDef = a.trSpe = (uint8_t)(tr > 100 ? 100 : tr);
  return a;
}
