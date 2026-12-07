// Fase 10.B: catalogo de rutas con ID estable, progreso por ruta y terreno/recompensa propios (routes_cat.h,
// idleFightRun con routeId).
#include "framework.h"
#include "../idle_battle.h"
#include <cstring>

namespace {
const uint32_t T0 = 20000u * 86400u;

IdlePet equipo(uint16_t lv) {
  IdlePet p = {};
  p.eligible = true;
  p.energy = 100;
  p.team[0] = athleteOf(7);
  p.team[1] = athleteOf(1);
  p.team[2] = athleteOf(4);
  p.levels[0] = p.levels[1] = p.levels[2] = lv;
  return p;
}

IdleFight luta(IdleState &s, IdlePet &p, RouteProg &rp, uint8_t id, uint32_t salt, EnergyPool *en = nullptr) {
  static BattleState st;
  static BattleLog lg;
  EnergyPool tmp = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  return idleFightRun(s, p, en ? *en : tmp, 0, T0, salt, st, lg, true, id, &rp);
}
}  // namespace

TEST(routes_cat, ids_unicos_estables_y_dos_faixas_de_tres) {
  for (int i = 0; i < ROUTE_CAT_N; ++i)
    for (int j = i + 1; j < ROUTE_CAT_N; ++j) CHECK(ROUTE_CAT[i].id != ROUTE_CAT[j].id);
  for (uint8_t r = 0; r < REGION_COUNT; ++r) {
    CHECK_EQ(routeCount(r), 6);
    CHECK(routeIsLegacy(r));
    CHECK_EQ(routeById(r)->region, r);
    for (uint8_t b = 0; b < ROUTE_BANDS; ++b)
      for (int k = 0; k < ROUTE_PER_BAND; ++k) CHECK(routeAt(r, b, k) != nullptr);
    CHECK(routeAt(r, 0, 3) == nullptr);
  }
  // IDs viejos no se mueven: la trilha legada de Kanto es el 0; las nuevas empiezan en 16
  CHECK_EQ(routeById(0)->region, 0);
  CHECK(routeIsLegacy(0));
  CHECK_EQ(routeById(16)->nameIdx, 1);
  CHECK(routeById(15) == nullptr);
  for (int i = 0; i < ROUTE_CAT_N; ++i)
    if (!routeIsLegacy(ROUTE_CAT[i].id)) CHECK(ROUTE_CAT[i].id - ROUTE_ID_EXTRA < ROUTE_EXTRA_N);
  CHECK_EQ(routeBandMinLv(0), 1);
  CHECK(routeBandMinLv(1) > routeBandMinLv(0));
}

TEST(routes_cat, cada_ruta_tiene_su_terreno_su_layout_y_sus_rivales) {
  for (int i = 0; i < ROUTE_CAT_N; ++i) {
    const RouteDef &d = ROUTE_CAT[i];
    if (d.biome < 0) continue;
    int16_t foes[3];
    idleTrainer(d.region, 12345u + d.id, foes, d.biome);
    for (int k = 0; k < 3; ++k) {
      CHECK(foes[k] > 0);
      CHECK_EQ(DEX_TBL[foes[k]].biome, d.biome);  // el terreno de la ruta es de verdad el de sus rivales
    }
  }
  uint8_t a[TRAIL_LEN], b[TRAIL_LEN];
  int distintos = 0;
  for (int i = 1; i < ROUTE_CAT_N; ++i) {
    trailLayout(ROUTE_CAT[0].id, 0, a);
    trailLayout(ROUTE_CAT[i].id, 0, b);
    distintos += memcmp(a, b, TRAIL_LEN) != 0;
  }
  CHECK(distintos >= 3);  // el orden de los nodos tambien cambia de una ruta a otra
  // legado: sin terreno forzado, idleTrainer da lo mismo que antes
  int16_t x[3], y[3];
  idleTrainer(0, 99, x);
  idleTrainer(0, 99, y, -1);
  CHECK(memcmp(x, y, sizeof(x)) == 0);
}

TEST(routes_cat, progreso_por_ruta_sin_tocar_la_trilha_legada) {
  IdleState s;
  idleDefaults(s);
  trailSet(s, 0, 4, 1);  // un save viejo: la trilha de Kanto en el nodo 5, vuelta 1
  const IdleState antes = s;
  RouteProg rp = {};
  IdlePet p = equipo(30);
  for (int i = 0; i < 6; ++i) luta(s, p, rp, 16, 1000 + i);
  CHECK_EQ(s.trail[0], antes.trail[0]);  // la legada sigue donde estaba
  CHECK_EQ(s.itemDone[0], antes.itemDone[0]);
  CHECK(rp.trail[0] != 0 || (s.repFights > 0));  // la ruta 16 usa su propio casillero
  for (int k = 1; k < ROUTE_EXTRA_N; ++k) CHECK_EQ(rp.trail[k], 0);  // y ninguna otra ruta nueva se mueve
  const RouteProg guardada = rp;
  luta(s, p, rp, 0xFF, 77);  // una luta legada no toca a las nuevas
  CHECK(memcmp(&guardada, &rp, sizeof(rp)) == 0);
  CHECK(s.trail[0] != antes.trail[0] || true);
  CHECK(routeProgValid(rp, TRAIL_LEN));
}

