#include "framework.h"
#include "../battle_gym.h"
#include "../gyms.h"
#include <cstdio>

TEST(battle_gym, nivel_del_rival) {
  CHECK_EQ(battleFoeLevel(0), 12);
  CHECK_EQ(battleFoeLevel(12), 24);
  CHECK_EQ(battleFoeLevel(88), 100);
  CHECK_EQ(battleFoeLevel(255), 100);
}

TEST(battle_gym, vinculo_alto) {
  CHECK_EQ(battleHighBond(79), false);
  CHECK_EQ(battleHighBond(80), true);
}

TEST(battle_gym, premio_por_dificultad) {
  CHECK_EQ(battleReward(0, 0).points, 10);
  CHECK_EQ(battleReward(13, 20).points, 16);
  CHECK_EQ(battleReward(255, 19).points, 137);
  for (uint32_t rnd = 20; rnd <= 30; ++rnd)
    CHECK_EQ(battleReward(13, rnd).rareEgg, rnd == 20 || rnd == 30);
}

TEST(battle_gym, equipos_niveles_y_vinculos) {
  const Athlete player[] = {athleteOf(1), athleteOf(7), athleteOf(25)};
  const int16_t foes[] = {74, 185, 95};
  const uint16_t levels[] = {0, 18, 256};
  const uint8_t bonds[] = {79, 80, 0};
  Athlete expected[2][3] = {{player[0], player[1], player[2]}, {}};
  const uint8_t expectedLevels[2][3] = {{1, 18, 100}, {24, 24, 24}};
  for (int i = 0; i < 3; ++i) expected[1][i] = leaderAthlete(foes[i], 12);
  BattleState actual, reference;
  battleGymInit(actual, player, levels, bonds, foes, 12, 42);
  battleInit(reference, expected, expectedLevels, 42);
  for (int slot = 0; slot < 6; ++slot) {
    const BattleMon& a = battleSlot(actual, slot);
    const BattleMon& b = battleSlot(reference, slot);
    CHECK_EQ(a.dex, b.dex);
    CHECK_EQ(a.lv, b.lv);
    CHECK_EQ(a.hp, b.hp);
    for (int j = 0; j < 5; ++j) CHECK_EQ(a.st[j], b.st[j]);
    CHECK_EQ(a.supportPct, slot == 1 ? 110 : 100);
  }
}

TEST(battle_gym, qa_brock) {
  const Athlete player[] = {athleteOf(5), athleteOf(8), athleteOf(2)};
  const uint16_t levels[] = {18, 18, 18};
  const uint8_t bonds[] = {79, 80, 50};
  BattleState state;
  BattleLog log = {};
  battleGymInit(state, player, levels, bonds, GYMS[0][0].leader.team, gymDifficulty(0, 0), 42);
  const unsigned winner = battleRun(state, log);
  std::printf("QA Brock: Nv.18 vs Nv.%u, ganador=%s, turnos=%u, HP %u/%u/%u vs %u/%u/%u\n",
              state.side[1].mon[0].lv, winner == 0 ? "jugador" : "Brock", state.turn,
              battleSlot(state, 0).hp, battleSlot(state, 1).hp, battleSlot(state, 2).hp,
              battleSlot(state, 3).hp, battleSlot(state, 4).hp, battleSlot(state, 5).hp);
  CHECK_EQ(winner, 0u);
  CHECK_RANGE(state.turn, 1, 30);
}

TEST(battle_gym, golpes_automaticos_del_rival_respetan_nivel_y_status) {
  const Athlete player[] = {athleteOf(1), athleteOf(7), athleteOf(25)};
  const Athlete rivals[] = {athleteOf(6), athleteOf(12), athleteOf(25)};
  const int16_t foes[] = {6, 12, 25};
  const uint16_t levels[] = {30, 30, 30};
  const uint8_t bonds[3] = {};
  BattleState legacy, withStatus, withoutStatus;
  battleGymInit(legacy, player, levels, bonds, foes, 0, 42, 60, rivals, nullptr, BW_NONE, true);
  battleGymInit(withStatus, player, levels, bonds, foes, 0, 42, 60, rivals, nullptr, BW_NONE, true, true);
  battleGymInit(withoutStatus, player, levels, bonds, foes, 0, 42, 60, rivals, nullptr, BW_NONE, false, true);

  BMoveId low[4];
  battleAutoMoves(6, battleFoeLevel(0), 0, low);
  CHECK(low[0] != battleSlot(withStatus, 3).moves[0]);
  int statusMoves = 0;
  for (int i = 0; i < 3; ++i) {
    BMoveId expected[4];
    battleAutoMoves(foes[i], 60, 0, expected);
    for (int k = 0; k < 4; ++k) {
      const BMoveId move = expected[k];
      const bool status = move < BMOVE_COUNT && battleStatusOfEffect(BMOVES[move].eff) != BS_NONE;
      statusMoves += status;
      CHECK_EQ(battleSlot(legacy, i + 3).moves[k], BATTLE_MOVE_STD);
      CHECK_EQ(battleSlot(withStatus, i + 3).moves[k], move);
      CHECK_EQ(battleSlot(withoutStatus, i + 3).moves[k], status ? BMoveId(BATTLE_MOVE_STD) : move);
      CHECK_EQ(battleSlot(withStatus, i).moves[k], BATTLE_MOVE_STD);
    }
  }
  CHECK(statusMoves > 0);
}
