// Tests de battle_wx.h y de los 12 efectos nuevos (docs/battle/FASE6-EFEITOS.md, C2..C5): clima real -> clima de
// lucha, dano por clima, efectos 12..23 en el motor, eventos nuevos y clima de la ruta automatica.
#include "framework.h"
#include "../idle_battle.h"
#include "../skills.h"
#include <cstring>

static WxSnap snap(uint8_t kind, int rise = 390, int set = 1170, uint32_t stamp = 0) {
  WxSnap w;
  w.valid = true;
  w.kind = kind;
  w.sunriseMin = (int16_t)rise;
  w.sunsetMin = (int16_t)set;
  w.stamp = stamp;
  return w;
}

// ---------- 2.1 tabla del tiempo ----------

TEST(wx, tabla_tiempo_real_a_clima_de_lucha) {
  const int dia = 12 * 60, noche = 2 * 60, alba = 6 * 60 + 30;
  CHECK_EQ(battleWxOf(snap(WX_RAIN), dia), (uint8_t)BW_RAIN);
  CHECK_EQ(battleWxOf(snap(WX_RAIN), noche), (uint8_t)BW_RAIN);
  CHECK_EQ(battleWxOf(snap(WX_SNOW), noche), (uint8_t)BW_SNOW);
  CHECK_EQ(battleWxOf(snap(WX_STORM), dia), (uint8_t)BW_STORM);
  CHECK_EQ(battleWxOf(snap(WX_CLEAR), dia), (uint8_t)BW_SUN);
  CHECK_EQ(battleWxOf(snap(WX_CLEAR), noche), (uint8_t)BW_NONE);
  CHECK_EQ(battleWxOf(snap(WX_CLEAR), alba), (uint8_t)BW_NONE);          // amanecer: neutro
  CHECK_EQ(battleWxOf(snap(WX_CLEAR), 19 * 60 + 10), (uint8_t)BW_NONE);  // atardecer: neutro
  CHECK_EQ(battleWxOf(snap(WX_CLOUDY), dia), (uint8_t)BW_NONE);
  CHECK_EQ(battleWxOf(snap(WX_FOG), dia), (uint8_t)BW_NONE);
  WxSnap sin;  // sin datos
  CHECK_EQ(battleWxOf(sin, dia), (uint8_t)BW_NONE);
  WxSnap sinSol = snap(WX_CLEAR, -1, -1);  // sin sol: 6:30 a 19:30
  CHECK_EQ(battleWxOf(sinSol, dia), (uint8_t)BW_SUN);
  CHECK_EQ(battleWxOf(sinSol, 23 * 60), (uint8_t)BW_NONE);
}

TEST(wx, ultimo_conocido_vale_24h) {
  const uint32_t T = 20000u * 86400u + 12 * 3600u;  // mediodia
  CHECK_EQ(battleWxAt(snap(WX_RAIN, 390, 1170, T), T + 3600), (uint8_t)BW_RAIN);
  CHECK_EQ(battleWxAt(snap(WX_RAIN, 390, 1170, T), T + 86400), (uint8_t)BW_RAIN);       // justo 24 h: vale
  CHECK_EQ(battleWxAt(snap(WX_RAIN, 390, 1170, T), T + 86400 + 1), (uint8_t)BW_NONE);   // mas viejo: sin clima
  CHECK_EQ(battleWxAt(snap(WX_RAIN, 390, 1170, T), T - 3600), (uint8_t)BW_RAIN);        // reloj atras: vale
  CHECK_EQ(battleWxAt(snap(WX_RAIN, 390, 1170, 0), T + 30 * 86400), (uint8_t)BW_RAIN);  // en vivo (stamp 0): sin limite
  CHECK_EQ(battleWxAt(snap(WX_CLEAR, 390, 1170, T), T), (uint8_t)BW_SUN);               // dia/noche por la hora de la lucha
  CHECK_EQ(battleWxAt(snap(WX_CLEAR, 390, 1170, T), T + 14 * 3600), (uint8_t)BW_NONE);  // 2:00 del dia siguiente
}

