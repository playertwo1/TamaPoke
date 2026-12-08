#include "framework.h"
#include "../battle_menu.h"
#include "../battle_replay.h"
#include "../idle_battle.h"
#include "../gyms.h"
#include "sim_player_moves.h"
#include <cstdio>
#include <cstring>
#include <vector>

// Menu novo (docs/battle/MENU.md): HP inicial del motor, niveles de gimnasio y Copa, premio de la
// Copa, la lucha de las Rotas y las simulaciones de calibracion.

static const uint32_t T0 = 20000u * 86400u;

static Athlete trained(int16_t dex, uint8_t tr) {
  Athlete a = athleteOf(dex);
  a.trAtk = a.trDef = a.trSpe = tr;
  return a;
}

// ---------- motor: HP inicial ----------

TEST(menu, battleInit_sin_startHp_es_igual_que_antes) {
  const Athlete team[2][3] = {{athleteOf(9), athleteOf(3), athleteOf(6)},
                              {athleteOf(130), athleteOf(149), athleteOf(65)}};
  const uint8_t lv[2][3] = {{30, 30, 30}, {33, 33, 33}};
  BattleState a, b;
  BattleLog la = {}, lb = {};
  battleInit(a, team, lv, 7);
  battleInit(b, team, lv, 7, nullptr);
  CHECK(!memcmp(&a, &b, sizeof(a)));
  battleRun(a, la);
  battleRun(b, lb);
  CHECK_EQ(la.n, lb.n);
  CHECK(!memcmp(la.ev, lb.ev, la.n * sizeof(BattleEvent)));
}

TEST(menu, startHp_corta_en_el_maximo_y_no_toca_al_rival) {
  const Athlete team[2][3] = {{athleteOf(9), athleteOf(3), athleteOf(6)},
                              {athleteOf(130), athleteOf(149), athleteOf(65)}};
  const uint8_t lv[2][3] = {{30, 30, 30}, {33, 33, 33}};
  const uint16_t hp[3] = {10, 60000, 1};
  BattleState s;
  battleInit(s, team, lv, 7, hp);
  CHECK_EQ(battleSlot(s, 0).hp, 10);
  CHECK_EQ(battleSlot(s, 1).hp, battleSlot(s, 1).maxHp);  // por encima del maximo: el maximo
  CHECK_EQ(battleSlot(s, 2).hp, 1);
  for (int i = 3; i < 6; ++i) CHECK_EQ(battleSlot(s, i).hp, battleSlot(s, i).maxHp);
}

TEST(menu, el_caido_no_actua_ni_aplica_intimidate) {
  // Gyarados (130) tiene Intimidate de pasiva: caido no baja el Ataque del rival ni sale en el log
  CHECK_EQ(battlePassive(130), (uint8_t)EFF_INTIMIDATE);
  const Athlete team[2][3] = {{athleteOf(130), athleteOf(3), athleteOf(6)},
                              {athleteOf(9), athleteOf(65), athleteOf(94)}};
  const uint8_t lv[2][3] = {{40, 40, 40}, {40, 40, 40}};
  const uint16_t hp[3] = {0, 9999, 9999};
  BattleState s;
  BattleLog log = {};
  battleInit(s, team, lv, 11, hp);
  CHECK_EQ(battleSlot(s, 0).hp, 0);
  for (int i = 3; i < 6; ++i) CHECK_EQ(battleSlot(s, i).stage[0], 0);
  battleRun(s, log);
  for (int i = 0; i < log.n; ++i) {
    CHECK(log.ev[i].type != BE_INTIMIDATE || (log.ev[i].actor & 15) != 0);
    CHECK((log.ev[i].actor & 15) != 0 || log.ev[i].type == BE_START || log.ev[i].type == BE_END ||
          (log.ev[i].actor >> 4) == 0);  // el puesto 0 solo aparece como objetivo (no actua)
  }
  CHECK_EQ(battleSlot(s, 0).hp, 0);
}

TEST(menu, replayInit_con_startHp) {
  BattleLog log = {};
  const bool present[6] = {true, true, true, true, true, false};
  const uint8_t hp0[6] = {0, 100, 255, 255, 40, 0};
  Replay r;
  replayInit(r, log, present, hp0);
  for (int i = 0; i < 6; ++i) CHECK_EQ(r.view.hp[i], hp0[i]);
  replayInit(r, log, present);  // sin startHp: 255 donde hay alguien
  for (int i = 0; i < 6; ++i) CHECK_EQ(r.view.hp[i], present[i] ? 255 : 0);
}

