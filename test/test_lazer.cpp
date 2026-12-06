// Lazer nuevo y suerte del dia (docs/battle/LAZER.md): luck.h, lazer.h, battleApplyMeal.
#include "framework.h"
#include "../luck.h"
#include "../lazer.h"
#include "../battle_gym.h"
#include <cstring>

static const uint32_t DAY0 = 20771;

TEST(lazer, la_suerte_es_determinista_y_reparte_40_40_20) {
  int n[3] = {};
  for (uint32_t d = DAY0; d < DAY0 + 3000; d++) {
    uint8_t a = luckOfDay(777, d), b = luckOfDay(777, d);
    CHECK_EQ((int)a, (int)b);  // mismo valor todo el dia
    CHECK(a <= LUCK_WON);
    n[a]++;
  }
  CHECK_MSG(n[LUCK_NONE] > 1050 && n[LUCK_NONE] < 1350, "40 % normal");
  CHECK_MSG(n[LUCK_PLAYED] > 1050 && n[LUCK_PLAYED] < 1350, "40 % buena");
  CHECK_MSG(n[LUCK_WON] > 480 && n[LUCK_WON] < 720, "20 % muy buena");
  CHECK_EQ((int)luckOfDay(777, 0), (int)LUCK_NONE);  // sin reloj
  int distintas = 0;  // otra semilla = otros dias de suerte
  for (uint32_t d = DAY0; d < DAY0 + 200; d++) distintas += luckOfDay(1, d) != luckOfDay(2, d);
  CHECK(distintas > 50);
}

TEST(lazer, una_vez_al_dia) {
  CHECK(lazerAvail(0, DAY0));
  CHECK(!lazerAvail((uint16_t)DAY0, DAY0));
  CHECK(lazerAvail((uint16_t)DAY0, DAY0 + 1));
  CHECK_MSG(!lazerAvail(0, 0), "sin reloj no se juega");
}

TEST(lazer, el_dojo_comparte_el_tope_de_6_con_las_rutas_y_el_100) {
  uint8_t hoy = 0, tr = 10;
  for (int i = 0; i < 6; i++) CHECK(dojoTrain(hoy, tr));
  CHECK_EQ((int)tr, 16);
  CHECK_EQ((int)hoy, 6);
  CHECK(!dojoTrain(hoy, tr));  // el tope del dia
  CHECK_EQ((int)tr, 16);
  hoy = 5;
  tr = 99;
  CHECK(dojoTrain(hoy, tr));   // 99 -> 100
  CHECK(!dojoTrain(hoy, tr));  // ya al maximo: no gasta del tope
  CHECK_EQ((int)hoy, 6);
  hoy = 4;                     // las rutas ya gastaron 4: quedan 2
  tr = 0;
  CHECK(dojoTrain(hoy, tr));
  CHECK(dojoTrain(hoy, tr));
  CHECK(!dojoTrain(hoy, tr));
}

static bool soloPares(int16_t d) { return d % 2 == 0; }

TEST(lazer, el_quiz_son_5_preguntas_de_regiones_abiertas) {
  for (uint32_t seed = 1; seed < 200; seed++) {
    QuizQ q[QUIZ_ROUNDS];
    CHECK(quizBuild(seed, 1, nullptr, q));
    int16_t vistas[QUIZ_ROUNDS];
    for (int i = 0; i < QUIZ_ROUNDS; i++) {
      CHECK_MSG(q[i].dex >= 1 && q[i].dex <= REGIONS[0].last, "solo Kanto abierta");
      CHECK(q[i].right < 4);
      CHECK_EQ((int)q[i].opt[q[i].right], (int)q[i].dex);
      for (int a = 0; a < 4; a++)
        for (int b = a + 1; b < 4; b++) CHECK(q[i].opt[a] != q[i].opt[b]);
      for (int k = 0; k < i; k++) CHECK(vistas[k] != q[i].dex);
      vistas[i] = q[i].dex;
    }
  }
  QuizQ a[QUIZ_ROUNDS], b[QUIZ_ROUNDS];
  quizBuild(5, 3, nullptr, a);
  quizBuild(5, 3, nullptr, b);
  for (int i = 0; i < QUIZ_ROUNDS; i++) {  // determinista (campo a campo: la struct tiene relleno)
    CHECK_EQ((int)a[i].dex, (int)b[i].dex);
    CHECK_EQ((int)a[i].right, (int)b[i].right);
    for (int k = 0; k < 4; k++) CHECK_EQ((int)a[i].opt[k], (int)b[i].opt[k]);
  }
  CHECK(quizBuild(9, 2, soloPares, a));  // el filtro (miniaturas de la SD) se respeta en todas las opciones
  for (auto &q : a)
    for (int16_t o : q.opt) CHECK(o % 2 == 0);
  CHECK(!quizBuild(9, 0, nullptr, a));
}

