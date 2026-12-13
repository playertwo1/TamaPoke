#pragma once
#include "battle_moveset.h"
#include "gym.h"

static inline uint8_t battleFoeLevel(uint8_t difficulty) {
  const int level = 12 + difficulty;
  return level > 100 ? 100 : level;
}

static inline bool battleHighBond(uint8_t bond) { return bond >= 80; }

struct BattleReward {
  uint8_t points;
  bool rareEgg;
};

static inline BattleReward battleReward(uint8_t difficulty, uint32_t rnd) {
  return {uint8_t(10 + difficulty / 2), rnd % 10 == 0};
}

static inline void battleGymInit(BattleState& state, const Athlete player[3],
                                 const uint16_t playerLevels[3], const uint8_t bonds[3],
                                 const int16_t foes[3], uint8_t difficulty, uint32_t seed,
                                 uint8_t foeLevel = 0,   // 0 = battleFoeLevel(difficulty)
                                 const Athlete* foeTeam = nullptr,    // nullptr = leaderAthlete
                                 const uint16_t* startHp = nullptr,    // HP inicial del jugador (Copa)
                                 uint8_t wx = BW_NONE,                 // clima de la lucha (battle_wx.h)
                                 bool rivalStatus = false,            // los rivales usan suportes de status (FASE6-STATUS.md 4)
                                 bool rivalMoves = false,
                                 int champion = -1,                  // 8.14: campeon (0..8 = region) de la Copa: su as entra en la fase 2 al bajar del 50 %; -1 = ninguno
                                 const uint8_t* foeLevels = nullptr) {  // nivel de cada rival (progress.h); nullptr = foeLevel para los 3
  Athlete team[2][3];
  uint8_t levels[2][3];
  for (int i = 0; i < 3; ++i) {
    team[0][i] = player[i];
    team[1][i] = foeTeam ? foeTeam[i] : leaderAthlete(foes[i], difficulty);
    // Conserva el nivel al pasarlo a un byte; el motor aplica su propio limite.
    levels[0][i] = playerLevels[i] > UINT8_MAX ? UINT8_MAX : playerLevels[i];
    levels[1][i] = foeLevels ? foeLevels[i] : foeLevel ? foeLevel : battleFoeLevel(difficulty);
    // 7.12a: un rival que ya trae sus golpes (rivalApplyPlan, lideres) los conserva; sin ellos, el conjunto automatico
    const Athlete& rival = team[1][i];
    const bool ownMoves = rival.moves[0] || rival.moves[1] || rival.moves[2] || rival.moves[3];
    if (rivalMoves && !ownMoves && team[1][i].dex > 0 && team[1][i].dex <= BATTLE_COUNT) {
      const BMoveId saved[4] = {};
      athleteApplyMoves(team[1][i], battleClamp(levels[1][i], 1, 100), saved);
      // El conjunto automatico puede aprender status por nivel, aunque no use el suporte legado.
      if (!rivalStatus) {
        for (BMoveId& move : team[1][i].moves)
          if (move && battleStatusOfEffect(BMOVES[move - 1].eff) != BS_NONE) move = 0;
      }
    }
  }
  battleInit(state, team, levels, seed, startHp, wx, rivalStatus);
  for (int i = 0; i < 3; ++i) battleSetBoost(state, i, battleHighBond(bonds[i]));
  battlePhaseArm(state, champion);
}