TEST(menu, el_hp_pasa_de_una_lucha_a_la_otra) {
  // dos luchas seguidas: lo que queda en la primera es el HP con que empieza la segunda
  const Athlete player[3] = {trained(9, 40), trained(3, 40), trained(6, 40)};
  const uint16_t lv[3] = {30, 30, 30};
  const uint8_t bonds[3] = {0, 0, 0};
  const int16_t foes[3] = {87, 91, 124};
  BattleState s1, s2;
  BattleLog log = {};
  battleGymInit(s1, player, lv, bonds, foes, 0, 5, 30);
  battleRun(s1, log);
  uint16_t carry[3];
  for (int i = 0; i < 3; ++i) carry[i] = battleSlot(s1, i).hp;
  battleGymInit(s2, player, lv, bonds, foes, 0, 6, 30, nullptr, carry);
  for (int i = 0; i < 3; ++i) CHECK_EQ(battleSlot(s2, i).hp, carry[i]);
  for (int i = 3; i < 6; ++i) CHECK_EQ(battleSlot(s2, i).hp, battleSlot(s2, i).maxHp);
}

// ---------- niveles, premio ----------

TEST(menu, nivel_medio_del_equipo) {
  const uint16_t lv[3] = {10, 20, 31};
  const int16_t d3[3] = {1, 2, 3}, d2[3] = {1, 2, 0}, d0[3] = {0, 0, 0};
  CHECK_EQ(menuTeamLevel(lv, d3), 20);  // (61 + 1) / 3
  CHECK_EQ(menuTeamLevel(lv, d2), 15);  // vaga vazia nao conta
  CHECK_EQ(menuTeamLevel(lv, d0), 1);
  const uint16_t big[3] = {250, 250, 250};
  CHECK_EQ(menuTeamLevel(big, d3), 100);
}

TEST(menu, nivel_del_ginasio_de_0_a_7) {  // 7.12b: el bonus bajo de +2..+9 (7.7) a +0..+7; 8.4: mas el ajuste de la region
  // Kanto: ajuste -3 en Nv30 y -7 en Nv60 (MENU_REGION_TUNE[0].gym)
  for (int g = 0; g < 8; ++g) CHECK_EQ(menuGymFoeLevel(60, g, 0), 53 + g);
  for (int g = 0; g < 8; ++g) CHECK_EQ(menuGymFoeLevel(30, g, 0), 27 + g);
  CHECK_EQ(menuGymFoeLevel(60, 7, 0), 60);
  CHECK_EQ(menuGymFoeLevel(45, 0, 0), 40);  // entre Nv30 (-3) y Nv60 (-7): -5
  CHECK_EQ(menuGymFoeLevel(5, 0, 0), 2);  // por debajo de Nv30 vale el ajuste de Nv30; sin suelo por region: manda el equipo
  CHECK_EQ(menuGymFoeLevel(100, 7, 0), 95);
  CHECK_EQ(menuGymFoeLevel(110, 7, 0), 100);  // tope
  // en las anclas (Nv30 y Nv60) el ajuste de cada region es exactamente el de la tabla
  for (uint8_t r = 0; r < MENU_REGIONS; ++r) {
    CHECK_EQ(menuGymFoeLevel(30, 0, r), 30 + MENU_REGION_TUNE[r].gym[0]);
    CHECK_EQ(menuGymFoeLevel(60, 3, r), 60 + 3 + MENU_REGION_TUNE[r].gym[1]);
  }
  CHECK_EQ(menuGymFoeLevel(60, 0, 77), menuGymFoeLevel(60, 0, 0));  // region desconocida: la de Kanto
}

