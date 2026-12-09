// Fase 11-B: simulador de equilibrio da Revanche por passos (docs/planos/2026-12-08-f11-b-revanche-passos.md).
// Nao faz parte da suite padrao: compilar e rodar via `make -C test sim_vs`.
// Mede a taxa de vitoria nos niveis 1..5 para treinador de rota e lider de ginasio usando o motor real.
//
// Uso: sim_vs_seeker [semillas_rota=50] [semillas_ginasio=10]
#include "../vs_seeker.h"
#include "../battle_menu.h"
#include "../gyms.h"
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstdlib>

struct Tm { int16_t d[3]; };
static const Tm EQ[] = {
  {{9, 3, 6}},     {{65, 94, 149}},  {{143, 130, 59}}, {{68, 131, 135}}, {{130, 196, 248}},
  {{445, 448, 373}}, {{3, 143, 26}}, {{6, 12, 15}},    {{94, 208, 68}},  {{149, 87, 135}},
};
static const uint8_t SIM_REGIONS[] = {0, 1, 3};  // Kanto, Johto, Sinnoh
static const uint16_t LEVELS[] = {30, 60};

static Athlete trained(int16_t dex, uint8_t tr) {
  Athlete a = athleteOf(dex);
  a.trAtk = a.trDef = a.trSpe = tr;
  return a;
}

static bool isStrictlyDecreasing(const double rates[VS_MAX_LEVEL]) {
  for (int i = 1; i < VS_MAX_LEVEL; ++i) {
    if (!(rates[i] < rates[i - 1])) return false;
  }
  return true;
}