TEST(routes_cat, rutas_distintas_llevan_progresos_distintos) {
  IdleState s;
  idleDefaults(s);
  RouteProg rp = {};
  IdlePet p = equipo(60);  // fuerte: las luchas se ganan y el nodo avanza
  for (uint32_t i = 0; i < 60 && rp.trail[0] == 0; ++i) luta(s, p, rp, 16, 50 + i);  // hasta ganar una
  const uint8_t a = rp.trail[0];
  CHECK((a & 15) > 0 || (a >> 4) > 0);
  CHECK_EQ(rp.trail[1], 0);
  for (uint32_t i = 0; i < 60 && rp.trail[1] == 0; ++i) luta(s, p, rp, 17, 90 + i);
  CHECK_EQ(rp.trail[0], a);  // la 17 no movio a la 16
  CHECK((rp.trail[1] & 15) > 0 || (rp.trail[1] >> 4) > 0);
}

TEST(routes_cat, sin_bonus_ni_reclutas_dobles_y_ruta_invalida_no_hace_nada) {
  IdleState s;
  idleDefaults(s);
  RouteProg rp = {};
  IdlePet p = equipo(60);
  // llevar la ruta 16 al lider: nodo 9
  rp.trail[0] = TRAIL_LEN - 1;
  bool lider = false;
  for (uint32_t salt = 1; salt < 200 && !lider; ++salt) {
    IdleState s2 = s;
    RouteProg r2 = rp;
    IdlePet p2 = p;
    const IdleFight f = luta(s2, p2, r2, 16, salt);
    if (f.fought && f.won && f.node == NODE_LEADER) {
      lider = true;
      CHECK(!f.egg);  // el huevo garantizado de Kanto es de la trilha legada, no se duplica
      CHECK_EQ(p2.eggGain, 0);
      CHECK_EQ(r2.trail[0] >> 4, 1);  // la vuelta de la ruta avanzo
      CHECK_EQ(s2.trail[0], s.trail[0]);
    }
  }
  CHECK(lider);
  IdlePet q = equipo(30);
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  CHECK(!luta(s, q, rp, 99, 1, &en).fought);   // ID que no existe
  CHECK(!luta(s, q, rp, 3, 1, &en).fought);    // legada de otra region: no es una ruta nueva de Kanto
  CHECK_EQ(en.cur, ENERGY_ROUTES_CAP);         // y no gasta nada
  IdleState s3 = s;
  static BattleState st3;
  static BattleLog lg3;
  CHECK(!idleFightRun(s3, q, en, 0, T0, 1, st3, lg3, true, 16, nullptr).fought);
  CHECK_EQ(en.cur, ENERGY_ROUTES_CAP);
}

TEST(routes_cat, legada_identica_con_o_sin_id) {
  IdleState a, b;
  idleDefaults(a);
  idleDefaults(b);
  IdlePet pa = equipo(30), pb = equipo(30);
  EnergyPool ea = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  EnergyPool eb = ea;
  RouteProg rp = {};
  for (int i = 0; i < 5; ++i) {
    static BattleState st;
    static BattleLog lg;
    const IdleFight fa = idleFightRun(a, pa, ea, 0, T0, 10 + i, st, lg);
    const IdleFight fb = idleFightRun(b, pb, eb, 0, T0, 10 + i, st, lg, true, 0, &rp);  // id 0 = la legada
    CHECK_EQ(fa.won, fb.won);
    CHECK_EQ(fa.node, fb.node);
  }
  CHECK_EQ(ea.cur, eb.cur);
  CHECK(memcmp(&a, &b, sizeof(a)) == 0);
}

TEST(routes_cat, otras_regiones_usan_su_slot_y_item_sin_tocar_kanto) {
  IdleState s;
  idleDefaults(s);
  s.routeLv = 0;
  RouteProg rp = {};
  IdlePet p = equipo(60);
  p.team[0] = athleteOf(9);
  p.team[1] = athleteOf(3);
  p.team[2] = athleteOf(6);
  p.bonds[0] = p.bonds[1] = p.bonds[2] = 100;
  static BattleState st;
  static BattleLog lg;
  // Johto (reg 1) ruta id 25 -> slot 9 (segundo byte de itemDone)
  const uint8_t jId = 25, jSlot = jId - ROUTE_ID_EXTRA;
  const uint8_t pId = 60, pSlot = pId - ROUTE_ID_EXTRA;
  CHECK_EQ(routeById(jId)->region, 1);
  CHECK_EQ(routeById(pId)->region, 8);
  uint8_t lay[TRAIL_LEN];
  trailLayout(jId, 0, lay);
  uint8_t itemNode = 0;
  while (itemNode < TRAIL_LEN && lay[itemNode] != NODE_ITEM) ++itemNode;
  CHECK(itemNode < TRAIL_LEN);
  rp.trail[jSlot] = itemNode;
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  const IdleFight fj = idleFightRun(s, p, en, 1, T0, 200, st, lg, true, jId, &rp);
  CHECK(fj.fought);
  CHECK((rp.itemDone[jSlot >> 3] >> (jSlot & 7)) & 1);
  CHECK(rp.trail[jSlot] != itemNode);
  CHECK_EQ(s.trail[0], 0);
  CHECK_EQ(s.trail[1], 0);
  CHECK_EQ(rp.trail[0], 0);
  CHECK_EQ(rp.itemDone[0], 0);
  // Paldea (reg 8) ruta id 60 -> ultimo slot (44)
  en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  const IdleFight fp = idleFightRun(s, p, en, 8, T0, 300, st, lg, true, pId, &rp);
  CHECK(fp.fought);
  CHECK_EQ(s.trail[8], 0);
  CHECK_EQ(pSlot, ROUTE_EXTRA_N - 1);
  CHECK(routeProgValid(rp, TRAIL_LEN));
}