TEST(wx, pack_unpack_ida_y_vuelta) {
  const WxSnap a = snap(WX_STORM, 387, 1173, 1234567890u);
  const WxSnap b = wxUnpack(wxPack(a));
  CHECK(b.valid);
  CHECK_EQ(b.kind, a.kind);
  CHECK_EQ(b.sunriseMin, (int16_t)385);   // cuantizado a 5 min (hacia abajo)
  CHECK_EQ(b.sunsetMin, (int16_t)1170);
  CHECK_EQ(b.stamp, a.stamp);
  const WxSnap c = wxUnpack(wxPack(snap(WX_CLEAR, -1, -1, 77)));
  CHECK(c.valid);
  CHECK_EQ(c.sunriseMin, (int16_t)-1);
  CHECK_EQ(c.sunsetMin, (int16_t)-1);
  CHECK(!wxUnpack(0).valid);              // sin la clave: desconocido
  WxSnap inv;
  CHECK_EQ(wxPack(inv), (uint64_t)0);
  CHECK(!wxUnpack(0xFFFFFFFF00000000ull).valid);  // stamp suelto sin tiempo valido
  for (uint8_t k = WX_CLEAR; k <= WX_STORM; ++k) CHECK_EQ(wxUnpack(wxPack(snap(k))).kind, k);
}

// ---------- 2.2 dano ----------

TEST(wx, factor_de_dano_por_clima) {
  struct C { uint8_t wx, type; int num, den; };
  const C casos[] = {
    {BW_RAIN, TY_WATER, 3, 2}, {BW_RAIN, TY_FIRE, 1, 2}, {BW_RAIN, TY_GRASS, 1, 1},
    {BW_SUN, TY_FIRE, 3, 2}, {BW_SUN, TY_WATER, 1, 2}, {BW_SUN, TY_ICE, 1, 1},
    {BW_SNOW, TY_ICE, 3, 2}, {BW_SNOW, TY_FIRE, 1, 1}, {BW_SNOW, TY_WATER, 1, 1},
    {BW_STORM, TY_ELECTRIC, 3, 2}, {BW_STORM, TY_WATER, 1, 1}, {BW_STORM, TY_FIRE, 1, 1},
    {BW_NONE, TY_WATER, 1, 1},
  };
  for (const C& c : casos) {
    int n, d;
    battleWxMul(c.wx, c.type, n, d);
    CHECK_EQ(n, c.num);
    CHECK_EQ(d, c.den);
  }
}

static BattleState duelo(int a = 7, int b = 4, uint8_t wx = BW_NONE, uint32_t seed = 42) {
  Athlete team[2][3] = {{athleteOf(a)}, {athleteOf(b)}};
  uint8_t lv[2][3] = {{50}, {50}};
  BattleState s;
  battleInit(s, team, lv, seed, nullptr, wx);
  s.side[0].mon[0].support = s.side[1].mon[0].support = EFF_NONE;
  return s;
}

TEST(wx, el_clima_cambia_el_dano_real) {
  // Squirtle (agua) pega a Charmander (fuego): con lluvia mas que sin clima; con sol menos
  int dmg[3];
  const uint8_t wxs[3] = {BW_NONE, BW_RAIN, BW_SUN};
  for (int i = 0; i < 3; ++i) {
    BattleState s = duelo(7, 4, wxs[i]);
    int n, d;
    battleFx(s, battleSlot(s, 0), battleSlot(s, 3), n, d);
    dmg[i] = battleDamage(battleSlot(s, 0), battleSlot(s, 3), false, 100, n, d);
  }
  CHECK(dmg[1] > dmg[0]);
  CHECK(dmg[2] < dmg[0]);
}

TEST(wx, sin_clima_ni_pasivas_nuevas_el_factor_es_uno) {
  BattleState s = duelo();
  int n, d;
  battleFx(s, battleSlot(s, 0), battleSlot(s, 3), n, d);
  CHECK_EQ(n, 1);
  CHECK_EQ(d, 1);
}

TEST(wx, mismo_clima_misma_semilla_mismo_log) {
  for (uint8_t wx = BW_NONE; wx < BW_COUNT; ++wx) {
    BattleState a = duelo(7, 4, wx, 9), b = duelo(7, 4, wx, 9);
    BattleLog la = {}, lb = {};
    battleRun(a, la);
    battleRun(b, lb);
    CHECK_EQ(la.n, lb.n);
    CHECK(!memcmp(la.ev, lb.ev, la.n * sizeof(BattleEvent)));
  }
}

