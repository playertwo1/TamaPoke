// Fase 8.15: equilibrio de la herencia (docs/battle/HERANCA-8-15.md). Mide, en luchas 3v3, el MEJOR caso de lo heredado:
//  A) golpe: el equipo con su conjunto automatico contra el mismo con el mejor golpe heredable puesto en lugar del ataque mas flojo;
//  B) pasiva: cada pasiva que la especie puede usar sin disco (mascara) contra la de la especie.
// No entra en `make` (es una herramienta): ver test/sim_heranca.sh.
#include "../battle_menu.h"
#include "../breed.h"
#include "../skills.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <vector>

static uint32_t gx = 20261205;
static uint32_t rnd() { gx ^= gx << 13; gx ^= gx >> 17; gx ^= gx << 5; return gx; }

static Athlete trained(int16_t dex, uint8_t tr) {
  Athlete a = athleteOf(dex);
  a.trAtk = a.trDef = a.trSpe = tr;
  return a;
}
static int fight(const Athlete t[2][3], const uint8_t lv[2][3], uint32_t seed) {
  static BattleState s;
  static BattleLog log;
  log = {};
  battleInit(s, t, lv, seed);
  battleRun(s, log);
  return s.winner == 0;
}

// valor de un golpe de dano para elegir (como battleAutoMoves, sin recarga)
static int score(int16_t dex, uint8_t m) {
  const BMove& mv = BMOVES[m];
  const uint8_t t1 = battleType1(dex), t2 = battleType2(dex);
  return mv.power * (mv.type == t1 || mv.type == t2 ? 3 : 2) * (mv.acc ? mv.acc : 100);
}
// politica: 0 = cualquiera elegible; 1 = potencia <= 90; 2 = potencia <= 80 y del tipo de la especie o Normal
static bool allowed(int16_t dex, uint8_t m, int pol) {
  // pol 0..2: reglas sueltas (cota); pol 3 = la regla del juego (breedMoveOk)
  if (pol == 3) return breedMoveOk(dex, (uint8_t)(m + 1));
  const bool aprende = breedSpeciesLearns(dex, m) || BMOVES[m].cat == 2 || BMOVES[m].power == 0 || battleIsRechargeMove(m) || battleIsTerrainEffect(BMOVES[m].eff);
  if (aprende) return false;
  if (pol >= 1 && BMOVES[m].power > 90) return false;
  if (pol >= 2 && (BMOVES[m].power > 80 || !(BMOVES[m].type == 0 || BMOVES[m].type == battleType1(dex) || BMOVES[m].type == battleType2(dex)))) return false;
  return true;
}
// al conjunto automatico le pone el mejor golpe heredable en lugar del ataque de dano mas flojo (si lo supera)
static bool withInherited(Athlete& a, uint16_t level, int pol) {
  uint8_t idx[4];
  battleAutoMoves(a.dex, level, a.supportSel, idx);
  int best = -1, bestS = 0;
  for (int m = 0; m < BMOVE_COUNT; ++m)
    if (allowed(a.dex, (uint8_t)m, pol) && score(a.dex, (uint8_t)m) > bestS) { best = m; bestS = score(a.dex, (uint8_t)m); }
  if (best < 0) return false;
  int worst = -1, worstS = 1 << 30;
  for (int k = 0; k < 4; ++k)
    if (idx[k] < BMOVE_COUNT && BMOVES[idx[k]].cat != 2 && BMOVES[idx[k]].power > 0 && score(a.dex, idx[k]) < worstS) { worst = k; worstS = score(a.dex, idx[k]); }
  if (worst < 0 || worstS >= bestS) return false;
  idx[worst] = (uint8_t)best;
  battleEncodeMoves(idx, a.moves);
  return true;
}

int main() {
  const int N = 8000;
  for (uint16_t L : {10, 30, 60}) {
    std::printf("== GOLPE heredado, mejor caso, nivel %u, 3v3 de especies al azar, %d luchas ==\n", (unsigned)L, N);
    for (int pol = 0; pol < 4; ++pol) {
      int w0 = 0, w1 = 0, changed = 0, mons = 0;
      gx = 20261205 + L;
      for (int i = 0; i < N; ++i) {
        Athlete a[3], f[3], e[3];
        uint8_t lv[2][3];
        for (int k = 0; k < 3; ++k) { a[k] = trained(1 + rnd() % 1025, 30); f[k] = trained(1 + rnd() % 1025, 30); lv[0][k] = lv[1][k] = (uint8_t)L; }
        simApplyPlayerMoves(a, lv[0]);
        simApplyAutoMoves(f, lv[1]);
        for (int k = 0; k < 3; ++k) { e[k] = a[k]; ++mons; changed += withInherited(e[k], L, pol); }
        const Athlete c[2][3] = {{a[0], a[1], a[2]}, {f[0], f[1], f[2]}};
        const Athlete d[2][3] = {{e[0], e[1], e[2]}, {f[0], f[1], f[2]}};
        w0 += fight(c, lv, 7000 + i);
        w1 += fight(d, lv, 7000 + i);
      }
      std::printf("  politica %d (%s): base %.1f%%  con golpe %.1f%%  delta %+.1f  (cambia el conjunto en %.0f%% de los bichos)\n", pol,
                  pol == 0 ? "cualquiera de dano" : pol == 1 ? "pot<=90" : pol == 2 ? "pot<=80 y mismo tipo/Normal" : "REGLA DEL JUEGO (breedMoveOk)", 100.0 * w0 / N, 100.0 * w1 / N, 100.0 * (w1 - w0) / N,
                  100.0 * changed / mons);
    }
  }
  std::printf("\n== PASIVA heredada = cualquiera de la mascara de la especie (sin disco) frente a la de la especie, nivel 30 ==\n");
  for (int bit = 0; bit < SKILL_PASSIVE_BITS; ++bit) {
    const uint8_t id = skillPassiveIdOfBit(bit);
    std::vector<int16_t> pl;
    for (int d = 1; d <= 1025; ++d)
      if ((skillPassiveMask(d, false) >> bit & 1) && skillPassiveDefault(d) != id) pl.push_back((int16_t)d);
    if (pl.size() < 5) { std::printf("  pasiva id %d: %zu especies (sin muestra)\n", id, pl.size()); continue; }
    int w0 = 0, w1 = 0;
    gx = 99 + id;
    for (int i = 0; i < N; ++i) {
      Athlete a[3], f[3], e[3];
      uint8_t lv[2][3];
      for (int k = 0; k < 3; ++k) { a[k] = trained(pl[rnd() % pl.size()], 30); f[k] = trained(1 + rnd() % 1025, 30); lv[0][k] = lv[1][k] = 30; }
      simApplyPlayerMoves(a, lv[0]);
      simApplyAutoMoves(f, lv[1]);
      for (int k = 0; k < 3; ++k) { e[k] = a[k]; e[k].passiveSel = skillSelOf(id); }
      const Athlete c[2][3] = {{a[0], a[1], a[2]}, {f[0], f[1], f[2]}};
      const Athlete d[2][3] = {{e[0], e[1], e[2]}, {f[0], f[1], f[2]}};
      w0 += fight(c, lv, 3000 + i);
      w1 += fight(d, lv, 3000 + i);
    }
    std::printf("  pasiva id %2d (%zu especies la tienen en la mascara sin ser la suya): base %.1f%%  con ella %.1f%%  delta %+.1f\n", id, pl.size(), 100.0 * w0 / N,
                100.0 * w1 / N, 100.0 * (w1 - w0) / N);
  }
  return 0;
}
