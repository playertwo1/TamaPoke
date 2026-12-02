#pragma once
// Menu novo (docs/battle/MENU.md): nivel de los rivales de gimnasio y de la Copa, nivel medio del
// equipo y premio de la Copa. Logica pura: sin Pet, Arduino ni pantalla (test/test_menu.cpp).
#include "battle_gym.h"
#include "cup.h"  // premio de la Copa (tambien lo usa pet.cpp, sin traer el motor)

constexpr uint8_t MENU_GYM_BONUS_FIRST = 3;   // gimnasio 1: media del equipo + 3 ... gimnasio 8: + 10 (Q-D11)
constexpr uint8_t MENU_CUP_BONUS_FIRST = 12;  // Copa: media + 12 (primero) ... + 15 (campeon)
constexpr uint8_t CUP_FIGHTS = 5;             // alto mando (4) + campeon

// Nivel medio, redondeado, de los puestos con dex >= 1; 1 si no hay nadie; 1..100.
static inline uint8_t menuTeamLevel(const uint16_t levels[3], const int16_t dex[3]) {
  uint32_t sum = 0, n = 0;
  for (int i = 0; i < 3; ++i)
    if (dex[i] >= 1) {
      sum += levels[i];
      ++n;
    }
  if (!n) return 1;
  const uint32_t avg = (sum + n / 2) / n;
  return avg < 1 ? 1 : avg > 100 ? 100 : (uint8_t)avg;
}

static inline uint8_t menuClampLevel(int level) {
  return level < 1 ? 1 : level > 100 ? 100 : (uint8_t)level;
}

// Rival de gimnasio (gym 0..7): media + 3 + gym, nunca por debajo del nivel de siempre.
static inline uint8_t menuGymFoeLevel(uint8_t teamAvg, uint8_t gym, uint8_t difficulty) {
  const int byTeam = (int)teamAvg + MENU_GYM_BONUS_FIRST + (gym > 7 ? 7 : gym);
  const int floor = battleFoeLevel(difficulty);
  return menuClampLevel(byTeam > floor ? byTeam : floor);
}

// Rival de la Copa (member 0..4): media + 12, 13, 14, 14, 15; nunca por debajo del nivel de siempre.
static inline uint8_t menuCupFoeLevel(uint8_t teamAvg, uint8_t member, uint8_t difficulty) {
  const int m = member >= CUP_FIGHTS ? CUP_FIGHTS - 1 : member;
  const int byTeam = (int)teamAvg + MENU_CUP_BONUS_FIRST + (3 * m + 2) / 4;
  const int floor = battleFoeLevel(difficulty);
  return menuClampLevel(byTeam > floor ? byTeam : floor);
}