TEST(menu, el_lider_entrena_al_menos_como_el_equipo) {
  const Athlete propio = leaderAthlete(95, gymDifficulty(0, 0));  // entrenamiento bajo en Kanto
  const Athlete a = menuGymLeader(95, gymDifficulty(0, 0), 40, 60);  // 40 + 60 * 15 % = 49
  CHECK_EQ((int)a.trAtk, 49);
  CHECK_EQ((int)a.trDef, 49);
  CHECK_EQ((int)a.trSpe, 49);
  CHECK_EQ((int)a.geneAtk, (int)propio.geneAtk);
  const Athlete b = menuGymLeader(95, gymDifficulty(0, 0), 0, 1);  // equipo sin entrenar: el suyo
  CHECK_EQ((int)b.trAtk, (int)propio.trAtk);
  CHECK_EQ((int)menuGymLeader(95, gymDifficulty(0, 0), 100, 100).trAtk, 100);  // tope
  const uint16_t lv[3] = {10, 10, 10};
  Athlete eq[3] = {trained(1, 30), trained(2, 60), trained(0, 90)};  // la vaga vacia no cuenta
  CHECK_EQ((int)menuTeamTraining(eq), 45);
  (void)lv;
}

TEST(menu, nivel_de_la_copa_crece_por_ronda_y_nivel_del_equipo) {
  // 8.4: Kanto = ancla -6 / 0 / +3 en Nv30 / 50 / 70 y delta por combate {0, 0, -1, 0, +1} sobre {6, 7, 7, 8, 9}
  const int esperado[5] = {6, 7, 6, 8, 10};
  for (int m = 0; m < 5; ++m) CHECK_EQ(menuCupFoeLevel(50, m, 0), 50 + esperado[m]);
  CHECK_EQ(menuCupFoeLevel(30, 0, 0), 30);  // 30 + 6 - 6
  CHECK_EQ(menuCupFoeLevel(70, 4, 0), 83);  // 70 + 9 + 1 + 3
  CHECK_EQ(menuCupFoeLevel(60, 0, 0), 68);  // entre Nv50 (0) y Nv70 (+3): +1,5 redondea a +2
  CHECK_EQ(menuCupFoeLevel(20, 0, 0), 20);  // por debajo de Nv30 vale el ajuste de Nv30
  CHECK_EQ(menuCupFoeLevel(95, 4, 0), 100);
  CHECK_EQ(menuCupFoeLevel(50, 9, 0), menuCupFoeLevel(50, 4, 0));  // combate fuera de 0..4: el del campeon
  CHECK_EQ(menuCupFoeLevel(50, 0, 77), menuCupFoeLevel(50, 0, 0));  // region desconocida: la de Kanto
  // en las anclas (Nv30 / 50 / 70) el nivel de cada region es media + bonus + delta del combate + el ajuste de la tabla
  for (uint8_t r = 0; r < MENU_REGIONS; ++r)
    for (int m = 0; m < 5; ++m) {
      const MenuRegionTune& t = MENU_REGION_TUNE[r];
      for (int i = 0; i < 3; ++i) {
        const int lv = 30 + 20 * i;
        CHECK_EQ(menuCupFoeLevel(lv, m, r), lv + MENU_CUP_BONUS[m] + t.member[m] + t.cup[i]);
      }
    }
  const Athlete r = menuCupRival(95);
  CHECK_EQ((int)r.geneAtk, 90);
  CHECK_EQ((int)r.trAtk, 0);
}

TEST(menu, premio_de_la_copa) {
  int cuenta[11] = {};
  for (uint32_t r = 0; r < 4000; ++r) ++cuenta[menuCupPrize(r, false)];
  CHECK_EQ(cuenta[CUP_EGG_LEGEND], 400);  // 9.C: diez casillas con el mismo peso
  CHECK_EQ(cuenta[CUP_MEGA_STONE], 400);
  CHECK_EQ(cuenta[CUP_ABILITY_DISC], 400);
  CHECK_EQ(cuenta[CUP_SHINY_CHARM], 400);
  CHECK_EQ(cuenta[CUP_EGG_SHINY], 0);
  for (int p = CUP_UMBRELLA; p <= CUP_CAPE_STORM; ++p) CHECK_EQ(cuenta[p], 400);
  memset(cuenta, 0, sizeof(cuenta));
  for (uint32_t r = 0; r < 4000; ++r) ++cuenta[menuCupPrize(r, true)];  // ya se dio el amuleto
  CHECK_EQ(cuenta[CUP_SHINY_CHARM], 0);
  CHECK_EQ(cuenta[CUP_EGG_SHINY], 400);
  CHECK_EQ(cuenta[CUP_EGG_LEGEND] + cuenta[CUP_MEGA_STONE] + cuenta[CUP_ABILITY_DISC], 1200);
}

