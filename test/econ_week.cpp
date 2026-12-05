// Economia de una semana de juego normal (docs/battle/LAZER.md, "Resultado de la economia").
// No es un test: se corre a mano con `make -C test econ` y escribe los puntos de cada dia.
// Usa el motor de verdad (idleFightRun, battleGymInit, battleReward); lo que no es motor son
// supuestos de jugador, puestos arriba como constantes para poder moverlos.
#include "../idle_battle.h"
#include "../battle_gym.h"
#include "../fun.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>

struct Scenario { const char *name; uint8_t region; uint16_t level; };

// Supuestos del jugador (se pueden cambiar):
static int AUTO_FIGHTS_DAY = 12;   // argv[2] lo cambia (0 = ruta automatica apagada)
// (la automatica: una cada 2 h; el maximo del dia es IDLE_MAX_PER_DAY = 12)
static const int ROUTE_NOW_DAY = 3;      // luchas en la hora que paga el jugador con la energia de la tarde
static const int GYM_DAYS = 3;           // dias de la semana en que hace un gimnasio (3 luchas, gana las que gana)
static const int STEPS_PTS_DAY = 5;      // 5000 pasos: STEP_PTS_EVERY, tope STEP_PTS_MAX
static const int QUIZ_HITS = 3;          // aciertos de 5 de un jugador normal

static uint32_t rng = 12345;
static uint32_t rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

int main(int argc, char **argv) {
  const Scenario sc[] = {{"Kanto nv25", 0, 25}, {"Johto nv40", 1, 40}, {"Sinnoh nv60", 3, 60}};
  static BattleState st;
  static BattleLog lg;
  const int sel = argc > 1 ? atoi(argv[1]) : -1;
  if (argc > 2) AUTO_FIGHTS_DAY = atoi(argv[2]);
  for (int k = 0; k < 3; ++k) {
    if (sel >= 0 && sel != k) continue;
    const Scenario &c = sc[k];
    IdlePet p = {};
    p.energy = 100;
    p.team[0] = athleteOf(4); p.team[1] = athleteOf(25); p.team[2] = athleteOf(74);
    if (const char* c = getenv("SIM_COL")) for (int k = 0; k < 3; ++k) p.team[k].col = (uint8_t)atoi(c);  // 9.B: bonus de coleccion (decimas de %)
    p.levels[0] = p.levels[1] = p.levels[2] = c.level;
    p.bonds[0] = p.bonds[1] = p.bonds[2] = 60;
    IdleState s;
    idleDefaults(s);
    idleEnable(s, c.region, 1);
    std::printf("\n== %s (region %u) ==\n", c.name, c.region);
    std::printf("dia  ruta-auto  ruta-ya  gimnasio  pasos  quiz  TOTAL\n");
    int week = 0;
    for (int d = 0; d < 7; ++d) {
      const uint32_t t0 = (20000u + d) * 86400u;
      idleRollDay(s, t0);
      int pa = 0, pr = 0, pg = 0, pq = 0;
      for (int i = 0; i < AUTO_FIGHTS_DAY; ++i) {
        p.energy = 100;  // en la mesa el bicho duerme y recupera: no corta la ruta
        simApplyPlayerMoves(p.team, p.levels);
        IdleFight f = idleFightRun(s, p, c.region, t0 + i * 7200u, true, 0, st, lg, simRivalMovesEnabled());
        pa += f.points;
      }
      for (int i = 0; i < ROUTE_NOW_DAY; ++i) {
        p.energy = 100;
        simApplyPlayerMoves(p.team, p.levels);
        IdleFight f = idleFightRun(s, p, c.region, t0 + 40000u + i * 600u, true, rnd(), st, lg, simRivalMovesEnabled());
        pr += f.points;
      }
      if (d % 2 == 0 && d / 2 < GYM_DAYS) {
        const uint8_t diff = (uint8_t)(c.region * 8 + 4 + d / 2);
        int16_t foes[3] = {1, 4, 7};
        simApplyPlayerMoves(p.team, p.levels);
        for (int f = 0; f < 3; ++f) {
          // Rivales fijos para comparar las semanas con el mismo modelo de ingresos.
          battleGymInit(st, p.team, p.levels, p.bonds, foes, diff, rnd(), 0, nullptr, nullptr, BW_NONE, true,
                        simRivalMovesEnabled());
          battleRun(st, lg);
          if (st.winner != 0) break;
          pg += battleReward(diff, rnd()).points;
        }
      }
      const int ps = STEPS_PTS_DAY;
      pq = 0;  // el quiz cuesta 3 y paga hits*2 (+3 si 5/5): ver abajo, va aparte del ingreso
      const int tot = pa + pr + pg + ps;
      week += tot;
      std::printf("%2d   %6d    %5d   %7d   %4d   %4d  %5d\n", d + 1, pa, pr, pg, ps, pq, tot);
    }
    std::printf("media/dia: %.1f  (semana %d)\n", week / 7.0, week);
  }
  int sum = 0;
  for (int i = 0; i < FUN_COUNT; ++i) sum += FUN_COST[i];
  std::printf("\nLazer: las 8 opciones cuestan %d pts en total; quiz con %d/5 paga %d (cuesta %d)\n",
              sum, QUIZ_HITS, quizPoints(QUIZ_HITS), 3);
  return 0;
}
