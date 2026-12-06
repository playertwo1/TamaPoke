#pragma once

#include "../battle_moveset.h"
#include <cstdlib>
#include <cstring>

// Por defecto se usan los golpes del juego; =0 recupera el golpe estandar del jugador.
static inline bool simPlayerMovesEnabled() {
  static const char* const value = std::getenv("TAMAPOKE_SIM_PLAYER_MOVES");
  return !value || std::strcmp(value, "0") != 0;
}

// TAMAPOKE_SIM_RIVAL_MOVES=0 recupera el golpe estandar del rival.
static inline bool simRivalMovesEnabled() {
  static const char* const value = std::getenv("TAMAPOKE_SIM_RIVAL_MOVES");
  return !value || std::strcmp(value, "0") != 0;
}

template <typename Level>
static inline void simApplyAutoMoves(Athlete (&team)[3], const Level (&levels)[3]) {
  const BMoveId saved[4] = {};
  for (int i = 0; i < 3; ++i) athleteApplyMoves(team[i], levels[i], saved);
}

template <typename Level>
static inline void simApplyPlayerMoves(Athlete (&team)[3], const Level (&levels)[3]) {
  if (simPlayerMovesEnabled()) simApplyAutoMoves(team, levels);
}
