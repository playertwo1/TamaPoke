// Golden de la Fase 6 paso 2 (docs/battle/FASE6-STATUS.md, C1/C3): imprime, para 3000 luchas por battleInit
// sin elecciones ni status, el ganador, el numero de eventos y un hash del log. Compilado contra el HEAD de
// antes y contra el motor nuevo, las dos salidas tienen que ser identicas (`cmp`). No entra en `make`.
#include "../battle.h"
#include <cstdio>

static uint32_t gx = 20261203;
static uint32_t rnd() { gx ^= gx << 13; gx ^= gx >> 17; gx ^= gx << 5; return gx; }

int main() {
  static BattleState s;
  static BattleLog log;
  for (int i = 0; i < 3000; ++i) {
    Athlete t[2][3];
    uint8_t lv[2][3];
    for (int side = 0; side < 2; ++side)
      for (int k = 0; k < 3; ++k) {
        t[side][k] = athleteOf(1 + rnd() % 1025);
        t[side][k].trAtk = t[side][k].trDef = t[side][k].trSpe = rnd() % 60;
        lv[side][k] = 20 + rnd() % 60;
      }
    log = {};
    battleInit(s, t, lv, 1000 + i, nullptr, (uint8_t)(i % 5));
    battleRun(s, log);
    uint32_t h = 2166136261u;
    for (int e = 0; e < log.n; ++e)
      for (uint8_t b : {log.ev[e].turn, log.ev[e].actor, log.ev[e].type, log.ev[e].value}) h = (h ^ b) * 16777619u;
    std::printf("%d %u %u %08x\n", i, (unsigned)s.winner, (unsigned)log.n, h);
  }
  // segundo bloque: elecciones viejas (sel 1..20: apoyos 0..9, 12..19 y pasivas 9..11, 20..23 del paso 1)
  for (int i = 0; i < 2000; ++i) {
    Athlete t[2][3];
    uint8_t lv[2][3];
    for (int side = 0; side < 2; ++side)
      for (int k = 0; k < 3; ++k) {
        t[side][k] = athleteOf(1 + rnd() % 1025);
        lv[side][k] = 20 + rnd() % 60;
        t[side][k].supportSel = rnd() % 21;
        t[side][k].passiveSel = rnd() % 21;
      }
    log = {};
    battleInit(s, t, lv, 50000 + i, nullptr, (uint8_t)(i % 5));
    battleRun(s, log);
    uint32_t h = 2166136261u;
    for (int e = 0; e < log.n; ++e)
      for (uint8_t b : {log.ev[e].turn, log.ev[e].actor, log.ev[e].type, log.ev[e].value}) h = (h ^ b) * 16777619u;
    std::printf("s%d %u %u %08x\n", i, (unsigned)s.winner, (unsigned)log.n, h);
  }
  return 0;
}