TEST(wx, el_clima_del_mundo_abre_el_log) {
  BattleState s = duelo(7, 4, BW_RAIN);
  BattleLog log = {};
  battleRun(s, log);
  CHECK_EQ(log.ev[0].type, (uint8_t)BE_START);
  CHECK_EQ(log.ev[1].type, (uint8_t)BE_WEATHER);
  CHECK_EQ(log.ev[1].actor, (uint8_t)0xFF);
  CHECK_EQ(log.ev[1].value, (uint8_t)BW_RAIN);
  BattleState n = duelo();
  BattleLog ln = {};
  battleRun(n, ln);
  for (int i = 0; i < ln.n; ++i) CHECK(ln.ev[i].type != BE_WEATHER);
}

// ---------- 2.3 clima dentro de la lucha ----------

TEST(wx, golpe_de_clima_dura_BATTLE_WX_TURNS_y_vuelve_al_del_mundo) {
  BattleState s = duelo(7, 4, BW_SNOW);
  BattleMon& m = battleSlot(s, 0);
  m.support = EFF_RAIN;
  BattleLog log = {};
  battleSupportAction(s, log, {0, 0, EFF_RAIN, 0, 0, 0});
  CHECK_EQ(s.wx, (uint8_t)BW_RAIN);
  CHECK_EQ(s.wxT, (uint8_t)BATTLE_WX_TURNS);
  CHECK_EQ(s.wxBase, (uint8_t)BW_SNOW);
  CHECK_EQ(log.ev[0].type, (uint8_t)BE_SUPPORT);
  CHECK_EQ(log.ev[0].value, (uint8_t)EFF_RAIN);
  CHECK_EQ(log.ev[1].type, (uint8_t)BE_WEATHER);
  CHECK_EQ(log.ev[1].value, (uint8_t)BW_RAIN);
  m.support = EFF_NONE;
  m.hp = m.maxHp = 60000;  // que la lucha dure
  battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 60000;
  s.turn = 1;
  for (int i = 0; i < BATTLE_WX_TURNS - 1; ++i) battleStep(s, log);
  CHECK_EQ(s.wx, (uint8_t)BW_RAIN);                // quedaba 1 turno
  battleStep(s, log);
  CHECK_EQ(s.wx, (uint8_t)BW_SNOW);                // paso el ultimo: vuelve al del mundo
}

TEST(wx, el_temporal_acaba_con_BE_TIMER_END_del_efecto) {
  BattleState s = duelo(7, 4, BW_NONE);
  BattleLog log = {};
  s.wx = BW_SUN;
  s.wxT = 1;
  s.wxSrc = EFF_SUN;
  s.side[0].mon[0].hp = s.side[0].mon[0].maxHp = 60000;  // que nadie caiga
  s.side[1].mon[0].hp = s.side[1].mon[0].maxHp = 60000;
  battleStep(s, log);
  CHECK_EQ(s.wx, (uint8_t)BW_NONE);
  bool visto = false;
  for (int i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_TIMER_END && log.ev[i].value == EFF_SUN) visto = true;
  CHECK(visto);
}

TEST(wx, mismo_clima_activo_no_se_renueva_y_vuelve_a_ataque) {
  BattleState s = duelo(7, 4, BW_NONE);
  s.wx = BW_RAIN;
  s.wxT = 2;
  BattleLog log = {};
  battleSupportAction(s, log, {0, 0, EFF_RAIN, 0, 0, 0});
  CHECK_EQ(s.wxT, (uint8_t)2);                 // no pasa a 5
  CHECK(log.ev[0].type != BE_SUPPORT);         // es un ataque, no un suporte
}

TEST(wx, invocador_igual_al_del_mundo_dura_la_lucha_y_distinto_BATTLE_WX_TURNS) {
  Athlete kyogre = athleteOf(382);  // Drizzle en la tabla
  kyogre.passiveSel = skillSelOf(EFF_WEATHER_ABILITY);
  const Athlete team[2][3] = {{kyogre}, {athleteOf(4)}};
  const uint8_t lv[2][3] = {{50}, {50}};
  BattleState a, b;
  battleInit(a, team, lv, 5, nullptr, BW_RAIN);
  CHECK_EQ(a.wx, (uint8_t)BW_RAIN);
  CHECK_EQ(a.wxT, (uint8_t)0);   // igual al del mundo: toda la lucha
  battleInit(b, team, lv, 5, nullptr, BW_SUN);
  CHECK_EQ(b.wx, (uint8_t)BW_RAIN);
  CHECK_EQ(b.wxBase, (uint8_t)BW_SUN);
  CHECK_EQ(b.wxT, (uint8_t)BATTLE_WX_TURNS);
  BattleLog log = {};
  battleStep(b, log);
  bool by = false;
  for (int i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_WEATHER && (log.ev[i].actor & 15) == 0 && log.ev[i].value == BW_RAIN) by = true;
  CHECK(by);
  CHECK_EQ(battleWxAbilityOf(382), (uint8_t)BW_RAIN);
  CHECK_EQ(battleWxAbilityOf(383), (uint8_t)BW_SUN);   // Groudon: Drought
  CHECK_EQ(battleWxAbilityOf(459), (uint8_t)BW_SNOW);  // Snover: Snow Warning
  CHECK_EQ(battleWxAbilityOf(25), (uint8_t)0);
}

