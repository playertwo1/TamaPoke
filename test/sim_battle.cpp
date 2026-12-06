// Simulacion de equilibrio de la Fase 6 (docs/battle/FASE6-EFEITOS.md, C7): 10 000 luchas por escenario.
// No entra en `make` (es una herramienta): ver test/sim_battle.sh.  Salida = tablas para el doc.
#include "../battle_menu.h"
#include "../gyms.h"
#include "../skills.h"
#include "../idle_battle.h"
#include <cstdio>
#include <vector>

static uint32_t gx = 20261202;
static uint32_t rnd() { gx ^= gx << 13; gx ^= gx >> 17; gx ^= gx << 5; return gx; }

static Athlete trained(int16_t dex, uint8_t tr) {
  Athlete a = athleteOf(dex);
  a.trAtk = a.trDef = a.trSpe = tr;
  return a;
}

static int g_maxEv = 0, g_t30 = 0, g_fights = 0;
static int fight(const Athlete t[2][3], const uint8_t lv[2][3], uint32_t seed, uint8_t wx = BW_NONE, bool noSupportA = false) {
  static BattleState s;
  static BattleLog log;
  log = {};
  battleInit(s, t, lv, seed, nullptr, wx);
  if (noSupportA)  // control honesto: el lado A solo ataca (el suporte por defecto tambien cuesta acciones)
    for (int k = 0; k < 3; ++k) s.side[0].mon[k].support = EFF_NONE;
  battleRun(s, log);
  if (log.n > g_maxEv) g_maxEv = log.n;
  if (s.turn >= 30) ++g_t30;
  ++g_fights;
  return s.winner == 0;
}

static std::vector<int16_t> pool(int kind, int id) {  // kind 0: puede aprender el suporte id; 1: la pasiva id
  std::vector<int16_t> v;
  for (int d = 1; d <= 1025; ++d) {
    const bool ok = kind == 0 ? (skillSupportMask(d, false) >> skillSupportBit(id) & 1)
                              : (skillPassiveMask(d, false) >> skillPassiveBit(id) & 1);
    if (ok) v.push_back((int16_t)d);
  }
  return v;
}

static const char* NAME[24] = {"Reforco", "Treinar", "Cura", "Orvalho", "Isca", "Barreira", "Vento", "Sala inv.", "Susto",
  "Intimidar", "Resistente", "Embalo", "Proteger", "Chuva", "Sol", "Neve", "Afiar", "Recuperar", "Provocar", "Encanto",
  "Invocador", "Forca", "Regenerar", "Coraza"};

