// Simulacion de equilibrio de los status (docs/battle/FASE6-STATUS.md 6.1): 10 000 luchas por escenario.
// No entra en `make` (es una herramienta): ver test/sim_status.sh.  Salida = tablas para el doc.
#include "../battle_menu.h"
#include "../gyms.h"
#include "../skills.h"
#include "../idle_battle.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <vector>

static uint32_t gx = 20261203;
static uint32_t rnd() { gx ^= gx << 13; gx ^= gx >> 17; gx ^= gx << 5; return gx; }

static Athlete trained(int16_t dex, uint8_t tr) {
  Athlete a = athleteOf(dex);
  a.trAtk = a.trDef = a.trSpe = tr;
  return a;
}

static int g_maxEv = 0, g_t30 = 0, g_fights = 0, g_over = 0;
static double g_turns = 0;
static int fight(const Athlete t[2][3], const uint8_t lv[2][3], uint32_t seed, bool noSupportA = false) {
  static BattleState s;
  static BattleLog log;
  log = {};
  battleInit(s, t, lv, seed);
  if (noSupportA) {  // control honesto: el lado A solo ataca
    for (BattleMon& mon : s.side[0].mon) {
      mon.support = EFF_NONE;
      for (uint8_t& move : mon.moves)
        if (move < BMOVE_COUNT && battleIsSupportId(BMOVES[move].eff)) move = BATTLE_MOVE_STD;
    }
  }
  battleRun(s, log);
  if (log.n > g_maxEv) g_maxEv = log.n;
  g_over += log.overflow;
  g_turns += s.turn;
  if (s.turn >= 30) ++g_t30;
  ++g_fights;
  return s.winner == 0;
}

static std::vector<int16_t> pool(int kind, int id) {  // kind 0: puede aprender el suporte id; 1: la pasiva id; 2: cualquiera
  std::vector<int16_t> v;
  for (int d = 1; d <= 1025; ++d) {
    const bool ok = kind == 2 ? true : kind == 0 ? (skillSupportMask(d, false) >> skillSupportBit(id) & 1)
                                                 : (skillPassiveMask(d, false) >> skillPassiveBit(id) & 1);
    if (ok) v.push_back((int16_t)d);
  }
  return v;
}

static const char* NAME[6] = {"Envenenar", "Queimar", "Paralisar", "Dormir", "Congelar", "Contagio"};