// ---------- los 12 efectos ----------

TEST(effects, proteger_bloquea_el_ataque_sin_gastar_rng) {
  BattleState s = duelo();
  s.side[1].mon[0].protectT = 1;
  const uint16_t hp = s.side[1].mon[0].hp;
  const uint32_t rng = s.rng;
  BattleLog log = {};
  battleAttack(s, log, 0);
  CHECK_EQ(s.side[1].mon[0].hp, hp);
  CHECK_EQ(s.rng, rng);
  CHECK_EQ(log.ev[0].type, (uint8_t)BE_BLOCK);
  CHECK_EQ(log.ev[0].value, (uint8_t)EFF_PROTECT);
  CHECK_EQ(log.ev[0].actor, (uint8_t)(0 | (3 << 4)));
}

TEST(effects, proteger_tiene_prioridad_4_recarga_larga_y_dura_el_turno) {
  BattleState s = duelo();
  BattleMon& m = battleSlot(s, 0);
  m.support = EFF_PROTECT;
  m.hp = 1;  // cualquier golpe lo derribaria
  BattleAction a = battleChoose(s, 0);
  CHECK_EQ(a.effect, EFF_PROTECT);
  CHECK_EQ(a.priority, 4);
  BattleLog log = {};
  battleSupportAction(s, log, a);
  CHECK_EQ((int)m.protectT, 1);
  CHECK_EQ((int)m.cooldown, (int)BATTLE_PROTECT_COOLDOWN);
  battleStep(s, log);
  CHECK_EQ((int)m.protectT, 0);
}

TEST(effects, afiar_sube_el_ataque_que_usa_hasta_el_tope) {
  BattleState s = duelo();
  BattleMon& m = battleSlot(s, 0);
  m.support = EFF_SHARPEN;
  const int stat = m.st[0] >= m.st[2] ? 0 : 2;
  BattleLog log = {};
  battleSupportAction(s, log, {0, 0, EFF_SHARPEN, 0, 0, 0});
  CHECK_EQ((int)m.stage[stat], 1);
  CHECK_EQ(log.ev[1].type, (uint8_t)BE_STAGE);
  battleSupportAction(s, log, {0, 0, EFF_SHARPEN, 0, 0, 0});
  CHECK_EQ((int)m.stage[stat], 2);
  const int n = log.n;
  battleSupportAction(s, log, {0, 0, EFF_SHARPEN, 0, 0, 0});  // al tope: vuelve a ataque
  CHECK_EQ((int)m.stage[stat], 2);
  CHECK(log.n == n || log.ev[n].type != BE_SUPPORT);
}

TEST(effects, recuperar_cura_la_mitad) {
  BattleState s = duelo();
  BattleMon& m = battleSlot(s, 0);
  m.maxHp = 100;
  m.hp = 10;
  BattleLog log = {};
  battleSupportAction(s, log, {0, 0, EFF_RECOVER, 0, 0, 0});
  CHECK_EQ((int)m.hp, 60);
  battleSetBoost(s, 0, true);
  m.hp = 10;
  battleSupportAction(s, log, {0, 0, EFF_RECOVER, 0, 0, 0});
  CHECK_EQ((int)m.hp, 65);  // vinculo alto: 55%
}

TEST(effects, provocar_bloquea_el_suporte_enemigo_3_turnos) {
  BattleState s = duelo();
  s.side[1].mon[0].support = EFF_HEAL_PULSE;
  BattleLog log = {};
  battleSupportAction(s, log, {0, 3, EFF_TAUNT, 0, 0, 0});
  BattleMon& t = battleSlot(s, 3);
  CHECK_EQ((int)t.tauntT, 4);  // 3 turnos completos tras el de uso
  const uint16_t hp = t.hp;
  t.hp = 1;  // querria curarse...
  BattleAction a = battleChoose(s, 3);
  CHECK_EQ(a.effect, (int)EFF_NONE);  // ...pero ataca
  t.hp = hp;
  s.side[0].mon[0].hp = s.side[0].mon[0].maxHp = 60000;
  t.hp = t.maxHp = 60000;
  battleStep(s, log);
  CHECK_EQ((int)t.tauntT, 3);
  s.side[0].mon[0].hp = s.side[0].mon[0].maxHp = 60000;
  t.hp = t.maxHp = 60000;
  battleStep(s, log);
  battleStep(s, log);
  battleStep(s, log);
  CHECK_EQ((int)t.tauntT, 0);
  bool fin = false;
  for (int i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_TIMER_END && log.ev[i].value == EFF_TAUNT) fin = true;
  CHECK(fin);
}

