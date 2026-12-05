// Fase 8.13 (docs/battle/TERRENOS-8-13.md): efecto de los terrenos en las lutas. Herramienta, no entra en `make`.
// Uso: sim_terrain [semillas=20] [nivel=70] [todas=0]
//   todas=1: todas las especies que aprenden un terreno a ese nivel, con el terreno puesto a la fuerza en el 4o hueco (como si el jugador
//   lo hubiera elegido) frente al mismo equipo con el 4o hueco vacio: mide la regla de la IA de verdad, no solo los conjuntos que el juego arma.
// Para cada especie que aprende un terreno por nivel (y lo lleva en su conjunto automatico), arma equipos de 3 de esas especies
// y las hace luchar contra los 72 ginasios (menuGymFoeLevel/menuGymRival de verdad, como sim_region_adj) dos veces con las mismas
// semillas: CON su conjunto automatico (el golpe de terreno incluido) y SIN el golpe de terreno (ese hueco queda vacio).
// Salida: % de victorias de cada una, cuantas luchas usaron un terreno, y que terreno.
// Compilar igual que sim_region_adj.cpp.
#include "../battle_menu.h"
#include "../gyms.h"
#include "../skills.h"
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

static Athlete trained(int16_t dex, uint8_t tr) { Athlete a = athleteOf(dex); a.trAtk = a.trDef = a.trSpe = tr; return a; }
static bool hasTerrain(const Athlete& a) {
  for (int k = 0; k < 4; ++k)
    if (a.moves[k] >= 1 && a.moves[k] <= BMOVE_COUNT && battleIsTerrainEffect(BMOVES[a.moves[k] - 1].eff)) return true;
  return false;
}

int main(int argc, char** argv) {
  const int seeds = argc > 1 ? atoi(argv[1]) : 20;
  const int lv = argc > 2 ? atoi(argv[2]) : 70;
  const bool all = argc > 3 && atoi(argv[3]) != 0;
  std::vector<int16_t> sp;
  for (int dex = 1; dex <= BATTLE_COUNT; ++dex) {
    Athlete a = athleteOf(dex);
    const uint8_t none[4] = {0, 0, 0, 0};
    athleteApplyMoves(a, (uint16_t)lv, none);
    if (all) {
      uint8_t learned[40];
      const int n = battleLearned(dex, lv, learned);
      for (int i = 0; i < n; ++i)
        if (battleIsTerrainEffect(BMOVES[learned[i]].eff)) { sp.push_back(dex); break; }
    } else if (hasTerrain(a)) {
      sp.push_back(dex);
    }
  }
  std::printf("especies con terreno en el conjunto automatico a Nv%d: %d\n", lv, (int)sp.size());
  long winsWith = 0, winsWithout = 0, n = 0, usedFights = 0, logMax = 0;
  long pairs[5][2] = {}, cnt[5] = {};  // por terreno (0 = ninguno) con el mismo duelo: victorias con / sin el golpe
  const int teams = (int)sp.size();
  for (int t = 0; t < teams; ++t) {
    int16_t d[3] = {sp[t], sp[(t + 1) % teams], sp[(t + 2) % teams]};
    for (int region = 0; region < 9; ++region)
      for (int g = 0; g < 8; ++g)
        for (int k = 0; k < seeds; ++k) {
          int res[2] = {}, which = 0;
          for (int mode = 0; mode < 2; ++mode) {
            Athlete a[3];
            for (int i = 0; i < 3; ++i) a[i] = trained(d[i], 30);
            const uint16_t lvs[3] = {(uint16_t)lv, (uint16_t)lv, (uint16_t)lv};
            simApplyPlayerMoves(a, lvs);
            if (all && mode == 0)  // a la fuerza: el terreno que aprendio al nivel mas alto, en el 4o hueco (si no lo lleva ya)
              for (int i = 0; i < 3; ++i) {
                uint8_t learned[40];
                const int n = battleLearned(d[i], lv, learned);
                for (int j = n - 1; j >= 0; --j)
                  if (battleIsTerrainEffect(BMOVES[learned[j]].eff)) {
                    bool has = false;
                    for (int m = 0; m < 4; ++m) has |= a[i].moves[m] == learned[j] + 1;
                    if (!has) a[i].moves[3] = learned[j] + 1;
                    break;
                  }
              }
            if (all && mode == 1)  // sin terreno: el mismo 4o hueco vacio (los mismos tres ataques; el cuarto original puede ser de recarga)
              for (int i = 0; i < 3; ++i) a[i].moves[3] = 0;
            if (mode == 1 && !all)  // sin el golpe de terreno: ese hueco vacio
              for (int i = 0; i < 3; ++i)
                for (int m = 0; m < 4; ++m)
                  if (a[i].moves[m] >= 1 && a[i].moves[m] <= BMOVE_COUNT && battleIsTerrainEffect(BMOVES[a[i].moves[m] - 1].eff)) a[i].moves[m] = 0;
            const int16_t dx[3] = {d[0], d[1], d[2]};
            const uint8_t bonds[3] = {0, 0, 0};
            const uint8_t diff = gymDifficulty(region, g), avg = menuTeamLevel(lvs, dx), foeLv = menuGymFoeLevel(avg, g, region);
            Athlete riv[3];
            for (int i = 0; i < 3; ++i) riv[i] = menuGymRival(region, g, i, GYMS[region][g].leader.team[i], diff, menuTeamTraining(a), avg, foeLv);
            static BattleState s;
            static BattleLog log;
            log = {};
            battleGymInit(s, a, lvs, bonds, GYMS[region][g].leader.team, diff, 1000 + k * 7919, foeLv, riv, nullptr, BW_NONE, true, true);
            battleRun(s, log);
            res[mode] = s.winner == 0;
            if (log.n > logMax) logMax = log.n;
            if (mode == 0)
              for (uint16_t i = 0; i < log.n; ++i)
                if (log.ev[i].type == BE_TERRAIN && !which) which = log.ev[i].value;  // el primero que se abrio
          }
          winsWith += res[0];
          winsWithout += res[1];
          ++n;
          usedFights += which != 0;
          pairs[which][0] += res[0];
          pairs[which][1] += res[1];
          ++cnt[which];
        }
  }
  std::printf("lutas por modo: %ld\n", n);
  std::printf("CON terreno: %.2f %% de victorias; SIN el golpe de terreno: %.2f %% (diferencia %+.2f puntos); en %.1f %% de las lutas se abrio un terreno; log max %ld/%d\n",
              100.0 * winsWith / n, 100.0 * winsWithout / n, 100.0 * (winsWith - winsWithout) / n, 100.0 * usedFights / n, logMax, BATTLE_LOG_MAX);
  static const char* const NAME[5] = {"ninguno", "electrico", "relvado", "nevoa", "psiquico"};
  for (int t = 0; t < 5; ++t)
    if (cnt[t]) std::printf("  primer terreno %-9s: %6ld lutas, con %.1f %% / sin %.1f %% (%+.1f)\n", NAME[t], cnt[t], 100.0 * pairs[t][0] / cnt[t],
                            100.0 * pairs[t][1] / cnt[t], 100.0 * (pairs[t][0] - pairs[t][1]) / cnt[t]);
  return 0;
}
