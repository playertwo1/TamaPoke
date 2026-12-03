// XP de verdade (docs/battle/XP.md): curvas, nivel, XP por luta y division por 3.
#include "framework.h"
#include "../xp.h"

TEST(xp, curvas_por_rareza_de_la_forma_basica) {
  CHECK_EQ(xpCurveOf(1), XPC_FAST);    // R_COMUN
  CHECK_EQ(xpCurveOf(2), XPC_MEDIUM);  // R_RARO
  CHECK_EQ(xpCurveOf(3), XPC_SLOW);    // R_LEGENDARIO
  CHECK_EQ(xpCurveOf(0), XPC_MEDIUM);  // R_EVO (no deberia llegar) y desconocidas
  CHECK_EQ(xpCurveOf(4), XPC_MEDIUM);
}

TEST(xp, xp_por_nivel_en_las_tres_curvas) {
  CHECK_EQ(xpForLevel(XPC_MEDIUM, 1), 0u);
  CHECK_EQ(xpForLevel(XPC_MEDIUM, 0), 0u);
  CHECK_EQ(xpForLevel(XPC_MEDIUM, 10), 1000u);
  CHECK_EQ(xpForLevel(XPC_MEDIUM, 100), 1000000u);
  CHECK_EQ(xpForLevel(XPC_FAST, 100), 800000u);
  CHECK_EQ(xpForLevel(XPC_SLOW, 100), 1250000u);
  CHECK_EQ(xpForLevel(XPC_MEDIUM, 250), 1000000u);  // techo en 100
  for (uint8_t c = 0; c < XPC_COUNT; ++c)  // estrictamente creciente
    for (uint32_t lv = 2; lv <= XP_LEVEL_MAX; ++lv) CHECK(xpForLevel(c, lv) > xpForLevel(c, lv - 1));
  // rapida < media < lenta en todo nivel >= 2
  for (uint32_t lv = 2; lv <= XP_LEVEL_MAX; ++lv) {
    CHECK(xpForLevel(XPC_FAST, lv) < xpForLevel(XPC_MEDIUM, lv));
    CHECK(xpForLevel(XPC_MEDIUM, lv) < xpForLevel(XPC_SLOW, lv));
  }
}

TEST(xp, nivel_de_un_xp_y_ida_y_vuelta) {
  for (uint8_t c = 0; c < XPC_COUNT; ++c) {
    CHECK_EQ(xpLevelOf(c, 0), 1);
    for (uint32_t lv = 1; lv <= XP_LEVEL_MAX; ++lv) {
      CHECK_EQ(xpLevelOf(c, xpForLevel(c, lv)), lv);  // justo en el umbral ya es ese nivel
      if (lv > 1) CHECK_EQ(xpLevelOf(c, xpForLevel(c, lv) - 1), lv - 1);  // un XP menos, el de antes
    }
    CHECK_EQ(xpLevelOf(c, 0xFFFFFFFFu), XP_LEVEL_MAX);
  }
}

TEST(xp, progreso_hacia_el_siguiente_nivel) {
  uint32_t into = 9, span = 9;
  xpProgress(XPC_MEDIUM, xpForLevel(XPC_MEDIUM, 20), into, span);
  CHECK_EQ(into, 0u);
  CHECK_EQ(span, xpForLevel(XPC_MEDIUM, 21) - xpForLevel(XPC_MEDIUM, 20));
  xpProgress(XPC_MEDIUM, xpForLevel(XPC_MEDIUM, 21) - 1, into, span);
  CHECK_EQ(into + 1, span);  // a un XP de subir
  xpProgress(XPC_SLOW, xpForLevel(XPC_SLOW, 100), into, span);
  CHECK_EQ(into, 0u);
  CHECK_EQ(span, 0u);  // nivel maximo
}

TEST(xp, xp_de_la_lucha_por_el_nivel_del_rival) {
  CHECK_EQ(xpFightPool(30, true, XPK_ROUTE), 4050u);  // 9*900/2
  CHECK_EQ(xpShare(xpFightPool(30, true, XPK_ROUTE)), 1350u);  // 3*n^2/2 por cabeza
  CHECK(xpFightPool(40, true, XPK_ROUTE) > xpFightPool(30, true, XPK_ROUTE));  // rival mas fuerte, mas XP
  CHECK_EQ(xpFightPool(30, false, XPK_ROUTE), 810u);  // perder: 20 %
  for (uint8_t k = XPK_LEADER; k < XPK_COUNT; ++k) {
    CHECK_EQ(xpFightPool(30, true, k), 2 * xpFightPool(30, true, XPK_ROUTE));
    CHECK_EQ(xpFightPool(30, false, k), 2 * xpFightPool(30, false, XPK_ROUTE));
  }
  CHECK_EQ(xpFightPool(250, true, XPK_ROUTE), xpFightPool(100, true, XPK_ROUTE));  // techo del nivel del rival
  CHECK_EQ(xpFightPool(0, true, XPK_ROUTE), 0u);
}

TEST(xp, division_en_tres_sin_inventar_xp) {
  for (uint32_t pool = 0; pool < 5000; ++pool) {
    const uint32_t share = xpShare(pool);
    CHECK(share * 3 <= pool);
    CHECK(pool - share * 3 < 3);  // solo se pierde el resto de la division
  }
}

TEST(xp, conversion_de_los_guardados_de_antes) {
  for (uint8_t c = 0; c < XPC_COUNT; ++c)
    for (uint32_t lv = 1; lv <= XP_LEVEL_MAX; ++lv)
      CHECK_EQ(xpLevelOf(c, xpFromLegacyLevel(c, lv)), lv);  // nadie pierde ni gana nivel al migrar
}