TEST(effects, encanto_baja_el_ataque_del_enemigo) {
  BattleState s = duelo();
  BattleMon& t = battleSlot(s, 3);
  const int stat = t.st[0] >= t.st[2] ? 0 : 2;
  BattleLog log = {};
  battleSupportAction(s, log, {0, 3, EFF_CHARM, 0, 0, 0});
  CHECK_EQ((int)t.stage[stat], -1);
  battleSupportAction(s, log, {0, 3, EFF_CHARM, 0, 0, 0});
  CHECK_EQ((int)t.stage[stat], -2);
  const int n = log.n;
  battleSupportAction(s, log, {0, 3, EFF_CHARM, 0, 0, 0});  // al piso
  CHECK_EQ((int)t.stage[stat], -2);
  CHECK(log.n == n || log.ev[n].type != BE_SUPPORT);
}

TEST(effects, pasivas_fuerza_y_coraza_cambian_el_factor) {
  BattleState s = duelo();
  s.side[0].mon[0].passive = EFF_POWER;
  int n, d;
  battleFx(s, battleSlot(s, 0), battleSlot(s, 3), n, d);
  CHECK_EQ(n * 10, d * 11);
  s.side[0].mon[0].passive = EFF_NONE;
  s.side[1].mon[0].passive = EFF_ARMOR;
  battleFx(s, battleSlot(s, 0), battleSlot(s, 3), n, d);
  CHECK_EQ(n * 10, d * 9);
}

TEST(effects, regenerar_cura_un_dieciseisavo_al_final_del_turno) {
  BattleState s = duelo();
  BattleMon& m = battleSlot(s, 0);
  m.passive = EFF_REGEN;
  m.maxHp = 160;
  m.hp = 100;
  s.side[1].mon[0].hp = s.side[1].mon[0].maxHp = 60000;
  BattleLog log = {};
  // el rival pega, asi que miramos el evento de cura propio
  battleStep(s, log);
  bool cura = false;
  for (int i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_HEAL && (log.ev[i].actor & 15) == 0 && (log.ev[i].actor >> 4) == 0) cura = true;
  CHECK(cura);
}

TEST(effects, sel_de_los_ids_nuevos_solo_en_su_hueco) {
  Athlete a = athleteOf(25);
  a.supportSel = skillSelOf(EFF_PROTECT);      // suporte nuevo valido
  Athlete b = athleteOf(25);
  b.supportSel = skillSelOf(EFF_POWER);        // pasiva: no vale como suporte
  Athlete c = athleteOf(25);
  c.supportSel = 11;                            // id 10 (Resistente): no vale como suporte
  Athlete d = athleteOf(25);
  d.passiveSel = skillSelOf(EFF_PROTECT);      // suporte: no vale como pasiva
  Athlete e = athleteOf(25);
  e.passiveSel = skillSelOf(EFF_ARMOR);        // pasiva nueva valida
  const Athlete team[2][3] = {{a, b, c}, {d, e, athleteOf(3)}};
  const uint8_t lv[2][3] = {{30, 30, 30}, {30, 30, 30}};
  BattleState s;
  battleInit(s, team, lv, 1);
  CHECK_EQ(battleSlot(s, 0).support, (uint8_t)EFF_PROTECT);
  CHECK_EQ(battleSlot(s, 1).support, battleSupportOf(25));
  CHECK_EQ(battleSlot(s, 2).support, battleSupportOf(25));
  CHECK_EQ(battleSlot(s, 3).passive, battlePassive(25));
  CHECK_EQ(battleSlot(s, 4).passive, (uint8_t)EFF_ARMOR);
}