TEST(lazer, el_quiz_paga_2_por_acierto_y_3_de_regalo_con_5) {
  CHECK_EQ((int)quizPoints(0), 0);
  CHECK_EQ((int)quizPoints(3), 6);
  CHECK_EQ((int)quizPoints(4), 8);
  CHECK_EQ((int)quizPoints(5), 13);
  CHECK_EQ((int)QUIZ_ROUNDS, 5);
}

TEST(lazer, la_cocina_gasta_fruta_y_pescado_y_no_gasta_si_falta) {
  uint16_t bag[ITEM_COUNT] = {};
  CHECK(!kitchenCan(bag, MEAL_ATK));
  bag[ITEM_FRUIT_STA] = 2;
  CHECK(!kitchenCan(bag, MEAL_ATK));  // sin pescado
  bag[ITEM_FISH] = 1;
  CHECK(kitchenCan(bag, MEAL_ATK));
  CHECK(!kitchenCan(bag, MEAL_DEF));
  CHECK(!kitchenCan(bag, 0));
  CHECK(!kitchenCan(bag, 5));
  Meal fallo = kitchenCook(bag, MEAL_DEF);
  CHECK_EQ((int)fallo.kind, 0);
  CHECK_EQ((int)bag[ITEM_FRUIT_STA], 2);  // no gasto nada
  Meal m = kitchenCook(bag, MEAL_ATK);
  CHECK_EQ((int)m.kind, (int)MEAL_ATK);
  CHECK_EQ((int)m.pct, 10);
  CHECK_EQ((int)bag[ITEM_FRUIT_STA], 0);
  CHECK_EQ((int)bag[ITEM_FISH], 0);
  bag[ITEM_FRUIT_GOLD] = 1;
  bag[ITEM_FISH] = 2;
  m = kitchenCook(bag, MEAL_ALL);
  CHECK_EQ((int)m.kind, (int)MEAL_ALL);
  CHECK_EQ((int)m.pct, 6);
  CHECK_EQ((int)bag[ITEM_FISH], 1);
  CHECK_EQ((int)kitchenFruit(MEAL_SPE), (int)ITEM_FRUIT_VIT);
}

static void duelo(BattleState &s, uint32_t seed) {
  Athlete eq[2][3];
  uint8_t lv[2][3];
  for (int i = 0; i < 3; i++) {
    eq[0][i] = athleteOf(7 + i);   // Squirtle, Wartortle, Blastoise
    eq[1][i] = athleteOf(7 + i);   // parejos: mismas especies, 1 nivel menos el nuestro
    lv[0][i] = 29;
    lv[1][i] = 30;
  }
  battleInit(s, eq, lv, seed);
}

TEST(lazer, la_comida_solo_sube_los_atributos_del_lado_propio) {
  BattleState base, comida;
  duelo(base, 5);
  duelo(comida, 5);
  battleApplyMeal(comida, MEAL_ATK, 10);
  for (int i = 0; i < 3; i++) {
    const BattleMon &a = base.side[0].mon[i], &b = comida.side[0].mon[i];
    CHECK_EQ((int)b.st[0], a.st[0] * 110 / 100);
    CHECK_EQ((int)b.st[2], a.st[2] * 110 / 100);
    CHECK_EQ((int)b.st[1], (int)a.st[1]);
    CHECK_EQ((int)b.st[3], (int)a.st[3]);
    CHECK_EQ((int)b.st[4], (int)a.st[4]);
    CHECK_EQ((int)b.hp, (int)a.hp);
    CHECK_EQ((int)b.maxHp, (int)a.maxHp);
    CHECK(memcmp(&base.side[1].mon[i], &comida.side[1].mon[i], sizeof(BattleMon)) == 0);  // el rival, igual
  }
  CHECK_EQ(comida.rng, base.rng);
  BattleState t;
  duelo(t, 5);
  battleApplyMeal(t, MEAL_ALL, 6);
  CHECK_EQ((int)t.side[0].mon[0].st[4], base.side[0].mon[0].st[4] * 106 / 100);
  duelo(t, 5);
  battleApplyMeal(t, MEAL_SPE, 10);
  CHECK_EQ((int)t.side[0].mon[1].st[4], base.side[0].mon[1].st[4] * 110 / 100);
  CHECK_EQ((int)t.side[0].mon[1].st[0], (int)base.side[0].mon[1].st[0]);
  for (uint8_t k : {0, 5, 9}) {  // fuera de rango o sin porcentaje: nada
    duelo(t, 5);
    battleApplyMeal(t, k, 10);
    CHECK(memcmp(&t.side[0], &base.side[0], sizeof(BattleSide)) == 0);
  }
  duelo(t, 5);
  battleApplyMeal(t, MEAL_ATK, 0);
  CHECK(memcmp(&t.side[0], &base.side[0], sizeof(BattleSide)) == 0);
}