TEST(xp, xp_no_pasa_del_maximo) {
  const uint32_t top = xpForLevel(XPC_MEDIUM, XP_LEVEL_MAX);
  CHECK_EQ(xpAdd(XPC_MEDIUM, top - 5, 100), top);
  CHECK_EQ(xpAdd(XPC_MEDIUM, top, 1), top);
  CHECK_EQ(xpAdd(XPC_MEDIUM, 0xFFFFFFFFu, 5), top);
  CHECK_EQ(xpAdd(XPC_MEDIUM, 100, 50), 150u);
  CHECK_EQ(xpAdd(XPC_MEDIUM, 0, 0xFFFFFFFFu), top);
}

TEST(xp, ritmo_de_nivel_por_dia_cercano_al_de_hoy) {
  // 12 lutas por dia contra rivales del nivel propio: ~6 niveles/dia en la curva media (docs/battle/XP.md seccion 2)
  for (uint32_t lv : {10u, 20u, 30u, 50u, 70u}) {
    uint32_t xp = xpForLevel(XPC_MEDIUM, lv);
    for (int f = 0; f < 12; ++f) xp = xpAdd(XPC_MEDIUM, xp, xpShare(xpFightPool(xpLevelOf(XPC_MEDIUM, xp), true, XPK_ROUTE)));
    const uint32_t ganados = xpLevelOf(XPC_MEDIUM, xp) - lv;
    CHECK(ganados >= 4 && ganados <= 9);
  }
}

// ---------------------------------------------------------------- XP na luta automatica (idle_battle.h)
#include "../idle_battle.h"

static IdlePet xpEquipo(uint16_t lv, bool tercero = true) {
  IdlePet p = {};
  p.eligible = true;
  p.energy = 100;
  const int16_t dex[3] = {9, 3, 6};
  for (int i = 0; i < 3; ++i) {
    if (i == 2 && !tercero) continue;  // vaga vazia
    p.team[i] = athleteOf(dex[i]);
    p.levels[i] = lv;
    p.curve[i] = XPC_MEDIUM;
    p.xp[i] = xpForLevel(XPC_MEDIUM, lv);
  }
  return p;
}

TEST(xp, a_luta_automatica_da_um_terco_a_cada_um_dos_tres) {
  static BattleState st;
  static BattleLog lg;
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, 40000u * 86400);
  IdlePet p = xpEquipo(20);
  const IdleFight f = idleFightRun(s, p, 0, 40000u * 86400, true, 0, st, lg);
  CHECK(f.fought);
  CHECK(f.xp > 0);
  for (int i = 0; i < 3; ++i) {
    CHECK_EQ(p.xpGain[i], f.xp);                      // o mesmo para os 3, quem cai incluido
    CHECK_EQ(p.xp[i], xpForLevel(XPC_MEDIUM, 20) + f.xp);
    CHECK_EQ(p.levels[i], (uint16_t)xpLevelOf(XPC_MEDIUM, p.xp[i]));  // o nivel acompanha o XP
  }
  CHECK_EQ(f.xp, xpShare(xpFightPool(idleFoeLevel(xpEquipo(20), s) , f.won, XPK_ROUTE)) );
}

TEST(xp, vaga_vazia_nao_ganha_e_perder_paga_menos) {
  static BattleState st;
  static BattleLog lg;
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, 40000u * 86400);
  IdlePet p = xpEquipo(20, false);
  IdleFight f = {};
  f.won = true;
  idleGiveXp(p, f, 30, XPK_ROUTE);
  const uint32_t ganhando = f.xp;
  CHECK_EQ(p.xpGain[2], 0u);  // sem Pokemon, sem XP
  CHECK_EQ(p.xp[2], 0u);
  CHECK_EQ(p.xpGain[0], ganhando);
  IdleFight g = {};
  g.won = false;
  IdlePet q = xpEquipo(20);
  idleGiveXp(q, g, 30, XPK_ROUTE);
  CHECK(g.xp > 0 && g.xp < ganhando);
  IdleFight l = {};
  l.won = true;
  IdlePet r = xpEquipo(20);
  idleGiveXp(r, l, 30, XPK_LEADER);
  CHECK_EQ(l.xp, 2 * ganhando);  // o lider paga em dobro
}

TEST(xp, o_nivel_nunca_baixa_mesmo_sem_xp_registrado) {
  IdlePet p = xpEquipo(40);
  p.xp[0] = 0;  // um chamador que so conhece o nivel
  IdleFight f = {};
  f.won = true;
  idleGiveXp(p, f, 10, XPK_ROUTE);
  CHECK(p.levels[0] >= 40);
  CHECK(p.xp[0] >= xpForLevel(XPC_MEDIUM, 40));
}

TEST(xp, no_nivel_maximo_nao_passa_de_100) {
  IdlePet p = xpEquipo(100);
  IdleFight f = {};
  f.won = true;
  for (int k = 0; k < 20; ++k) idleGiveXp(p, f, 100, XPK_LEADER);
  CHECK_EQ(p.levels[0], (uint16_t)100);
  CHECK_EQ(p.xp[0], xpForLevel(XPC_MEDIUM, 100));
}

TEST(xp, uma_semana_de_rota_sobe_o_equipo_a_um_ritmo_razoavel) {
  // 7 dias de rota ligada (12 lutas/dia): do nv 10 a +25..+60 niveis (nada de 0 nem de 100 em dois dias)
  IdleState s;
  idleDefaults(s);
  const uint32_t base = 40000u * 86400;
  idleEnable(s, 0, base);
  s.nextAt = base;
  IdlePet p = xpEquipo(10);
  idleAdvance(s, p, base + 7 * 86400, true, IDLE_CATCHUP_MAX, nullptr);
  CHECK(p.levels[0] >= 30 && p.levels[0] <= 70);
}
