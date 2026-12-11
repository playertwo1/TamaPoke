// 10.B: equilibrio de las rutas por region (docs/battle/fase10/F10-B-VARIAS-ROTAS.md). No es un test:
// `test/sim_routes.sh [trilhas] [region|-1]`. Motor de verdad; igual a sim_trail (equipo de 3 sin entreno, hasta el lider).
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

static const char *biomeLabel(int8_t b) {
  switch (b) {
    case 0: return "Campo";
    case 1: return "Praia";
    case 2: return "Bosque";
    case 3: return "Vulcan";
    case 4: return "Montana";
    case 5: return "Neve";
    default: return "legada";
  }
}

int main(int argc, char **argv) {
  const int TRILHAS = argc > 1 ? atoi(argv[1]) : 300;
  const int ONLY_REG = argc > 2 ? atoi(argv[2]) : -1;
  const int DP = argc > 3 ? atoi(argv[3]) : DP_DAY;    // 11.C: faixa do dia (0 manha, 1 dia, 2 tarde, 3 noite)
  const int WX = argc > 4 ? atoi(argv[4]) : 0;         // 11.C: 1 = clima regional ligado
  static BattleState st;
  static BattleLog lg;
  std::printf("reg ruta nombre           adj  nv  vit_geral  lutas_hasta_lider(media)\n");
  for (int i = 0; i < ROUTE_CAT_N; ++i) {
    const RouteDef &d = ROUTE_CAT[i];
    if (ONLY_REG >= 0 && d.region != ONLY_REG) continue;
    const uint8_t fightId = routeIsLegacy(d.id) ? 0xFF : d.id;
    for (uint16_t lv : {25, 40}) {
      uint32_t tot = 0, vit = 0, lutas = 0;
      for (int k = 0; k < TRILHAS; ++k) {
        IdlePet p = equipe(lv);
        p.daypart = (uint8_t)DP;
        if (WX) p.wxDay = 20000u + (uint32_t)k;
        IdleState s;
        idleDefaults(s);
        RouteProg rp = {};
        for (int n = 0; n < 3000; ++n) {
          simApplyPlayerMoves(p.team, p.levels);
          EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
          IdleFight f = idleFightRun(s, p, en, d.region, 40000u * 86400u + k, rnd(), st, lg, simRivalMovesEnabled(), fightId, &rp);
          if (!f.fought) break;
          ++tot; vit += f.won; ++lutas;
          if (f.node == NODE_LEADER && f.won) break;
        }
      }
      std::printf("%3u %4u %-14s %4d %3u  %7.1f%%  %8.1f\n", d.region, d.id, biomeLabel(d.biome), d.foeAdj, lv, 100.0 * vit / tot, (double)lutas / TRILHAS);
    }
  }
  return 0;
}
