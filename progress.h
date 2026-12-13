#pragma once
// Progressao das 9 regioes (docs/battle/PROGRESSAO.md): nivel FIXO de cada lider e da liga. Logica pura.
// Cada numero saiu de test/sim_progress.cpp (times comuns, nao os melhores); teste em test/test_progress.cpp.
#include "battle_menu.h"
#include "xp.h"

constexpr uint8_t PROG_FIGHTS = 13;  // 8 ginasios + 4 da elite + campeao
static const uint8_t PROG_LEVEL[MENU_REGIONS][PROG_FIGHTS] = {
  { 8, 10, 14, 18, 21, 23, 26, 29,  30, 31, 31, 32, 32},  // Kanto
  {33, 34, 35, 36, 37, 38, 39, 40,  40, 40, 41, 41, 41},  // Johto
  {41, 42, 42, 43, 43, 43, 44, 45,  46, 46, 46, 47, 47},  // Hoenn
  {47, 48, 48, 48, 49, 51, 52, 52,  53, 53, 54, 54, 54},  // Sinnoh
  {54, 55, 56, 56, 57, 57, 58, 58,  59, 59, 60, 60, 61},  // Unova
  {61, 63, 64, 65, 65, 65, 66, 67,  68, 68, 69, 69, 70},  // Kalos
  {70, 70, 71, 71, 73, 73, 73, 74,  74, 75, 76, 77, 77},  // Alola
  {78, 79, 79, 80, 80, 82, 82, 82,  83, 83, 84, 85, 85},  // Galar
  {85, 86, 86, 86, 87, 87, 88, 89,  90, 91, 92, 93, 95},  // Paldea
};

// nivel do lider (o mais forte do time dele); regiao ou luta fora da faixa: a mais proxima que existe
static inline uint8_t progGymLevel(uint8_t region, uint8_t gym) {
  return PROG_LEVEL[region < MENU_REGIONS ? region : 0][gym < 8 ? gym : 7];
}
static inline uint8_t progCupLevel(uint8_t region, uint8_t member) {
  return PROG_LEVEL[region < MENU_REGIONS ? region : 0][8 + (member < CUP_FIGHTS ? member : CUP_FIGHTS - 1)];
}

// nivel de cada um dos 3: no ginasio os dois primeiros ficam 2 e 1 abaixo do ultimo (o mais forte); na liga, iguais
static inline uint8_t progSlotLevel(uint8_t level, uint8_t slot, bool league) {
  return league || slot >= 2 ? level : menuClampLevel((int)level - (2 - slot));
}

// treino do lider: tambem fixo, 5 em Kanto ate 22 em Paldea (antes ia a 100 e ainda seguia o do time)
static inline uint8_t progGymTrain(uint8_t difficulty) { return (uint8_t)(5 + difficulty / 4); }

static inline Athlete progGymRival(uint8_t region, uint8_t gym, uint8_t slot, int16_t dex, uint8_t difficulty, uint8_t foeLv) {
  Athlete a = menuGymRival(region, gym, slot, dex, difficulty, 0, 0, foeLv);
  a.trAtk = a.trDef = a.trSpe = progGymTrain(difficulty);
  return a;
}

// XP por cabeca de um ginasio ou da liga. `repeat` = insignia (ou titulo) ja ganha: paga como uma luta de rota.
// Time muito acima do lider: -10 % por nivel alem de 5, minimo 10 %, para nao subir refazendo ginasio facil.
static inline uint32_t progGymXp(uint8_t foeLv, uint8_t teamAvg, bool won, bool repeat, uint8_t kind) {
  const uint32_t each = xpShare(xpFightPool(foeLv, won, repeat ? (uint8_t)XPK_ROUTE : kind));
  const int over = (int)teamAvg - foeLv - 5;
  const int pct = over <= 0 ? 100 : over >= 9 ? 10 : 100 - 10 * over;
  return each * (uint32_t)pct / 100;
}
