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
  CHECK_EQ(xpFightPool(30, true, XPK_ROUTE), 810u);  // 27*30
  CHECK_EQ(xpShare(xpFightPool(30, true, XPK_ROUTE)), 270u);  // 9*n por cabeza
  CHECK(xpFightPool(40, true, XPK_ROUTE) > xpFightPool(30, true, XPK_ROUTE));  // rival mas fuerte, mas XP
  CHECK_EQ(xpFightPool(30, false, XPK_ROUTE), 162u);  // perder: 20 %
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

TEST(xp, cada_nivel_custa_mais_vitorias_que_o_anterior) {
  // docs/battle/PROGRESSAO.md: ~n/3 vitorias de rota por nivel na curva media (rival do mesmo nivel)
  uint32_t antes = 0;
  for (uint32_t lv : {10u, 20u, 30u, 50u, 70u, 90u}) {
    uint32_t xp = xpForLevel(XPC_MEDIUM, lv), n = 0;
    while (xpLevelOf(XPC_MEDIUM, xp) == lv) { xp = xpAdd(XPC_MEDIUM, xp, xpShare(xpFightPool(lv, true, XPK_ROUTE))); ++n; }
    CHECK(n > antes);
    CHECK_RANGE((double)n, lv / 3.0, lv / 3.0 + 2);
    antes = n;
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
  trailSet(s, 0, 0, 2);  // volta 3 de Kanto: 3v3 (as duas primeiras sao 1v1 e 2v2)
  IdlePet p = xpEquipo(20);
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  const IdleFight f = idleFightRun(s, p, en, 0, 40000u * 86400, 0, st, lg);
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
  // 7 dias de rota ligada (12 lutas/dia): do nv 10 a uns 20 (antes passava de 40)
  IdleState s;
  idleDefaults(s);
  const uint32_t base = 40000u * 86400;
  idleEnable(s, 0, base);
  s.nextAt = base;
  IdlePet p = xpEquipo(10);
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  while (s.nextAt <= base + 7 * 86400 - 1) idleAdvance(s, p, en, s.nextAt, nullptr);
  std::printf("  semana de rota: Nv10 -> Nv%u\n", p.levels[0]);
  CHECK(p.levels[0] >= 16 && p.levels[0] <= 24);
}

// ---------------------------------------------------------------- naturaleza real (D6, D9)
#include "../nature.h"
#include "../battle.h"

TEST(nature, hay_25_cinco_neutras_y_las_demas_suben_un_atributo_y_bajan_otro) {
  int neutras = 0;
  for (uint8_t n = 1; n <= NATURE_COUNT; ++n) {
    if (natureNeutral(n)) { ++neutras; for (int s = 0; s < 5; ++s) CHECK_EQ(natureMulPct(n, s), 100); continue; }
    int sube = 0, baja = 0;
    for (int s = 0; s < 5; ++s) { const int m = natureMulPct(n, s); if (m == 110) ++sube; else if (m == 90) ++baja; else CHECK_EQ(m, 100); }
    CHECK_EQ(sube, 1);
    CHECK_EQ(baja, 1);
  }
  CHECK_EQ(neutras, 5);
  CHECK_EQ(natureMulPct(0, 0), 100);  // sin tirar = neutra
}

TEST(nature, adamant_sube_ataque_y_baja_ataque_especial) {
  const uint8_t adamant = 4;  // Hardy=1 ... Adamant = 1 + (0*5 + 3)
  CHECK_EQ(std::string(natureName(adamant)), std::string("Adamant"));
  CHECK_EQ(natureMulPct(adamant, 0), 110);  // Atq
  CHECK_EQ(natureMulPct(adamant, 2), 90);   // AtqEsp
  CHECK_EQ(natureMulPct(adamant, 4), 100);
}

TEST(nature, cambia_los_atributos_de_batalla_un_diez_por_ciento) {
  Athlete a = athleteOf(6);
  a.geneAtk = a.geneDef = a.geneSpe = 100;
  uint16_t neutral[5], adamant[5];
  const uint16_t hpN = battleStatsOf(a, 50, neutral);
  a.nat = 4;
  const uint16_t hpA = battleStatsOf(a, 50, adamant);
  CHECK_EQ(hpN, hpA);  // el HP no lo toca
  CHECK_EQ((int)adamant[0], (int)neutral[0] * 110 / 100);
  CHECK_EQ((int)adamant[2], (int)neutral[2] * 90 / 100);
  CHECK_EQ((int)adamant[1], (int)neutral[1]);
}

TEST(nature, genes_y_entrenamiento_extra_en_cero_dejan_todo_como_antes) {
  Athlete a = athleteOf(25);
  a.geneAtk = 107; a.geneDef = 93; a.geneSpe = 101;
  a.trAtk = 40; a.trDef = 20; a.trSpe = 10;
  uint16_t base[5], con[5];
  const uint16_t hp0 = battleStatsOf(a, 40, base);
  a.geneHp = 93; a.geneSpA = 107; a.geneSpD = 93;  // los mismos que el par de antes
  const uint16_t hp1 = battleStatsOf(a, 40, con);
  CHECK_EQ(hp0, hp1);
  for (int s = 0; s < 5; ++s) CHECK_EQ((int)base[s], (int)con[s]);
  a.geneSpA = 90; a.trSpA = 30; a.trHp = 50;  // ahora distintos: AtqEsp baja por el gen y sube por el entrenamiento; el HP sube
  uint16_t otro[5];
  const uint16_t hp2 = battleStatsOf(a, 40, otro);
  CHECK(hp2 > hp1);
  CHECK((int)otro[1] == (int)base[1]);
}

TEST(nature, la_de_un_save_viejo_sale_de_sus_genes_y_no_cambia) {
  const uint8_t n1 = natRealLegacy(25, 100, 95, 105, 1234);
  CHECK(n1 >= 1 && n1 <= NATURE_COUNT);
  CHECK_EQ(n1, natRealLegacy(25, 100, 95, 105, 1234));
  int distintas = 0;
  for (uint32_t b = 0; b < 200; ++b) if (natRealLegacy(25, 100, 95, 105, b) != n1) ++distintas;
  CHECK(distintas > 100);  // reparte
}

TEST(nature, sobrevive_a_exportar_e_importar_y_una_ficha_vieja_la_recibe) {
  Pet p;
  p.newEgg();
  p.chooseStarter(4);
  p.eggTap(); p.eggTap(); p.eggTap();  // eclosiona: ahi se sortean
  CHECK(p.natReal >= 1 && p.natReal <= NATURE_COUNT);
  CHECK(p.geneHp >= 90 && p.geneHp <= 110 && p.geneSpA >= 90 && p.geneSpA <= 110 && p.geneSpD >= 90 && p.geneSpD <= 110);
  PetRec r;
  p.exportRec(r);
  CHECK_EQ(r.natReal, p.natReal);
  CHECK_EQ(r.geneSpA, p.geneSpA);
  Pet q;
  q.importRec(r);
  CHECK_EQ(q.natReal, p.natReal);
  CHECK_EQ(q.geneHp, p.geneHp);
  PetRec vieja = r;  // una v7: sin naturaleza ni genes extra
  vieja.ver = 7;
  vieja.natReal = vieja.geneHp = vieja.geneSpA = vieja.geneSpD = 0;
  Pet z;
  z.importRec(vieja);
  CHECK(z.natReal >= 1 && z.natReal <= NATURE_COUNT);
  CHECK_EQ(z.geneSpA, (uint8_t)0);  // 0 = el par de antes: los atributos no cambian
}
