// Simulacion de elecciones del motor con equipos y golpes al azar. No entra en make.
#include "../battle.h"
#include "battle_moves_en.h"
#include <cstdio>

struct MoveTally { int available, chosen; };

static void countChoices(const BattleState& s, MoveTally (&tally)[BMOVE_COUNT]) {
  // Mismo estado y RNG que al formar la orden del turno en battleStep.
  BattleState next = s;
  ++next.turn;
  for (int slot = 0; slot < 6; ++slot) {
    const BattleMon& m = battleSlot(next, slot);
    if (!m.hp) continue;
    for (uint8_t move : m.moves) ++tally[move].available;
    const BattleAction action = battleChoose(next, slot);
    if (action.move < BMOVE_COUNT) ++tally[action.move].chosen;
  }
}

int main() {
  constexpr int fights = 10000;
  uint32_t rng = 20261203;
  MoveTally tally[BMOVE_COUNT] = {};
  int maxLog = 0, overflow = 0, turnLimit = 0;
  for (int fight = 0; fight < fights; ++fight) {
    Athlete team[2][3];
    uint8_t levels[2][3];
    for (int side = 0; side < 2; ++side) {
      for (int i = 0; i < 3; ++i) {
        team[side][i] = athleteOf(1 + battleRandom(rng) % BATTLE_COUNT);
        levels[side][i] = 50;
      }
    }
    BattleState s;
    BattleLog log = {};
    battleInit(s, team, levels, 1000 + fight, nullptr, battleRandom(rng) % BW_COUNT);
    for (int slot = 0; slot < 6; ++slot) {
      // Muestreo sin repeticion de toda la tabla, independiente del aprendizaje de cada especie.
      BattleMon& m = battleSlot(s, slot);
      for (uint8_t& move : m.moves) {
        uint8_t candidate;
        bool repeated;
        do {
          candidate = battleRandom(rng) % BMOVE_COUNT;
          repeated = false;
          for (uint8_t equipped : m.moves) repeated |= equipped == candidate;
        } while (repeated);
        move = candidate;
      }
    }
    while (s.winner == BATTLE_ONGOING) {
      countChoices(s, tally);
      battleStep(s, log);
    }
    if (log.n > maxLog) maxLog = log.n;
    overflow += log.overflow;
    turnLimit += s.turn == 30;
  }

  int never = 0, unsupported = 0, always = 0;
  std::printf("%-20s %10s %10s %9s\n", "Golpe", "Disponible", "Elegido", "% turnos");
  for (int i = 0; i < BMOVE_COUNT; ++i) {
    const MoveTally& m = tally[i];
    const bool selectable = BMOVES[i].cat != 2 || battleIsSupportId(BMOVES[i].eff);
    unsupported += !selectable;
    never += selectable && m.chosen == 0;
    always += m.available > 0 && m.chosen == m.available;
    std::printf("%-20s %10d %10d %8.2f%% %s\n", BMOVE_NAME_EN[i], m.available, m.chosen,
                m.available ? 100.0 * m.chosen / m.available : 0, selectable ? "" : "(sin efecto implementado)");
  }
  std::printf("\n%d luchas, log maximo %d/%d, desbordes %d, limite de 30 turnos %d.\n",
              fights, maxLog, BATTLE_LOG_MAX, overflow, turnLimit);
  std::printf("Golpes seleccionables nunca elegidos: %d. Golpes siempre elegidos: %d. Golpes de estado sin efecto: %d.\n",
              never, always, unsupported);
  return overflow ? 1 : 0;
}