int main(int argc, char **argv) {
  const int N_ROUTE_SEEDS = argc > 1 ? atoi(argv[1]) : 50;
  const int N_GYM_SEEDS   = argc > 2 ? atoi(argv[2]) : 10;
  const uint8_t PLAYER_TR = 30;
  const uint8_t bonds[3] = {0, 0, 0};

  static BattleState st;
  static BattleLog lg;

  double routeRates[VS_MAX_LEVEL] = {};
  double gymRates[VS_MAX_LEVEL] = {};

  std::printf("=== Treinador de Rota (revanche niveis 1..5, tr_jogador=%u) ===\n", (unsigned)PLAYER_TR);
  std::printf("nivel  delta_lv  genes  delta_tr  lutas   Nv30%%   Nv60%%   geral%%\n");
  for (uint8_t tier = 1; tier <= VS_MAX_LEVEL; ++tier) {
    int winTot = 0, nTot = 0;
    int winLv[2] = {}, nLv[2] = {};
    for (int li = 0; li < 2; ++li) {
      const uint16_t L = LEVELS[li];
      const uint16_t lvs[3] = {L, L, L};
      for (uint8_t region : SIM_REGIONS) {
        for (const Tm &tm : EQ) {
          Athlete a[3];
          for (int i = 0; i < 3; ++i) a[i] = trained(tm.d[i], PLAYER_TR);
          simApplyPlayerMoves(a, lvs);
          const uint8_t foeLv = vsRouteFoeLevel((uint8_t)L, tier);
          const uint8_t foeGenes = vsRouteFoeGenes(tier);
          const uint8_t foeTr = vsRouteFoeTrain(PLAYER_TR, tier);
          const uint8_t diff = idleDifficultyFor(region, 1);
          for (int k = 0; k < N_ROUTE_SEEDS; ++k) {
            const uint32_t seed = 1000u + (uint32_t)k * 7919u + (uint32_t)region * 131u;
            int16_t foes[3] = {};
            idleTrainer(region, seed, foes);
            Athlete rivals[3];
            for (int i = 0; i < 3; ++i) {
              rivals[i] = athleteOf(foes[i]);
              rivals[i].geneAtk = rivals[i].geneDef = rivals[i].geneSpe = foeGenes;
              rivals[i].trAtk = rivals[i].trDef = rivals[i].trSpe = foeTr;
            }
            lg = {};
            battleGymInit(st, a, lvs, bonds, foes, diff, seed + 1u, foeLv, rivals, nullptr, BW_NONE, true,
                          simRivalMovesEnabled());
            battleRun(st, lg);
            const bool won = (st.winner == 0);
            winLv[li] += won;
            ++nLv[li];
            winTot += won;
            ++nTot;
          }
        }
      }
    }
    routeRates[tier - 1] = 100.0 * winTot / nTot;
    std::printf("  R%u      +%2u     %3u     +%2u     %5d  %5.2f%%  %5.2f%%  %6.2f%%\n",
                (unsigned)tier, (unsigned)VS_ROUTE_LV_DELTA[tier - 1], (unsigned)VS_ROUTE_GENES[tier - 1],
                (unsigned)((tier - 1) * 5), nTot,
                100.0 * winLv[0] / nLv[0], 100.0 * winLv[1] / nLv[1], routeRates[tier - 1]);
  }
  const bool routeMono = isStrictlyDecreasing(routeRates);
  std::printf("Queda monotonica (Rota): %s\n\n", routeMono ? "SIM" : "NAO");

  std::printf("=== Lider de Ginasio (revanche niveis 1..5, tr_jogador=%u) ===\n", (unsigned)PLAYER_TR);
  std::printf("nivel  delta_lv  delta_tr  lutas   Nv30%%   Nv60%%   geral%%\n");
  for (uint8_t tier = 1; tier <= VS_MAX_LEVEL; ++tier) {
    int winTot = 0, nTot = 0;
    int winLv[2] = {}, nLv[2] = {};
    for (int li = 0; li < 2; ++li) {
      const uint16_t L = LEVELS[li];
      const uint16_t lvs[3] = {L, L, L};
      for (uint8_t region : SIM_REGIONS) {
        for (uint8_t g = 0; g < GYMS_PER_REGION; ++g) {
          const uint8_t diff = gymDifficulty(region, g);
          for (const Tm &tm : EQ) {
            Athlete a[3];
            for (int i = 0; i < 3; ++i) a[i] = trained(tm.d[i], PLAYER_TR);
            simApplyPlayerMoves(a, lvs);
            const uint8_t avg = menuTeamLevel(lvs, tm.d);
            const uint8_t avgTr = menuTeamTraining(a);
            const uint8_t baseLv = menuGymFoeLevel(avg, g, region);
            const uint8_t foeLv = vsGymFoeLevel(baseLv, tier);
            Athlete rivals[3];
            for (int i = 0; i < 3; ++i) {
              rivals[i] = menuGymRival(region, g, i, GYMS[region][g].leader.team[i], diff, avgTr, avg, foeLv);
              const uint8_t tr = vsGymFoeTrain(rivals[i].trAtk, tier);
              rivals[i].trAtk = rivals[i].trDef = rivals[i].trSpe = tr;
            }
            for (int k = 0; k < N_GYM_SEEDS; ++k) {
              const uint32_t seed = 1000u + (uint32_t)k * 7919u;
              lg = {};
              battleGymInit(st, a, lvs, bonds, GYMS[region][g].leader.team, diff, seed, foeLv, rivals, nullptr,
                            BW_NONE, true, simRivalMovesEnabled());
              battleRun(st, lg);
              const bool won = (st.winner == 0);
              winLv[li] += won;
              ++nLv[li];
              winTot += won;
              ++nTot;
            }
          }
        }
      }
    }
    gymRates[tier - 1] = 100.0 * winTot / nTot;
    std::printf("  R%u      +%2u       +%2u     %5d  %5.2f%%  %5.2f%%  %6.2f%%\n",
                (unsigned)tier, (unsigned)VS_GYM_LV_DELTA[tier - 1], (unsigned)(tier * 4), nTot,
                100.0 * winLv[0] / nLv[0], 100.0 * winLv[1] / nLv[1], gymRates[tier - 1]);
  }
  const bool gymMono = isStrictlyDecreasing(gymRates);
  std::printf("Queda monotonica (Lider): %s\n", gymMono ? "SIM" : "NAO");

  return (routeMono && gymMono) ? 0 : 1;
}