TEST(lazer, la_comida_gana_mas_luchas_que_sin_ella) {
  int sin = 0, con = 0;
  static BattleLog log;
  for (uint32_t seed = 1; seed <= 400; seed++) {
    BattleState a, b;
    duelo(a, seed);
    duelo(b, seed);
    battleApplyMeal(b, MEAL_ALL, 6);
    log.n = 0; log.overflow = false;
    battleRun(a, log);
    log.n = 0; log.overflow = false;
    battleRun(b, log);
    sin += a.winner == 0;
    con += b.winner == 0;
  }
  CHECK_MSG(con > sin, "la comida da ventaja medible");
  printf("  (400 luchas parejas: sin comida %d, con +6%% %d)\n", sin, con);
}

TEST(lazer, la_ruta_en_el_momento_aplica_la_comida_y_la_automatica_no) {
  IdlePet p = {};
  p.energy = 100;
  p.team[0] = athleteOf(7); p.team[1] = athleteOf(1); p.team[2] = athleteOf(4);
  p.levels[0] = p.levels[1] = p.levels[2] = 30;
  static BattleState sa, sb;
  static BattleLog la, lb;
  IdleState s1, s2;
  idleDefaults(s1);
  idleDefaults(s2);
  IdlePet q = p;
  q.mealKind = MEAL_ATK;
  q.mealPct = 10;
  EnergyPool ea = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  EnergyPool eb = ea;
  idleFightRun(s1, p, ea, 0, 20000u * 86400u, 7, sa, la);
  idleFightRun(s2, q, eb, 0, 20000u * 86400u, 7, sb, lb);
  CHECK_EQ((int)sb.side[0].mon[0].st[0], sa.side[0].mon[0].st[0] * 110 / 100);
  CHECK_EQ((int)sb.side[0].mon[0].st[1], (int)sa.side[0].mon[0].st[1]);
}

TEST(lazer, el_safari_sube_la_chance_con_la_suerte) {
  CHECK_EQ((int)safariChancePct(LUCK_NONE), 40);
  CHECK_EQ((int)safariChancePct(LUCK_PLAYED), 55);
  CHECK_EQ((int)safariChancePct(LUCK_WON), 70);
  int n[3] = {};
  for (uint32_t r = 0; r < 1000; r++)
    for (int l = 0; l < 3; l++) n[l] += safariRoll(r, l);
  CHECK_EQ(n[0], 400);
  CHECK_EQ(n[1], 550);
  CHECK_EQ(n[2], 700);
}

TEST(lazer, el_safari_tiene_su_tope_de_2_por_ventana_de_7_dias) {
  uint32_t at[SAFARI_CAP] = {};
  const uint32_t t = DAY0 * 86400u;
  CHECK_EQ((int)safariRecent(at, t), 0);
  safariStamp(at, t);
  CHECK_EQ((int)safariRecent(at, t), 1);
  safariStamp(at, t + 86400);
  CHECK_EQ((int)safariRecent(at, t + 86400), 2);
  CHECK_EQ((int)safariRecent(at, t + 6 * 86400), 2);
  CHECK_EQ((int)safariRecent(at, t + 7 * 86400), 1);  // la primera ya salio de la ventana
  CHECK_EQ((int)safariRecent(at, t + 8 * 86400), 0);
  safariStamp(at, t + 8 * 86400);  // ocupa un hueco vencido
  CHECK_EQ((int)safariRecent(at, t + 8 * 86400), 1);
  CHECK_EQ((int)safariRecent(at, t + 400 * 86400), 0);
  uint32_t futuro[SAFARI_CAP] = {t + 100u * 86400, 0};  // un reloj loco no bloquea para siempre
  CHECK_EQ((int)safariRecent(futuro, t), 0);
  CHECK((int)SAFARI_CAP != (int)TEAM_CAP);  // aparte del tope de los reclutas (3)
}