int main() {
  const int N = 10000;
  {
    int w = 0;
    for (int i = 0; i < N; ++i) {
      Athlete t[2][3];
      uint8_t lv[2][3];
      for (int s = 0; s < 2; ++s)
        for (int k = 0; k < 3; ++k) { t[s][k] = trained(1 + rnd() % 1025, 50); lv[s][k] = 50; }
      simApplyPlayerMoves(t[0], lv[0]);
      if (simRivalMovesEnabled()) simApplyAutoMoves(t[1], lv[1]);
      w += fight(t, lv, 1000 + i);
    }
    std::printf("BASE (sin status): A gana %.1f%% de %d\n", 100.0 * w / N, N);
  }
  std::printf("\nEFEITO        especies  A(def)  A(nada)  A(+efeito)  d.def  d.nada\n");
  for (int disc = 0; disc < 2; ++disc) {
    std::printf("-- %s\n", disc ? "con disco (cualquier especie)" : "especie que lo aprende");
    for (int id = 24; id <= 29; ++id) {
      const bool pas = id == 29;
      const std::vector<int16_t> pl = pool(disc ? 2 : pas ? 1 : 0, id);
      int w0 = 0, w1 = 0, wn = 0;
      for (int i = 0; i < N; ++i) {
        Athlete a[3], f[3];
        uint8_t lv[2][3];
        for (int k = 0; k < 3; ++k) { a[k] = trained(pl[rnd() % pl.size()], 50); f[k] = trained(1 + rnd() % 1025, 50); lv[0][k] = lv[1][k] = 50; }
        simApplyPlayerMoves(a, lv[0]);
        if (simRivalMovesEnabled()) simApplyAutoMoves(f, lv[1]);
        const Athlete c[2][3] = {{a[0], a[1], a[2]}, {f[0], f[1], f[2]}};
        Athlete e[3] = {a[0], a[1], a[2]};
        for (Athlete& x : e) (pas ? x.passiveSel : x.supportSel) = skillSelOf(id);
        simApplyPlayerMoves(e, lv[0]);
        const Athlete d[2][3] = {{e[0], e[1], e[2]}, {f[0], f[1], f[2]}};
        w0 += fight(c, lv, 5000 + i);
        wn += fight(c, lv, 5000 + i, true);
        w1 += fight(d, lv, 5000 + i);
      }
      const double p0 = 100.0 * wn / N, p1 = 100.0 * w1 / N, pd = 100.0 * w0 / N;
      const double delta = pas ? p1 - pd : p1 - p0;
      std::printf("%-2d %-10s %5zu   %5.1f%%  %5.1f%%   %6.1f%%   %+5.1f  %+5.1f%s\n", id, NAME[id - 24], pl.size(), pd, p0, p1, p1 - pd,
                  p1 - p0, (delta > 8.0) ? "  <-- DOMINANTE?" : "");
    }
  }
  // gimnasios de Kanto, 10 equipos bien montados: rival normal vs rival con status
  struct T { const char* n; int16_t d[3]; };
  const T eq[] = {{"a", {9, 3, 6}}, {"b", {65, 94, 149}}, {"c", {143, 130, 59}}, {"d", {68, 131, 135}}, {"e", {130, 196, 248}},
                  {"f", {445, 448, 373}}, {"g", {3, 143, 26}}, {"h", {6, 12, 15}}, {"i", {94, 208, 68}}, {"j", {149, 87, 135}}};
  std::printf("\nGINASIOS Kanto (10 equipos x 8 ginasios x 125 semillas = 10000), treino 30, rival sin status / con status:\n");
  int rivalStatusMons = 0, rivalMons = 0;
  for (uint16_t L : {30, 60}) {
    double pct[2] = {};
    for (int rs = 0; rs < 2; ++rs) {
      int win = 0, n = 0;
      for (const T& t : eq)
        for (int g = 0; g < 8; ++g)
          for (int k = 0; k < 125; ++k) {
            Athlete a[3];
            for (int i = 0; i < 3; ++i) a[i] = trained(t.d[i], 30);
            const uint16_t lvs[3] = {L, L, L};
            simApplyPlayerMoves(a, lvs);
            const int16_t dx[3] = {t.d[0], t.d[1], t.d[2]};
            const uint8_t bonds[3] = {0, 0, 0};
            const uint8_t diff = gymDifficulty(0, g), avg = menuTeamLevel(lvs, dx), foeLv = menuGymFoeLevel(avg, g, 0);
            Athlete riv[3];
            for (int i = 0; i < 3; ++i) riv[i] = menuGymRival(0, g, i, GYMS[0][g].leader.team[i], diff, menuTeamTraining(a), avg, foeLv);
            static BattleState s;
            static BattleLog log;
            log = {};
            battleGymInit(s, a, lvs, bonds, GYMS[0][g].leader.team, diff, 1000 + k * 7919, foeLv, riv, nullptr, BW_NONE, rs,
                          simRivalMovesEnabled());
            if (rs && L == 30 && k == 0)
              for (int i = 0; i < 3; ++i) {
                const BattleMon& mon = battleSlot(s, 3 + i);
                bool hasStatus = false;
                for (uint8_t move : mon.moves)
                  hasStatus |= move < BMOVE_COUNT && battleStatusOfEffect(BMOVES[move].eff) != BS_NONE;
                if (!simRivalMovesEnabled()) hasStatus = battleStatusOfEffect(mon.support) != BS_NONE;
                ++rivalMons;
                rivalStatusMons += hasStatus;
              }
            battleRun(s, log);
            if (log.n > g_maxEv) g_maxEv = log.n;
            g_over += log.overflow;
            if (s.turn >= 30) ++g_t30;
            ++g_fights;
            win += s.winner == 0;
            ++n;
          }
      pct[rs] = 100.0 * win / n;
    }
    std::printf("  Nv%-3u  sin status %5.2f%%   con status %5.2f%%  (%+.2f)%s\n", L, pct[0], pct[1], pct[1] - pct[0],
                pct[0] < 39 || pct[0] > 50 || pct[1] < 39 || pct[1] > 50 ? "  <-- fuera de 39-50" : "");
  }
  std::printf("  rivales de los ginasios de Kanto con suporte de status (por equipo x ginasio): %d de %d\n", rivalStatusMons, rivalMons);
  // cuantas especies recibirian status como rival
  int sp = 0, sp2 = 0;
  for (int d = 1; d <= 1025; ++d) {
    sp += battleSupport(d) == EFF_NONE && battleRivalStatusSupport(d) != EFF_NONE;
    sp2 += battleSupport(d) == EFF_NONE;
  }
  std::printf("  especies cuyo suporte por defecto es el del tipo: %d; con golpe de status (cambian de suporte como rival): %d\n", sp2, sp);
  std::printf("\nlog maximo: %d eventos (limite 511); luchas con overflow: %d; llegan al turno 30: %d de %d (%.2f%%); turnos medios %.2f\n", g_maxEv,
              g_over, g_t30, g_fights, 100.0 * g_t30 / g_fights, g_turns / (g_fights ? g_fights : 1));
  return 0;
}