int main() {
  const int N = 10000;
  // 1. linea de base: equipos al azar, todo por defecto
  {
    int w = 0;
    for (int i = 0; i < N; ++i) {
      Athlete t[2][3];
      uint8_t lv[2][3];
      for (int s = 0; s < 2; ++s)
        for (int k = 0; k < 3; ++k) { t[s][k] = trained(1 + rnd() % 1025, 50); lv[s][k] = 50; }
      w += fight(t, lv, 1000 + i);
    }
    std::printf("BASE (sin clima, sin efectos nuevos): A gana %.1f%% de %d\n", 100.0 * w / N, N);
  }
  // 2. cada efecto nuevo: A con la especie que lo aprende, con y sin el efecto, contra 3 al azar
  std::printf("\nEFECTO            especies  A(def)  A(nada)  A(+efecto)  d.def  d.nada");
  double worst = -100;
  for (int id = 0; id <= 23; ++id) {  // 0..11: los de antes, de referencia (el delta de un efecto nuevo se mide contra ellos)
    if (id == 9) continue;
    const bool pas = id >= 20 || id == 10 || id == 11;
    const std::vector<int16_t> pl = pool(pas ? 1 : 0, id);
    int w0 = 0, w1 = 0, wn = 0;
    for (int i = 0; i < N; ++i) {
      Athlete a[3], f[3];
      uint8_t lv[2][3];
      for (int k = 0; k < 3; ++k) { a[k] = trained(pl[rnd() % pl.size()], 50); f[k] = trained(1 + rnd() % 1025, 50); lv[0][k] = lv[1][k] = 50; }
      const Athlete c[2][3] = {{a[0], a[1], a[2]}, {f[0], f[1], f[2]}};
      Athlete e[3] = {a[0], a[1], a[2]};
      for (Athlete& x : e) (pas ? x.passiveSel : x.supportSel) = skillSelOf(id);
      const Athlete d[2][3] = {{e[0], e[1], e[2]}, {f[0], f[1], f[2]}};
      w0 += fight(c, lv, 5000 + i);
      wn += fight(c, lv, 5000 + i, BW_NONE, true);
      w1 += fight(d, lv, 5000 + i);
    }
    const double p0 = 100.0 * wn / N, p1 = 100.0 * w1 / N, pd = 100.0 * w0 / N;
    if (id >= 12 && (pas ? p1 - pd : p1 - p0) > worst) worst = pas ? p1 - pd : p1 - p0;
    std::printf("%-2d %-12s %5zu   %5.1f%%  %5.1f%%   %6.1f%%   %+5.1f  %+5.1f%s\n", id, NAME[id], pl.size(), pd, p0, p1, p1 - pd, p1 - p0,
                ((pas ? p1 - pd : p1 - p0) > 8.0) ? "  <-- DOMINANTE?" : "");
  }
  std::printf("maior delta dos 12 novos (suportes: vs solo ataca; pasivas: vs la de por defecto): %+.1f\n", worst);
  // 3. clima: equipos del tipo favorecido contra neutros
  std::printf("\nCLIMA   tipo A      sin clima  con clima  delta\n");
  struct W { uint8_t wx; uint8_t type; const char* n; };
  const W ws[] = {{BW_RAIN, TY_WATER, "Chuva  Agua"}, {BW_RAIN, TY_FIRE, "Chuva  Fuego"}, {BW_SUN, TY_FIRE, "Sol    Fuego"},
                  {BW_SUN, TY_WATER, "Sol    Agua"}, {BW_SNOW, TY_ICE, "Neve   Hielo"}, {BW_STORM, TY_ELECTRIC, "Tempe. Electr"}};
  for (const W& w : ws) {
    std::vector<int16_t> pl;
    for (int d = 1; d <= 1025; ++d) if (battleType1(d) == w.type) pl.push_back((int16_t)d);
    int w0 = 0, w1 = 0;
    for (int i = 0; i < N; ++i) {
      Athlete t[2][3];
      uint8_t lv[2][3];
      for (int k = 0; k < 3; ++k) { t[0][k] = trained(pl[rnd() % pl.size()], 50); t[1][k] = trained(1 + rnd() % 1025, 50); lv[0][k] = lv[1][k] = 50; }
      w0 += fight(t, lv, 9000 + i);
      w1 += fight(t, lv, 9000 + i, w.wx);
    }
    std::printf("%-15s %6.1f%%    %6.1f%%   %+5.1f%s\n", w.n, 100.0 * w0 / N, 100.0 * w1 / N, 100.0 * (w1 - w0) / N,
                100.0 * w1 / N > 70.0 && (w.wx == BW_RAIN ? w.type == TY_WATER : true) ? "  <-- > 70%" : "");
  }
  // 4. gimnasios de Kanto, equipo bien montado (10 equipos), sin clima y con cada clima
  struct T { const char* n; int16_t d[3]; };
  const T eq[] = {{"a", {9, 3, 6}}, {"b", {65, 94, 149}}, {"c", {143, 130, 59}}, {"d", {68, 131, 135}}, {"e", {130, 196, 248}},
                  {"f", {445, 448, 373}}, {"g", {3, 143, 26}}, {"h", {6, 12, 15}}, {"i", {94, 208, 68}}, {"j", {149, 87, 135}}};
  std::printf("\nGINASIOS Kanto (10 equipos x 8 ginasios x 125 semillas = 10000), Nv30 / Nv60, treino 30:\n");
  for (uint8_t wx = BW_NONE; wx < BW_COUNT; ++wx) {
    for (uint16_t L : {30, 60}) {
      int win = 0, n = 0;
      for (const T& t : eq)
        for (int g = 0; g < 8; ++g)
          for (int k = 0; k < 125; ++k) {
            Athlete a[3];
            for (int i = 0; i < 3; ++i) a[i] = trained(t.d[i], 30);
            const uint16_t lvs[3] = {L, L, L};
            const int16_t dx[3] = {t.d[0], t.d[1], t.d[2]};
            const uint8_t bonds[3] = {0, 0, 0};
            const uint8_t diff = gymDifficulty(0, g), avg = menuTeamLevel(lvs, dx), foeLv = menuGymFoeLevel(avg, g, 0);
            Athlete riv[3];
            for (int i = 0; i < 3; ++i) riv[i] = menuGymRival(0, g, i, GYMS[0][g].leader.team[i], diff, menuTeamTraining(a), avg, foeLv);
            static BattleState s;
            static BattleLog log;
            log = {};
            battleGymInit(s, a, lvs, bonds, GYMS[0][g].leader.team, diff, 1000 + k * 7919, foeLv, riv, nullptr, wx);
            battleRun(s, log);
            if (log.n > g_maxEv) g_maxEv = log.n;
            if (s.turn >= 30) ++g_t30;
            ++g_fights;
            win += s.winner == 0;
            ++n;
          }
      const double p = 100.0 * win / n;
      std::printf("  clima %d  Nv%-3u  vitoria %5.1f%%%s\n", wx, L, p, p < 30 || p > 60 ? "  <-- fuera de 30-60" : "");
    }
  }
  // 5. economia (M5): victorias de la ruta automatica por clima; los puntos por victoria no dependen del clima
  std::printf("%sRUTA (idleFightRun, 10 equipos, Nv30, 10000 luchas por clima y region):%s", "\n", "\n");
  for (uint8_t region : {0, 3, 6}) {
    for (uint8_t wx = BW_NONE; wx < BW_COUNT; ++wx) {
      int win = 0, n = 0;
      for (int k = 0; k < 10000; ++k) {
        const T& t = eq[k % 10];
        IdlePet p = {};
        p.eligible = true;
        p.energy = 100;
        for (int i = 0; i < 3; ++i) { p.team[i] = trained(t.d[i], 30); p.levels[i] = 30; }
        p.wxFixed = wx;
        IdleState st;
        idleDefaults(st);
        idleEnable(st, region, 20000u * 86400u);
        static BattleState bs;
        static BattleLog bl;
        EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
        const IdleFight f = idleFightRun(st, p, en, region, 20000u * 86400u + 7200u * (uint32_t)(k / 10), 0, bs, bl);
        win += f.won;
        ++n;
      }
      std::printf("  r%u clima %u  victoria %5.1f%%%s", region, wx, 100.0 * win / n, "\n");
    }
  }
  std::printf("\nlog maximo: %d eventos (limite 511); lutas que chegam ao turno 30: %d de %d (%.2f%%)\n", g_maxEv, g_t30,
              g_fights, 100.0 * g_t30 / g_fights);
  return 0;
}
