// 10.B: equilibrio de las rutas de Kanto (docs/battle/fase10/F10-B-VARIAS-ROTAS.md). No es un test:
// `test/sim_routes.sh [trilhas]`. Motor de verdad; igual a sim_trail (equipo de 3 sin entreno, hasta el lider).
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>

static uint32_t rng = 777;
static uint32_t rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

static IdlePet equipe(uint16_t lv) {
  IdlePet p = {};
  p.energy = 100;
  p.team[0] = athleteOf(4); p.team[1] = athleteOf(25); p.team[2] = athleteOf(74);
  p.levels[0] = p.levels[1] = p.levels[2] = lv;
  p.bonds[0] = p.bonds[1] = p.bonds[2] = 60;
  return p;
}

int main(int argc, char **argv) {
  const int TRILHAS = argc > 1 ? atoi(argv[1]) : 300;
  static BattleState st;
  static BattleLog lg;
  std::printf("ruta nombre           nv  vit_geral  lutas_hasta_lider(media)\n");
  const uint8_t ids[] = {0xFF, 16, 17, 18, 19, 20};
  for (uint8_t id : ids)
    for (uint16_t lv : {25, 40}) {
      uint32_t tot = 0, vit = 0, lutas = 0;
      for (int k = 0; k < TRILHAS; ++k) {
        IdlePet p = equipe(lv);
        IdleState s;
        idleDefaults(s);
        RouteProg rp = {};
        for (int n = 0; n < 3000; ++n) {
          simApplyPlayerMoves(p.team, p.levels);
          EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
          IdleFight f = idleFightRun(s, p, en, 0, 40000u * 86400u + k, rnd(), st, lg, simRivalMovesEnabled(), id, &rp);
          if (!f.fought) break;
          ++tot; vit += f.won; ++lutas;
          if (f.node == NODE_LEADER && f.won) break;
        }
      }
      std::printf("%4u %-14s %3u  %7.1f%%  %8.1f\n", id == 0xFF ? 0 : id, id == 0xFF ? "legada" : routeById(id)->biome == 2 ? "Bosque" : routeById(id)->biome == 1 ? "Praia" : routeById(id)->biome == 4 ? "Montana" : routeById(id)->biome == 3 ? "Vulcan" : "Campo", lv, 100.0 * vit / tot, (double)lutas / TRILHAS);
    }
  return 0;
}
