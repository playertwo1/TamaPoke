// Simulacao da trilha de nos das Rotas (docs/battle/FASE6-MAPA.md, secao 8). Nao e um teste:
// `test/sim_trail.sh`. Motor de verdade (idleFightRun); semente fixa.
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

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
  const int TRILHAS = argc > 1 ? atoi(argv[1]) : 3000;
  if (TRILHAS < 1) return 1;
  const bool carry = argc > 2 && std::strcmp(argv[2], "--carry-between-trails") == 0;
  static BattleState st;
  static BattleLog lg;
  const uint8_t regs[] = {0, 3, 6};
  const uint16_t lvs[] = {25, 40, 60};
  std::printf("== 1/2: lutas ate vencer o lider (a partir do no 1), %d trilhas por cenario ==\n", TRILHAS);
  std::printf("Estado entre trilhas: %s\n", carry ? "acumulado (comparacao historica)" : "reiniciado");
  std::printf("regiao nv   media mediana  p90  max  alcanca_lider_em_12  vit_trein vit_selv vit_lider vit_geral\n");
  for (uint8_t r : regs)
    for (uint16_t lv : lvs) {
      IdlePet p = equipe(lv);
      IdleState s;
      idleDefaults(s);
      std::vector<int> n;
      uint32_t vit[NODE_KINDS] = {}, tot[NODE_KINDS] = {};
      int em12 = 0;
      for (int k = 0; k < TRILHAS; ++k) {
        if (!carry) {
          p = equipe(lv);
          idleDefaults(s);
        } else {
          trailSet(s, r, 0, 0);
          trailItemMark(s, r, false);
        }
        int lutas = 0, ate_lider = 0;
        for (; lutas < 3000; ) {
          // O XP da luta anterior pode ter mudado o nivel do time.
          simApplyPlayerMoves(p.team, p.levels);
          EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
          IdleFight f = idleFightRun(s, p, en, r, 40000u * 86400u + k, rnd(), st, lg, simRivalMovesEnabled());
          ++lutas;
          ++tot[f.node];
          vit[f.node] += f.won;
          if (f.node == NODE_LEADER && !ate_lider) ate_lider = lutas;
          if (f.node == NODE_LEADER && f.won) break;
        }
        n.push_back(lutas);
        em12 += (ate_lider && ate_lider <= 12);
      }
      std::sort(n.begin(), n.end());
      double soma = 0;
      for (int x : n) soma += x;
      uint32_t t = tot[0] + tot[2] + tot[3], v = vit[0] + vit[2] + vit[3];
      std::printf("%4u  %3u  %6.1f %6d %4d %4d  %12.1f%%   %7.1f%% %7.1f%% %8.1f%% %8.1f%%\n", r, lv,
                  soma / n.size(), n[n.size() / 2], n[n.size() * 9 / 10], n.back(),
                  100.0 * em12 / TRILHAS, 100.0 * vit[0] / tot[0], 100.0 * vit[2] / tot[2],
                  100.0 * vit[3] / tot[3], 100.0 * v / t);
    }
  std::printf("\n== 3: uma semana (84 lutas), itens e lideres; time forte (nv 40) e fraco (nv 5), regiao 3 ==\n");
  for (uint16_t lv : {5, 40}) {
    double ovos = 0, itens = 0, lid = 0, pts = 0;
    const int N = 400;
    for (int k = 0; k < N; ++k) {
      IdlePet p = equipe(lv);
      IdleState s;
      idleDefaults(s);
      idleEnable(s, 3, 1);
      s.nextAt = 20000u * 86400u;
      uint32_t pt = 0;
      for (int d = 0; d < 7; ++d) {
        const uint32_t t0 = (20000u + d) * 86400u;
        idleRollDay(s, t0);
        for (int i = 0; i < 12; ++i) {
          simApplyPlayerMoves(p.team, p.levels);
          EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
          IdleFight f = idleFightRun(s, p, en, 3, t0 + i * 7200u + k * 13, 0, st, lg, simRivalMovesEnabled());
          pt += f.points;
        }
        s.foughtToday = 0;
      }
      ovos += p.itemGain[IDLE_ITEM_KINDS - 1];
      for (int q = 0; q < IDLE_ITEM_KINDS; ++q) itens += p.itemGain[q];
      lid += s.repLeaders;
      pts += pt;
    }
    std::printf("nv %2u: lideres/semana %.2f  itens/semana %.2f (ovos raros %.2f)  pontos/semana %.1f\n", lv,
                lid / N, itens / N, ovos / N, pts / N);
  }
  return 0;
}
