// Economia de una semana de juego normal (docs/battle/LAZER.md; F10-C, docs/battle/fase10/F10-C-ENERGIA.md).
// No es un test: se corre a mano con `make -C test econ` y escribe los puntos de cada dia.
// Usa el motor de verdad (idleFightRun, energyTick, battleGymInit, battleReward); lo que no es motor son
// supuestos de jugador, puestos arriba como constantes para poder moverlos.
//
// Uso: econ_week [sel=-1] [auto_dia=12] [manual_dia=12]
//   sel: -1 = Kanto + Johto + Sinnoh; 0/1/2 = solo esa region.
//   Sin argumentos extra, usa el ritmo F10-C (reserva compartida 10/20, +2/h, 2 por luta => ate 24 lutas/dia):
//     casual  : econ_week -1 0 3    (3 lutas/dia, mesma base do EQUILIBRIO-9-B)
//     regular : econ_week -1 6 6    (12 lutas/dia, ~12h ligada + manuais)
//     intenso : econ_week -1 12 12  (24 lutas/dia, teto do ritmo D4: 12 auto a cada 2h + 12 manuais)
#include "../idle_battle.h"
#include "../battle_gym.h"
#include "../fun.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>

struct Scenario { const char *name; uint8_t region; uint16_t level; };

// Supuestos del jugador (se pueden cambiar por argv):
static int AUTO_FIGHTS_DAY = 12;   // argv[2] (0..12; 1 a cada 2h ligada, debitando da reserva de Rotas)
static int ROUTE_NOW_DAY = 12;     // argv[3] (lutas manuais na mesma reserva; total <= 24/dia com +2/h)
static const int GYM_DAYS = 3;     // dias de la semana en que hace un gimnasio (3 luchas, gana las que gana)
static const int STEPS_PTS_DAY = 5;// 5000 pasos: STEP_PTS_EVERY, tope STEP_PTS_MAX
static const int QUIZ_HITS = 3;    // aciertos de 5 de un jugador normal

static uint32_t rng = 12345;
static uint32_t rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

int main(int argc, char **argv) {
  const Scenario sc[] = {{"Kanto nv25", 0, 25}, {"Johto nv40", 1, 40}, {"Sinnoh nv60", 3, 60}};
  static BattleState st;
  static BattleLog lg;
  const int sel = argc > 1 ? atoi(argv[1]) : -1;
  if (argc > 2) AUTO_FIGHTS_DAY = atoi(argv[2]);
  if (argc > 3) ROUTE_NOW_DAY = atoi(argv[3]);
  for (int k = 0; k < 3; ++k) {
    if (sel >= 0 && sel != k) continue;
    const Scenario &c = sc[k];
    IdlePet p = {};
    p.eligible = true;
    p.energy = 100;
    p.team[0] = athleteOf(4); p.team[1] = athleteOf(25); p.team[2] = athleteOf(74);
    if (const char* col = getenv("SIM_COL")) for (int i = 0; i < 3; ++i) p.team[i].col = (uint8_t)atoi(col);  // 9.B: bonus de coleccion (decimas de %)
    p.levels[0] = p.levels[1] = p.levels[2] = c.level;
    p.bonds[0] = p.bonds[1] = p.bonds[2] = 60;
    IdleState s;
    idleDefaults(s);
    idleEnable(s, c.region, 1);

    // 10.C: reserva real compartilhada de Rotas (10 iniciais, teto 20, +2/h, custo 2 por luta)
    const uint32_t tStart = 20000u * 86400u;
    EnergyPool en = energyRoutesDefault();
    energyTick(en, tStart);  // ancora em tStart (10/20)

    std::printf("\n== %s (region %u, auto=%d, manual=%d) ==\n", c.name, c.region, AUTO_FIGHTS_DAY, ROUTE_NOW_DAY);
    std::printf("dia  lutas  ruta-auto  ruta-ya  gimnasio  pasos  quiz  TOTAL\n");
    int week = 0;
    int weekFights = 0;
    for (int d = 0; d < 7; ++d) {
      const uint32_t t0 = (20000u + d) * 86400u;
      idleRollDay(s, t0);
      int pa = 0, pr = 0, pg = 0, pq = 0;
      int autoDone = 0, manDone = 0;

      // Avanca hora a hora: recarga +2/h, automatica a cada 2h ligada e sessoes manuais (11h e 23h)
      // disputam a mesma reserva EnergyPool com teto rigido 20.
      for (int h = 0; h < 24; ++h) {
        const uint32_t th = t0 + (uint32_t)h * 3600u;
        energyTick(en, th);
        if ((h % 2 == 0) && autoDone < AUTO_FIGHTS_DAY) {
          simApplyPlayerMoves(p.team, p.levels);
          IdleFight f = idleFightRun(s, p, en, c.region, th, 0, st, lg, simRivalMovesEnabled());
          if (f.fought) {
            ++autoDone;
            pa += f.points;
          }
        }
        if ((h == 11 || h == 23) && manDone < ROUTE_NOW_DAY) {
          const int want = (h == 11) ? (ROUTE_NOW_DAY / 2) : (ROUTE_NOW_DAY - manDone);
          for (int m = 0; m < want && manDone < ROUTE_NOW_DAY; ++m) {
            if (!energyCanSpend(en, ENERGY_ROUTE_FIGHT_COST)) break;
            simApplyPlayerMoves(p.team, p.levels);
            IdleFight f = idleFightRun(s, p, en, c.region, th + (uint32_t)(m + 1) * 60u, rnd(), st, lg, simRivalMovesEnabled());
            if (f.fought) {
              ++manDone;
              pr += f.points;
            }
          }
        }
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
      pq = 0;  // el quiz cuesta 3 pts + 1 energia de Lazer y paga hits*2 (+3 si 5/5): va aparte del ingreso
      const int tot = pa + pr + pg + ps;
      const int dayFights = autoDone + manDone;
      week += tot;
      weekFights += dayFights;
      std::printf("%2d   %4d     %6d    %5d   %7d   %4d   %4d  %5d\n", d + 1, dayFights, pa, pr, pg, ps, pq, tot);
    }
    std::printf("media/dia: %.1f  (semana %d, %.1f lutas/dia, en final %u/%u)\n",
                week / 7.0, week, weekFights / 7.0, (unsigned)en.cur, (unsigned)en.cap);
  }
  int sum = 0;
  for (int i = 0; i < FUN_COUNT; ++i) sum += FUN_COST[i];
  const int lzEn = ENERGY_LAZER_QUIZ_COST + ENERGY_LAZER_COOK_COST + ENERGY_LAZER_DOJO_COST + ENERGY_LAZER_SAFARI_COST;
  std::printf("\nLazer: las 8 opciones cuestan %d pts en total; energia Lazer %u/%u (+%u/h), 4 atividades = %d en (1/2/2/3); quiz con %d/5 paga %d (cuesta %d pts + %u en)\n",
              sum, (unsigned)ENERGY_LAZER_INIT, (unsigned)ENERGY_LAZER_CAP, (unsigned)ENERGY_LAZER_REGEN, lzEn,
              QUIZ_HITS, quizPoints(QUIZ_HITS), (int)FUN_COST[FUN_QUIZ], (unsigned)ENERGY_LAZER_QUIZ_COST);
  return 0;
}