// ---------- lucha de las Rotas ----------

static IdlePet equipo(uint16_t lv, uint8_t tr = 20) {
  IdlePet p = {};
  p.eligible = true;
  p.energy = 100;
  const int16_t dex[3] = {7, 1, 4};
  for (int i = 0; i < 3; ++i) {
    p.team[i] = trained(dex[i], tr);
    p.levels[i] = lv;
  }
  return p;
}

TEST(menu, idleFightRun_igual_que_idleFight_con_sal_0) {
  for (uint32_t k = 0; k < 40; ++k) {
    IdleState s1, s2;
    idleDefaults(s1);
    idleEnable(s1, 1, T0);
    s2 = s1;
    IdlePet p1 = equipo(25), p2 = equipo(25);
    EnergyPool e1 = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
    EnergyPool e2 = e1;
    static BattleState st;
    static BattleLog lg;
    const uint32_t t = T0 + k * 7200;
    const IdleFight a = idleFight(s1, p1, e1, t);
    const IdleFight b = idleFightRun(s2, p2, e2, 1, t, 0, st, lg);
    CHECK_EQ(a.won, b.won);
    CHECK_EQ(a.points, b.points);
    CHECK_EQ(e1.cur, e2.cur);
    CHECK_EQ(p1.energy, 100);
    CHECK_EQ(p2.energy, 100);
    CHECK(!memcmp(&s1, &s2, sizeof(s1)));
    CHECK(lg.n > 0);
  }
}

TEST(menu, luta_na_hora_usa_a_regiao_pedida_e_a_sal) {
  IdleState s;
  idleDefaults(s);  // rota desligada: a luta na hora funciona igual
  IdlePet p = equipo(25);
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  static BattleState st;
  static BattleLog lg;
  const IdleFight f = idleFightRun(s, p, en, 2, T0, 123, st, lg);
  CHECK(f.fought);
  CHECK_EQ(en.cur, (uint8_t)(ENERGY_ROUTES_CAP - ENERGY_ROUTE_FIGHT_COST));
  CHECK_EQ(p.energy, 100);  // 10.C: nao desconta pet.energy
  CHECK_EQ(s.region, IDLE_OFF);  // a regiao da rota automatica nao muda
  CHECK_EQ(s.nextAt, 0u);
  // sal diferente = outra luta (mesmo horario)
  IdleState s2 = s;
  IdlePet p2 = equipo(25);
  EnergyPool en2 = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  static BattleLog lg2;
  static BattleState st2;
  idleFightRun(s2, p2, en2, 2, T0, 124, st2, lg2);
  bool igual = lg.n == lg2.n && !memcmp(lg.ev, lg2.ev, lg.n * sizeof(BattleEvent));
  CHECK(!igual);
  // regiao invalida ou sem energia: nao luta nem debita
  IdlePet p3 = equipo(25);
  EnergyPool en3 = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  CHECK(!idleFightRun(s, p3, en3, REGION_COUNT, T0, 0, st, lg).fought);
  CHECK_EQ(en3.cur, ENERGY_ROUTES_CAP);
  en3.cur = ENERGY_ROUTE_FIGHT_COST - 1;
  CHECK(!idleFightRun(s, p3, en3, 0, T0, 0, st, lg).fought);
  CHECK_EQ(en3.cur, (uint8_t)(ENERGY_ROUTE_FIGHT_COST - 1));
}

TEST(menu, idleRollDay_so_zera_quando_o_dia_avanca) {
  IdleState s;
  idleDefaults(s);
  s.day = 100;
  s.foughtToday = 5;
  s.trainToday = 4;
  idleRollDay(s, 100 * 86400 + 5);
  CHECK_EQ(s.foughtToday, 5);
  idleRollDay(s, 99 * 86400);
  CHECK_EQ(s.trainToday, 4);
  idleRollDay(s, 101 * 86400);
  CHECK_EQ(s.foughtToday, 0);
  CHECK_EQ(s.trainToday, 0);
  CHECK_EQ(s.day, 101u);
}

// ---------- simulaciones ----------