TEST(effects, ia_elige_clima_solo_si_favorece_al_equipo) {
  // Squirtle (agua) con Chuva contra Charmander: favorece; contra Bulbasaur-Squirtle neutro...
  BattleState s = duelo(7, 4);
  BattleMon& m = battleSlot(s, 0);
  m.support = EFF_RAIN;
  s.turn = 1;
  CHECK_EQ(battleChoose(s, 0).effect, EFF_RAIN);
  m.support = EFF_SUN;  // sol: castiga al agua
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_NONE);
  m.support = EFF_RAIN;
  s.wx = BW_RAIN;       // ya llueve
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_NONE);
}

TEST(effects, el_log_de_una_lucha_con_todo_cabe_y_termina) {
  uint32_t x = 7;
  auto rnd = [&]() { x = x * 1664525u + 1013904223u; return x >> 8; };
  int maxEv = 0;
  for (int i = 0; i < 400; ++i) {
    Athlete t[2][3];
    uint8_t lv[2][3];
    for (int sd = 0; sd < 2; ++sd)
      for (int k = 0; k < 3; ++k) {
        t[sd][k] = athleteOf(1 + rnd() % 1025);
        t[sd][k].supportSel = sd == 0 ? skillSelOf((uint8_t)(12 + rnd() % 8)) : 0;
        t[sd][k].passiveSel = sd == 0 ? skillSelOf(20 + rnd() % 4) : 0;
        lv[sd][k] = 20 + rnd() % 60;
      }
    BattleState s;
    BattleLog log = {};
    battleInit(s, t, lv, 100 + i, nullptr, (uint8_t)(rnd() % BW_COUNT));
    battleRun(s, log);
    CHECK(s.winner < 2);
    CHECK(!log.overflow);
    if (log.n > maxEv) maxEv = log.n;
  }
  CHECK(maxEv < 511);
}

// ---------- 3.5 ruta automatica ----------

static IdlePet pIdle() {
  IdlePet p = {};
  p.eligible = true;
  p.energy = 100;
  p.team[0] = athleteOf(7);
  p.team[1] = athleteOf(1);
  p.team[2] = athleteOf(4);
  p.levels[0] = p.levels[1] = p.levels[2] = 30;
  return p;
}

static uint8_t wxDeLaLucha(const IdlePet& base, uint32_t t) {
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, t);
  IdlePet p = base;
  static BattleState st;
  static BattleLog log;
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  const IdleFight f = idleFightRun(s, p, en, 0, t, 0, st, log);
  CHECK(f.fought);
  return st.wxBase;
}

TEST(idle_wx, rota_usa_el_clima_conocido_con_dia_o_noche_de_cada_lucha) {
  const uint32_t D = 20000u * 86400u;
  IdlePet p = pIdle();
  p.wx = snap(WX_CLEAR, 390, 1170, D + 11 * 3600);
  CHECK_EQ(wxDeLaLucha(p, D + 12 * 3600), (uint8_t)BW_SUN);    // 12:00: dia
  CHECK_EQ(wxDeLaLucha(p, D + 23 * 3600), (uint8_t)BW_NONE);   // 23:00: noche (misma lectura, 12 h)
  p.wx = snap(WX_RAIN, 390, 1170, D + 11 * 3600);
  CHECK_EQ(wxDeLaLucha(p, D + 23 * 3600), (uint8_t)BW_RAIN);
}

TEST(idle_wx, mas_de_24h_o_sin_snapshot_es_sin_clima) {
  const uint32_t D = 20000u * 86400u;
  IdlePet p = pIdle();
  p.wx = snap(WX_RAIN, 390, 1170, D);
  CHECK_EQ(wxDeLaLucha(p, D + 25 * 3600), (uint8_t)BW_NONE);
  IdlePet q = pIdle();  // sin tiempo conocido
  CHECK_EQ(wxDeLaLucha(q, D + 12 * 3600), (uint8_t)BW_NONE);
}

TEST(idle_wx, clima_fijo_manda_sobre_el_snapshot) {
  const uint32_t D = 20000u * 86400u;
  IdlePet p = pIdle();
  p.wx = snap(WX_RAIN, 390, 1170, 0);
  p.wxFixed = BW_SNOW;
  CHECK_EQ(wxDeLaLucha(p, D + 12 * 3600), (uint8_t)BW_SNOW);
  p.wxFixed = BW_NONE;
  CHECK_EQ(wxDeLaLucha(p, D + 12 * 3600), (uint8_t)BW_NONE);
}

TEST(idle_wx, idleState_mide_36_bytes_v2) {
  CHECK_EQ(sizeof(IdleState), (size_t)36);
}