TEST(lazer, el_safari_elige_una_comun_basica_de_region_abierta_que_no_esta_en_la_granja) {
  uint8_t reg[TEAM_REG_BYTES] = {};
  for (uint8_t unlocked = 1; unlocked <= 4; unlocked++) {
    for (uint32_t day = DAY0; day < DAY0 + 60; day++) {
      uint8_t region = 99;
      int16_t d = safariSpecies(31337, day, unlocked, reg, 25, region);
      CHECK(d >= 1);
      CHECK(region < unlocked);
      CHECK(d >= REGIONS[region].first && d <= REGIONS[region].last);
      CHECK_EQ((int)DEX_TBL[d].rarity, (int)R_COMUN);
      CHECK_EQ((int)teamBaseForm(d), (int)d);
      CHECK(d != 25);
      uint8_t r2;
      CHECK_EQ((int)safariSpecies(31337, day, unlocked, reg, 25, r2), (int)d);  // reiniciar no cambia el encuentro
      CHECK_EQ((int)r2, (int)region);
    }
  }
  // uno por especie: lo que ya esta en la granja no sale
  uint8_t llena[TEAM_REG_BYTES];
  memset(llena, 0xFF, sizeof llena);
  uint8_t region;
  CHECK_EQ((int)safariSpecies(1, DAY0, 3, llena, 25, region), 0);
  CHECK_EQ((int)safariSpecies(1, 0, 3, reg, 25, region), 0);  // sin reloj
  CHECK_EQ((int)safariSpecies(1, DAY0, 0, reg, 25, region), 0);
  for (uint32_t day = DAY0; day < DAY0 + 40; day++) {  // con la mitad de la granja llena, nunca sale una de ella
    uint8_t parcial[TEAM_REG_BYTES] = {};
    for (int d = 1; d <= 151; d += 2) teamFarmMark(parcial, d);
    int16_t d = safariSpecies(8, day, 1, parcial, 25, region);
    if (d) CHECK(!teamFarmHas(parcial, d));
  }
}

// ---- nits de la revision del Lazer ----

TEST(lazer, la_comida_vieja_de_una_copa_no_vale_en_otro_intento) {
  MealCarry carry = {{MEAL_ATK, 10}, 1};  // sobra del intento 1
  uint8_t pk = MEAL_DEF, pp = 10;
  Meal m = mealTake(carry, 2, pk, pp, false);  // lucha nueva: toma la del pet y gasta
  CHECK_EQ((int)m.kind, (int)MEAL_DEF);
  CHECK_EQ((int)pk, 0);
  MealCarry vieja = {{MEAL_ATK, 10}, 1};  // Copa retomada en el intento 2, miembro > 0, sin cocinar nada
  pk = pp = 0;
  m = mealTake(vieja, 2, pk, pp, true);
  CHECK_MSG(m.kind == MEAL_NONE, "una comida de antes no vale en una Copa retomada");
  MealCarry c = {{MEAL_NONE, 0}, 0};  // la de la misma Copa dura las 5 luchas
  pk = MEAL_ALL; pp = 6;
  CHECK_EQ((int)mealTake(c, 3, pk, pp, false).kind, (int)MEAL_ALL);
  pk = pp = 0;
  for (int i = 0; i < 4; i++) CHECK_EQ((int)mealTake(c, 3, pk, pp, true).kind, (int)MEAL_ALL);
  pk = MEAL_ATK; pp = 10;  // cocinar entre dos luchas: vale para la proxima
  CHECK_EQ((int)mealTake(c, 3, pk, pp, true).kind, (int)MEAL_ATK);
  CHECK_EQ((int)pk, 0);
}

static int16_t g_farm[8];
static int g_farmN;
static int16_t farmDexAt(int i) { return g_farm[i]; }

TEST(lazer, el_dojo_resuelve_por_especie_y_no_por_indice_viejo) {
  g_farmN = 3; g_farm[0] = 10; g_farm[1] = 25; g_farm[2] = 40;
  const int16_t elegido = 25;  // la pantalla se abrio con 25 en el indice 1
  CHECK(dojoFarmHas(g_farmN, farmDexAt, elegido));
  g_farmN = 2; g_farm[0] = 10; g_farm[1] = 40;  // la granja cambio con la pantalla abierta
  CHECK_MSG(!dojoFarmHas(g_farmN, farmDexAt, elegido), "ya no esta: no se entrena otro");
  CHECK(dojoFarmHas(g_farmN, farmDexAt, 40));
  CHECK(!dojoFarmHas(g_farmN, farmDexAt, 0));
}