struct SimTeam { const char* nome; int16_t dex[3]; };
// "bien montado": tres especies de tipos distintos, formas finales de lineas conocidas (10 equipos)
static const SimTeam EQUIPES[] = {
  {"Blastoise/Venusaur/Charizard", {9, 3, 6}},
  {"Alakazam/Gengar/Dragonite", {65, 94, 149}},
  {"Snorlax/Gyarados/Arcanine", {143, 130, 59}},
  {"Machamp/Lapras/Jolteon", {68, 131, 135}},
  {"Gyarados/Espeon/Tyranitar", {130, 196, 248}},
  {"Garchomp/Lucario/Salamence", {445, 448, 373}},
  {"Venusaur/Snorlax/Raichu", {3, 143, 26}},
  {"Charizard/Butterfree/Beedrill", {6, 12, 15}},
  {"Gengar/Steelix/Machamp", {94, 208, 68}},
  {"Dragonite/Dewgong/Jolteon", {149, 87, 135}},
};
static const int N_EQUIPES = sizeof(EQUIPES) / sizeof(EQUIPES[0]);

// victorias (%) de un equipo (genes 100, entrenamiento tr, nivel lv en las 3 vagas) en un gimnasio, con las
// reglas del juego: nivel menuGymFoeLevel y lideres de menuGymLeader (como startGymBattle)
static double vitoriaGinasio(const SimTeam& t, uint16_t lv, uint8_t tr, uint8_t region, uint8_t gym,
                             int semillas) {
  Athlete a[3];
  for (int i = 0; i < 3; ++i) a[i] = trained(t.dex[i], tr);
  const uint16_t lvs[3] = {lv, lv, lv};
  simApplyAutoMoves(a, lvs);
  const int16_t dex[3] = {t.dex[0], t.dex[1], t.dex[2]};
  const uint8_t bonds[3] = {0, 0, 0};
  const uint8_t diff = gymDifficulty(region, gym);
  const uint8_t avg = menuTeamLevel(lvs, dex);
  const uint8_t foeLv = menuGymFoeLevel(avg, gym, region);
  Athlete rivales[3];
  for (int i = 0; i < 3; ++i)
    rivales[i] = menuGymRival(region, gym, i, GYMS[region][gym].leader.team[i], diff, menuTeamTraining(a), avg, foeLv);
  int ganadas = 0;
  for (int k = 0; k < semillas; ++k) {
    BattleState s;
    BattleLog log = {};
    battleGymInit(s, a, lvs, bonds, GYMS[region][gym].leader.team, diff, 1000 + k * 7919, foeLv, rivales,
                  nullptr, BW_NONE, true, true);
    ganadas += battleRun(s, log) == 0;
  }
  return 100.0 * ganadas / semillas;
}

static double mediaGinasios(uint8_t region, uint16_t lv, uint8_t tr, int semillas) {
  double suma = 0;
  int n = 0;
  for (const SimTeam& t : EQUIPES)
    for (int g = 0; g < 8; ++g) {
      suma += vitoriaGinasio(t, lv, tr, region, g, semillas);
      ++n;
    }
  return suma / n;
}

TEST(menu, simulacion_ginasio_time_bien_montado) {
  std::printf("\n  Victoria en los gimnasios (media de los 8 de la region; 10 equipos x 30 semillas):\n");
  std::printf("  %-8s %-8s %-9s %-9s\n", "region", "nivel", "treino 30", "treino 70");
  for (uint8_t region : {0, 3, 6})
    for (uint16_t lv : {20, 30, 40, 60, 90})
      std::printf("  r%-7u Nv%-6u %6.1f%%   %6.1f%%\n", region, lv, mediaGinasios(region, lv, 30, 30),
                  mediaGinasios(region, lv, 70, 30));
  // meta recalibrada: un equipo bien montado gana entre el 60 y el 80 % en Kanto, creciendo con el nivel
  for (uint8_t tr : {30, 70}) {
    const double v30 = mediaGinasios(0, 30, tr, 30);
    const double v40 = mediaGinasios(0, 40, tr, 30);
    const double v60 = mediaGinasios(0, 60, tr, 30);
    CHECK_RANGE(v30, 60.0, 80.0);
    CHECK_RANGE(v40, 60.0, 80.0);
    CHECK_RANGE(v60, 60.0, 80.0);
    CHECK(v60 > v30);
  }
}

// la Copa (Q-D21): 5 luchas seguidas, el equipo vuelve entero antes de cada una (sin startHp), los rivales
// son menuCupRival a menuCupFoeLevel. Devuelve cuantas gana seguidas (0..5); 5 = campeon
static int copaGanadas(const SimTeam& t, uint16_t lv, uint8_t tr, uint8_t region, uint32_t semilla) {
  Athlete a[3];
  for (int i = 0; i < 3; ++i) a[i] = trained(t.dex[i], tr);
  const uint16_t lvs[3] = {lv, lv, lv};
  simApplyAutoMoves(a, lvs);
  const int16_t dex[3] = {t.dex[0], t.dex[1], t.dex[2]};
  const uint8_t bonds[3] = {0, 0, 0};
  const uint8_t avg = menuTeamLevel(lvs, dex);
  for (int m = 0; m < CUP_FIGHTS; ++m) {
    Athlete rivales[3];
    for (int i = 0; i < 3; ++i) rivales[i] = menuCupRivalAt(region, m, i, LEAGUE[region][m].team[i], menuCupFoeLevel(avg, m, region));
    BattleState s;
    BattleLog log = {};
    battleGymInit(s, a, lvs, bonds, LEAGUE[region][m].team, leagueDifficulty(region, m),
                  semilla + m * 104729u, menuCupFoeLevel(avg, m, region), rivales, nullptr, BW_NONE, true, true);
    if (battleRun(s, log) != 0) return m;
  }
  return CUP_FIGHTS;
}

static double campeonesCopa(uint8_t region, uint16_t lv, uint8_t tr, int semillas) {
  int camp = 0, n = 0;
  for (const SimTeam& t : EQUIPES)
    for (int k = 0; k < semillas; ++k) {
      camp += copaGanadas(t, lv, tr, region, 7000 + k * 7919) == CUP_FIGHTS;
      ++n;
    }
  return 100.0 * camp / n;
}

TEST(menu, simulacion_copa_cura_total_y_rivales_sin_entrenar) {
  std::printf("\n  Copa: campeon %% (10 equipos; el equipo se cura antes de cada lucha):\n");
  std::printf("  %-8s %-8s %-8s %-8s %-8s %-8s %-8s\n", "region", "nivel", "semillas", "tr 20", "tr 40", "tr 60", "tr 80");
  for (uint8_t region : {0, 3, 6})
    for (uint16_t lv : {30, 50, 70, 90}) {
      const bool calibracion = region == 0 && lv <= 70;
      const int semillas = calibracion ? 1000 : 40;
      const double tr40 = campeonesCopa(region, lv, 40, semillas);
      const double tr60 = campeonesCopa(region, lv, 60, semillas);
      std::printf("  r%-7u Nv%-6u %-8d %6.2f%% %6.2f%% %6.2f%% %6.2f%%\n", region, lv, semillas,
                  campeonesCopa(region, lv, 20, semillas), tr40, tr60, campeonesCopa(region, lv, 80, semillas));
      if (calibracion) {
        // 7.12b: con los equipos rivales explicitos (battle_rival.h) la Copa de Kanto salia por DEBAJO de la faixa
        // (tr40: 11,4 / 8,9 / 7,0 %); la faixa no se afloja, se recalibro el nivel (menuCupFoeLevel; 8.4: tabla por region).
        CHECK_RANGE(tr40, 12.0, 40.0);
        CHECK_RANGE(tr60, 12.0, 40.0);
      }
    }
  // repetible con la misma semilla
  CHECK_EQ(copaGanadas(EQUIPES[0], 70, 40, 0, 1), copaGanadas(EQUIPES[0], 70, 40, 0, 1));
}

// 8.4: las 9 regiones en las faixas de D4 (docs/battle/EQUILIBRIO-8-4.md). Mismos equipos y semillas (sub-conjunto) que
// las simulaciones de arriba; 7.12b solo exigia Kanto y dejaba Hoenn, Kalos, Alola y Galar fuera de la faixa de la Copa.
TEST(menu, simulacion_ginasios_en_las_9_regiones_60_a_80) {  // treino 30, 10 equipos x 8 gimnasios x 125 semillas
  std::printf("\n  Ginasios (media de los 8, treino 30): region Nv30 / Nv60\n");
  for (uint8_t region = 0; region < MENU_REGIONS; ++region) {
    const double v30 = mediaGinasios(region, 30, 30, 125);
    const double v60 = mediaGinasios(region, 60, 30, 125);
    std::printf("  r%u Nv30 %6.2f%% / Nv60 %6.2f%%\n", region, v30, v60);
    CHECK_RANGE(v30, 60.0, 80.0);
    CHECK_RANGE(v60, 60.0, 80.0);
    CHECK(v60 > v30);
  }
  // quanto maior o nivel do jogador sobre um mesmo lider (foeLv fixo = 35), maior a chance de vitoria
  auto vsLiderFixo = [](uint16_t playerLv) {
    int ganadas = 0, total = 0;
    const uint8_t foeLv = 35;
    const uint8_t diff = gymDifficulty(0, 3);
    Athlete rivales[3];
    for (int i = 0; i < 3; ++i)
      rivales[i] = menuGymRival(0, 3, i, GYMS[0][3].leader.team[i], diff, 30, 35, foeLv);
    const uint8_t bonds[3] = {0, 0, 0};
    for (const SimTeam& t : EQUIPES) {
      Athlete a[3];
      for (int i = 0; i < 3; ++i) a[i] = trained(t.dex[i], 30);
      const uint16_t lvs[3] = {playerLv, playerLv, playerLv};
      simApplyAutoMoves(a, lvs);
      for (int k = 0; k < 40; ++k) {
        BattleState s;
        BattleLog log = {};
        battleGymInit(s, a, lvs, bonds, GYMS[0][3].leader.team, diff, 1000 + k * 7919, foeLv, rivales,
                      nullptr, BW_NONE, true, true);
        ganadas += battleRun(s, log) == 0;
        ++total;
      }
    }
    return 100.0 * ganadas / total;
  };
  const double f25 = vsLiderFixo(25);
  const double f35 = vsLiderFixo(35);
  const double f45 = vsLiderFixo(45);
  CHECK(f25 < f35);
  CHECK(f35 < f45);
}

TEST(menu, simulacion_copa_en_las_9_regiones_12_a_40) {  // 10 equipos x 200 semillas, treino 40 y 60, Nv30 / 50 / 70
  std::printf("\n  Copa (campeon %%): region Nv30 / Nv50 / Nv70, treino 40 y 60\n");
  for (uint8_t region = 0; region < MENU_REGIONS; ++region)
    for (uint16_t lv : {30, 50, 70}) {
      const double tr40 = campeonesCopa(region, lv, 40, 200);
      const double tr60 = campeonesCopa(region, lv, 60, 200);
      std::printf("  r%u Nv%u  %6.2f%% %6.2f%%\n", region, lv, tr40, tr60);
      CHECK_RANGE(tr40, 12.0, 40.0);
      CHECK_RANGE(tr60, 12.0, 40.0);
    }
}

// economia de puntos: una semana de Rotas manuales + la automatica. La tasa
// de victoria sale de idleFightRun de verdad (equipo bien montado, region 0 y 3, sin contar el ajedrez ni
// los premios de gimnasio/Copa); la energia solo limita cuantas luchas caben por dia.
TEST(menu, economia_de_puntos_de_una_semana_en_rotas) {
  std::printf("\n  Puntos por dia en Rotas (win%% medido en 200 luchas; energia limita las luchas al dia):\n");
  std::printf("  %-8s %-8s %-9s %-10s %-10s %-10s\n", "region", "nivel", "victoria", "5 luchas", "10 luchas", "12 luchas");
  for (uint8_t region : {0, 3, 6})
    for (uint16_t lv : {30, 60}) {
      IdleState s;
      idleDefaults(s);
      int ganadas = 0, pts = 0;
      for (int i = 0; i < 200; ++i) {
        IdlePet p = equipo(lv, 40);
        simApplyAutoMoves(p.team, p.levels);
        static BattleState st;
        static BattleLog lg;
        EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
        const IdleFight f = idleFightRun(s, p, en, region, T0 + i * 7200, i * 31u, st, lg);
        ganadas += f.won;
        pts += f.points;
      }
      const double porLucha = pts / 200.0;
      std::printf("  r%-7u Nv%-6u %5.1f%%    %6.1f     %6.1f     %6.1f\n", region, lv, 100.0 * ganadas / 200,
                  porLucha * 5, porLucha * 10, porLucha * 12);
      CHECK(porLucha > 0);
    }
}
