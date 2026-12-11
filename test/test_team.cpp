#include "framework.h"
#include "../idle_battle.h"
#include <cstdio>
#include <cstring>

// Time inicial e reclutas de la ruta (docs/battle/TEAM.md). Tiempo: epoch local, medianoche.
static const uint32_t T0 = 20000u * 86400u;
static const uint32_t HORA = 3600u;
static const uint32_t DIA = 86400u;

static bool enFazenda(const uint8_t* reg, int16_t dex) { return teamFarmHas(reg, dex); }

// ---------- blob y cola ----------

TEST(team, blob_44_bytes_y_defaults_validos) {
  CHECK_EQ(sizeof(TeamState), 44u);
  CHECK_EQ(sizeof(IdleState), 36u);  // v2 (FASE6-MAPA.md): 24 + la trilla
  TeamState t;
  teamDefaults(t);
  CHECK(teamValid(t));
  CHECK_EQ(t.starterDone, 0);
  CHECK_EQ(t.pendN, 0);
  CHECK_EQ(t.seed, 0u);
  t.pendN = TEAM_PEND_MAX + 1;
  CHECK(!teamValid(t));
  t.pendN = 0;
  t.ver = 0;  // blob de un save sin la etapa
  CHECK(!teamValid(t));
}

TEST(team, rota_nueva_empieza_en_routeLv_3) {
  IdleState s;
  idleDefaults(s);
  CHECK_EQ(s.routeLv, IDLE_ROUTE_START);
  CHECK_EQ(IDLE_ROUTE_START, 3);
  CHECK(idleValid(s));
}

TEST(team, cola_fifo_y_se_pierde_la_mas_vieja_al_llenar) {
  TeamState t;
  teamDefaults(t);
  for (int i = 1; i <= TEAM_PEND_MAX + 2; ++i) teamPush(t, i, (uint8_t)(i + 1), TEAM_KIND_RECRUIT);
  CHECK_EQ(t.pendN, TEAM_PEND_MAX);
  CHECK_EQ(t.pend[0].dex, 3);  // 1 y 2 se perdieron
  CHECK_EQ(t.pend[TEAM_PEND_MAX - 1].dex, TEAM_PEND_MAX + 2);
  teamPop(t);
  CHECK_EQ(t.pendN, TEAM_PEND_MAX - 1);
  CHECK_EQ(t.pend[0].dex, 4);
  for (int i = 0; i < 10; ++i) teamPop(t);
  CHECK_EQ(t.pendN, 0);
  CHECK_EQ(t.pend[0].dex, 0);
}

// ---------- trio inicial ----------

TEST(team, trio_2_distintos_comunes_de_kanto_fuera_de_pet_y_granja) {
  uint8_t reg[TEAM_REG_BYTES] = {};
  teamFarmMark(reg, 25);
  for (uint32_t seed = 1; seed <= 400; ++seed) {
    for (int16_t pet : {7, 1, 25, 150}) {
      int16_t o[2];
      CHECK_EQ(teamStarters(seed, pet, reg, o), 2);
      CHECK(o[0] != o[1]);
      for (int i = 0; i < 2; ++i) {
        CHECK(o[i] >= 1 && o[i] <= 151);
        CHECK_EQ(DEX_TBL[o[i]].rarity, R_COMUN);
        CHECK(o[i] != pet);
        CHECK(!enFazenda(reg, o[i]));
      }
    }
  }
}

TEST(team, trio_es_determinista_y_depende_de_la_semilla) {
  uint8_t reg[TEAM_REG_BYTES] = {};
  int16_t a[2], b[2];
  teamStarters(1234, 7, reg, a);
  teamStarters(1234, 7, reg, b);
  CHECK_EQ(a[0], b[0]);
  CHECK_EQ(a[1], b[1]);
  int distintos = 0;
  for (uint32_t s = 1; s <= 50; ++s) {
    teamStarters(s, 7, reg, b);
    if (b[0] != a[0] || b[1] != a[1]) ++distintos;
  }
  CHECK(distintos > 20);  // cada save sale distinto
}

TEST(team, trio_mismo_bioma_cuando_hay) {
  uint8_t reg[TEAM_REG_BYTES] = {};
  int mismo = 0;
  for (uint32_t s = 1; s <= 200; ++s) {
    int16_t o[2];
    teamStarters(s, 7, reg, o);
    if (DEX_TBL[o[0]].biome == DEX_TBL[o[1]].biome) ++mismo;
  }
  CHECK_EQ(mismo, 200);
}

TEST(team, trio_con_la_granja_casi_llena_da_menos_o_ninguno) {
  uint8_t reg[TEAM_REG_BYTES];
  memset(reg, 0xFF, sizeof(reg));  // todo en la granja
  int16_t o[2];
  CHECK_EQ(teamStarters(9, 7, reg, o), 0);
  CHECK_EQ(o[0], 0);
  // solo un comun libre
  memset(reg, 0xFF, sizeof(reg));
  int16_t libre = 0;
  for (int16_t d = 1; d <= 151 && !libre; ++d)
    if (DEX_TBL[d].rarity == R_COMUN && d != 7) libre = d;
  reg[(libre - 1) >> 3] &= (uint8_t)~(1 << ((libre - 1) & 7));
  CHECK_EQ(teamStarters(9, 7, reg, o), 1);
  CHECK_EQ(o[0], libre);
}

TEST(team, trio_pendiente_solo_con_pet_vivo_y_sd) {
  TeamState t;
  teamDefaults(t);
  CHECK(teamStarterDue(t, true, true));
  CHECK(!teamStarterDue(t, false, true));  // huevo o vacante
  CHECK(!teamStarterDue(t, true, false));  // sin SD
  t.starterDone = 1;
  CHECK(!teamStarterDue(t, true, true));
}

// ---------- forma basica ----------

TEST(team, forma_basica_de_la_linea) {
  CHECK_EQ(teamBaseForm(18), 16);   // Pidgeot -> Pidgey
  CHECK_EQ(teamBaseForm(17), 16);   // Pidgeotto
  CHECK_EQ(teamBaseForm(16), 16);
  CHECK_EQ(teamBaseForm(3), 1);     // Venusaur -> Bulbasaur
  CHECK_EQ(teamBaseForm(26), 172);  // Raichu -> Pichu (via la forma anterior)
  CHECK_EQ(teamBaseForm(150), 0);   // Mewtwo: legendario, no sirve
  CHECK_EQ(teamBaseForm(0), 0);
  CHECK_EQ(teamBaseForm(DEX_COUNT + 1), 0);
}

// ---------- tope y reclutas ----------

static void foesDe(int16_t a, int16_t b, int16_t c, int16_t out[3]) {
  out[0] = a;
  out[1] = b;
  out[2] = c;
}

TEST(team, tope_3_en_ventana_movil_de_7_dias) {
  TeamState t;
  teamDefaults(t);
  uint8_t reg[TEAM_REG_BYTES] = {};
  int16_t f[3];
  // 3 reclutas en los dias 0, 1, 2
  for (int k = 0; k < 3; ++k) {
    foesDe(16 + k * 3, 19 + k * 3, 21, f);  // formas que no estan en la granja
    CHECK(teamRecruitWild(t, T0 + k * DIA, f, true, 7, reg) != 0);
  }
  foesDe(41, 43, 46, f);
  CHECK_EQ(teamRecentCount(t, T0 + 3 * DIA), 3);
  CHECK_EQ(teamRecruitWild(t, T0 + 3 * DIA, f, true, 7, reg), 0);   // cuarto: no
  CHECK_EQ(teamRecruitWild(t, T0 + 6 * DIA + 23 * HORA, f, true, 7, reg), 0);  // aun en la ventana del 1o
  CHECK(teamRecruitWild(t, T0 + 7 * DIA, f, true, 7, reg) != 0);  // el 1o salio de la ventana
}

TEST(team, reloj_atras_cuenta_y_futuro_absurdo_no) {
  TeamState t;
  teamDefaults(t);
  t.recAt[0] = T0 + 2 * DIA;  // un poco en el futuro (reloj que volvio atras): cuenta
  CHECK_EQ(teamRecentCount(t, T0), 1);
  t.recAt[1] = T0 + 400 * DIA;  // RTC loco: no cuenta
  CHECK_EQ(teamRecentCount(t, T0), 1);
  t.recAt[2] = T0 - 8 * DIA;  // ya salio
  CHECK_EQ(teamRecentCount(t, T0), 1);
}

TEST(team, sin_sd_no_recluta_y_no_gasta_cupo) {
  TeamState t;
  teamDefaults(t);
  uint8_t reg[TEAM_REG_BYTES] = {};
  int16_t f[3];
  foesDe(16, 19, 21, f);
  CHECK_EQ(teamRecruitWild(t, T0, f, false, 7, reg), 0);
  CHECK_EQ(t.recAt[0], 0u);
}

TEST(team, repetido_o_pet_no_cuenta_y_no_gasta_cupo) {
  TeamState t;
  teamDefaults(t);
  uint8_t reg[TEAM_REG_BYTES] = {};
  teamFarmMark(reg, 16);
  teamFarmMark(reg, 19);
  int16_t f[3];
  foesDe(18, 20, 17, f);  // Pidgeot, Raticate, Pidgeotto: bases 16, 19, 16
  CHECK_EQ(teamRecruitWild(t, T0, f, true, 7, reg), 0);
  CHECK_EQ(t.recAt[0], 0u);
  foesDe(18, 20, 7, f);  // el rival es de la especie del pet (Squirtle) y las otras dos ya estan
  CHECK_EQ(teamRecruitWild(t, T0, f, true, 7, reg), 0);
}

TEST(team, recluta_entra_en_forma_basica_y_marca_la_granja) {
  TeamState t;
  teamDefaults(t);
  uint8_t reg[TEAM_REG_BYTES] = {};
  int16_t f[3];
  foesDe(18, 18, 18, f);  // los tres Pidgeot: un solo candidato (Pidgey), sin sorteo de probabilidad
  CHECK_EQ(teamRecruitWild(t, T0, f, true, 7, reg), 16);
  CHECK(enFazenda(reg, 16));
  CHECK_EQ(t.recAt[0], T0);
}

TEST(team, entra_el_mas_fuerte_de_los_tres_y_si_no_sirve_el_siguiente) {
  int16_t f[3];
  foesDe(10, 149, 13, f);  // Caterpie, Dragonite, Weedle: gana Dragonite (forma basica Dratini = 147)
  uint8_t order[3];
  trailStrongestOrder(f, order);
  CHECK_EQ(order[0], 1);
  CHECK(trailStrength(149) > trailStrength(10));
  TeamState t;
  teamDefaults(t);
  uint8_t reg[TEAM_REG_BYTES] = {};
  CHECK_EQ(teamRecruitWild(t, T0, f, true, 7, reg), teamBaseForm(149));
  // ya en la granja: entra el siguiente mas fuerte de los otros dos
  TeamState u;
  teamDefaults(u);
  const int16_t sig = teamBaseForm(f[order[1]]);
  const int16_t r2 = teamRecruitWild(u, T0, f, true, 7, reg);  // reg ya tiene Dratini
  CHECK_EQ(r2, sig);
  CHECK(r2 != teamBaseForm(149));
  // empate de fuerza: el de menor indice
  foesDe(19, 19, 19, f);
  trailStrongestOrder(f, order);
  CHECK(order[0] == 0 && order[1] == 1 && order[2] == 2);
}

// ---------- ficha del recluta ----------

TEST(team, ficha_del_recluta_tiene_el_nivel_pedido) {
  for (int16_t dex : {16, 1, 172, 133, 129}) {
    for (uint16_t lv : {1, 2, 5, 12, 30, 60, 100}) {
      PetRec r;
      teamMakeRec(r, dex, lv, 77, T0);
      CHECK_EQ(r.ver, PET_REC_VER);
      CHECK_EQ(r.speciesId, dex);
      CHECK_EQ(r.evoCount, 0);
      CHECK_EQ(r.farmEpoch, T0);
      CHECK(r.geneAtk >= 90 && r.geneAtk <= 110);
      CHECK(r.geneDef >= 90 && r.geneDef <= 110);
      CHECK(r.geneSpe >= 90 && r.geneSpe <= 110);
      CHECK(r.nature < NAT_COUNT);
      const uint16_t got = levelOf(dex, 0, farmAge(r.ageMinutes, r.farmEpoch, T0));
      if (ageForLevel(dex, 0, lv) != UINT32_MAX) CHECK_EQ(got, lv);
      else CHECK(got < lv);  // nivel que no llega en 60 dias: el tope
    }
  }
}

// ---------- nivel del rival de la ruta ----------

static IdlePet equipo(uint16_t l0, uint16_t l1, uint16_t l2, bool tres = true) {
  IdlePet p = {};
  p.eligible = true;
  p.energy = 100;
  p.team[0] = athleteOf(7);
  p.levels[0] = l0;
  if (tres) {
    p.team[1] = athleteOf(1);
    p.team[2] = athleteOf(4);
    p.levels[1] = l1;
    p.levels[2] = l2;
  }
  return p;
}

TEST(team, nivel_del_rival_es_la_media_del_equipo_mas_routeLv_menos_3) {
  IdleState s;
  idleDefaults(s);
  CHECK_EQ(idleFoeLevel(equipo(2, 2, 2), s), 2);       // routeLv 3: rival = media
  CHECK_EQ(idleFoeLevel(equipo(10, 20, 30), s), 20);
  CHECK_EQ(idleFoeLevel(equipo(10, 11, 11), s), 11);   // 32/3 = 10,67 -> 11
  CHECK_EQ(idleTeamLevel(equipo(7, 0, 0, false)), 7);  // vagas vazias nao entram na media
  s.routeLv = 6;
  CHECK_EQ(idleFoeLevel(equipo(10, 10, 10), s), 14);  // degrau = 1 + 10/10 = 2 niveis; +3 degraus = +6, tope +4
  s.routeLv = 0;
  CHECK_EQ(idleFoeLevel(equipo(10, 10, 10), s), 4);   // -3 degraus = -6
  CHECK_EQ(idleFoeLevel(equipo(2, 2, 2), s), 1);       // piso 1
  s.routeLv = IDLE_ROUTE_MAX;
  CHECK_EQ(idleFoeLevel(equipo(95, 95, 95), s), 100);  // teto 100
}

TEST(team, ginasio_sem_nivel_novo_segue_igual) {
  Athlete a[3] = {athleteOf(7), athleteOf(1), athleteOf(4)};
  const uint16_t lv[3] = {20, 20, 20};
  const uint8_t bond[3] = {0, 0, 0};
  const int16_t foes[3] = {19, 21, 41};
  static BattleState x, y;
  battleGymInit(x, a, lv, bond, foes, 5, 99);
  battleGymInit(y, a, lv, bond, foes, 5, 99, battleFoeLevel(5));
  CHECK_EQ(memcmp(&x, &y, sizeof x), 0);
  battleGymInit(y, a, lv, bond, foes, 5, 99, 3);
  CHECK(memcmp(&x, &y, sizeof x) != 0);
}

// ---------- integracion luta + recruta ----------

static uint16_t teamRodarOnline(IdleState &s, IdlePet &p, EnergyPool &en, uint32_t ate, uint32_t *pts = nullptr) {
  uint16_t n = 0;
  while (s.region < REGION_COUNT && s.nextAt && s.nextAt <= ate)
    n += idleAdvance(s, p, en, s.nextAt, pts);
  return n;
}

TEST(team, idleFight_recruta_con_estado_y_sin_estado) {
  // sin tstate: igual que antes, nunca recluta
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, T0);
  IdlePet p = equipo(30, 30, 30);
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  teamRodarOnline(s, p, en, T0 + 7 * DIA);
  CHECK_EQ(p.nRec, 0);

  // con tstate y SD: recluta, cada nuevo no esta en la granja, <= 3, sale en rec[]
  TeamState t;
  teamDefaults(t);
  IdleState s2;
  idleDefaults(s2);
  idleEnable(s2, 0, T0);
  IdlePet q = equipo(30, 30, 30);
  EnergyPool en2 = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  q.tstate = &t;
  q.farmOk = true;
  q.petDex = 7;
  uint16_t total = 0;
  for (int d = 0; d < 28; ++d) {
    teamRodarOnline(s2, q, en2, T0 + (d + 1) * DIA);
    total += q.nRec;
    for (int i = 0; i < q.nRec; ++i) {
      CHECK(q.rec[i].dex >= 1);
      CHECK_EQ(q.rec[i].kind, TEAM_KIND_RECRUIT);
      CHECK_EQ(teamBaseForm(q.rec[i].dex), q.rec[i].dex);
    }
    q.nRec = 0;
  }
  CHECK(total >= 1);
  CHECK_EQ(q.nRec, 0);
}

// ---------- simulaciones (calibracion) ----------

struct SimRes {
  double mediaSemana;
  int maxJanela;
  int total;
  double vitoria;
};

// semanas de 12 lutas/dia con o equipo en nivel lv (fixo); fazenda vazia no inicio
static SimRes simRecrutas(uint16_t lv, uint8_t region, int semanas, uint32_t semente) {
  TeamState t;
  teamDefaults(t);
  IdleState s;
  idleDefaults(s);
  idleEnable(s, region, T0 + semente * 7 * DIA);
  const uint32_t base = T0 + semente * 7 * DIA;
  IdlePet p = equipo(lv, lv, lv);
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  p.tstate = &t;
  p.farmOk = true;
  p.petDex = 7;
  std::vector<uint32_t> quando;
  uint32_t lutas = 0, vit = 0;
  for (int d = 0; d < semanas * 7; ++d) {
    const uint32_t antesV = s.repWins;
    const uint16_t n = teamRodarOnline(s, p, en, base + (d + 1) * DIA);
    lutas += n;
    vit += (uint8_t)(s.repWins - antesV);
    for (int i = 0; i < p.nRec; ++i) quando.push_back(base + d * DIA);
    p.nRec = 0;
    idleReportClear(s);
    s.foughtToday = 0;
  }
  SimRes r = {};
  r.total = (int)quando.size();
  r.mediaSemana = (double)quando.size() / semanas;
  for (size_t i = 0; i < quando.size(); ++i) {  // maior numero em qualquer janela de 7 dias
    int c = 0;
    for (size_t j = i; j < quando.size() && quando[j] < quando[i] + 7 * DIA; ++j) ++c;
    if (c > r.maxJanela) r.maxJanela = c;
  }
  r.vitoria = lutas ? 100.0 * vit / lutas : 0;
  return r;
}

TEST(team, simulacao_4_semanas_media_e_teto) {
  double soma = 0;
  int n = 0, pior = 0;
  double minM = 99, maxM = 0;
  for (uint16_t lv : {5, 30}) {
    for (uint32_t sem = 1; sem <= 20; ++sem) {
      const SimRes r = simRecrutas(lv, 0, 4, sem);
      soma += r.mediaSemana;
      ++n;
      if (r.mediaSemana < minM) minM = r.mediaSemana;
      if (r.mediaSemana > maxM) maxM = r.mediaSemana;
      if (r.maxJanela > pior) pior = r.maxJanela;
      CHECK(r.maxJanela <= TEAM_CAP);
    }
    printf("  recrutas 4 semanas (Kanto, equipe nv %u, 20 saves): vit. %.1f%%\n", (unsigned)lv,
           simRecrutas(lv, 0, 4, 1).vitoria);
  }
  const double media = soma / n;
  printf("  recrutas: media %.2f/semana (min %.2f, max %.2f por save), maior janela de 7 dias: %d\n",
         media, minM, maxM, pior);
  CHECK(media >= 1.5 && media <= 3.0);
  CHECK(pior <= 3);
}

TEST(team, simulacao_rota_7_dias_equipe_nivel_2_e_30) {
  for (uint16_t lv : {2, 30}) {
    double vit = 0;
    for (uint8_t region : {0, 1, 2}) {
      IdleState s;
      idleDefaults(s);
      idleEnable(s, region, T0);
      s.nextAt = T0;
      IdlePet p = equipo(lv, lv, lv);
      EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
      uint32_t pts = 0;
      const uint16_t lutas = teamRodarOnline(s, p, en, T0 + 7 * DIA - 1, &pts);
      const double taxa = lutas ? 100.0 * s.repWins / lutas : 0.0;
      printf("  rota 7 dias (regiao %u, equipe nv %u): %u lutas, %u vitorias (%.1f%%), routeLv %u, %.1f pts/dia\n",
             (unsigned)region, (unsigned)lv, (unsigned)lutas, (unsigned)s.repWins, taxa,
             (unsigned)s.routeLv, pts / 7.0);
      if (region == 0) vit = taxa;
      CHECK_EQ(lutas, 84);
    }
    CHECK(vit >= 30.0 && vit <= 95.0);
  }
}

TEST(team, anotar_recluta_ocupa_primero_la_entrada_que_ya_no_cuenta) {
  TeamState t;
  teamDefaults(t);
  t.recAt[0] = T0 + 400 * DIA;  // futuro absurdo: nunca seria la mas antigua
  t.recAt[1] = T0 - 1 * DIA;
  t.recAt[2] = T0 - 2 * DIA;
  CHECK_EQ(teamRecentCount(t, T0), 2);
  teamStampRecruit(t, T0);
  CHECK_EQ(t.recAt[0], T0);  // la absurda se reemplaza, las 2 validas siguen
  CHECK_EQ(teamRecentCount(t, T0), 3);
  // 3 validas: no cabe un cuarto (el tope lo impide antes), pero anotar no rompe nada
  CHECK_EQ(teamRecentCount(t, T0 + 1), 3);
}

// el equipo es el pet + los 2 mas fuertes de la granja; los reclutas entran en el nivel del rival.
// Mide si el nivel se infla en 8 semanas (D3 de la revision).
TEST(team, simulacion_inflacion_de_nivel_8_semanas) {
  TeamState t;
  teamDefaults(t);
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, T0);
  IdlePet p = equipo(5, 5, 5);
  EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  p.tstate = &t;
  p.farmOk = true;
  p.petDex = 7;
  std::vector<uint16_t> granja;
  unsigned maxRota = 0, maxRec = 0;
  for (int d = 0; d < 56; ++d) {
    teamRodarOnline(s, p, en, T0 + (d + 1) * DIA);
    for (int i = 0; i < p.nRec; ++i) {
      granja.push_back(p.rec[i].level);
      if (p.rec[i].level > maxRec) maxRec = p.rec[i].level;
    }
    p.nRec = 0;
    idleReportClear(s);
    uint16_t a = 0, b = 0;  // os 2 maiores
    for (uint16_t l : granja) {
      if (l > a) {
        b = a;
        a = l;
      } else if (l > b) b = l;
    }
    p.levels[1] = a ? a : 5;
    p.levels[2] = b ? b : 5;
    if (s.routeLv > maxRota) maxRota = s.routeLv;
  }
  printf("  8 semanas: %u recrutas, nivel max de recruta %u, equipe final %u/%u/%u, routeLv max %u\n",
         (unsigned)granja.size(), maxRec, 5u, (unsigned)p.levels[1], (unsigned)p.levels[2], maxRota);
  CHECK(maxRec <= 100);
}

// tabla de victorias de la ruta en 7 dias: nivel del equipo x region (equipo de 3, sin entrenar)
TEST(team, tabla_victorias_ruta_7_dias) {
  constexpr uint32_t seeds = 192;  // Reduce la variacion del escenario inicial de Johto cerca del 56 %.
  printf("  %% victorias en 7 dias (media de %u semillas): region 0 / 1 / 2\n", (unsigned)seeds);
  for (int evo = 0; evo < 2; ++evo)
  for (uint16_t lv : {2, 30, 60}) {
    double r[3] = {};
    const double minWin = !evo && lv == 2 ? 56.0 : 70.0;  // margem da Rota para iniciantes no Nv2
    for (uint8_t region = 0; region < 3; ++region) {
      uint32_t lutas = 0, vit = 0;
      for (uint32_t k = 0; k < seeds; ++k) {
        IdleState s;
        idleDefaults(s);
        const uint32_t base = T0 + k * 9 * DIA;
        idleEnable(s, region, base);
        s.nextAt = base;
        IdlePet p = equipo(lv, lv, lv);
        if (evo) {  // formas finais: Blastoise, Venusaur, Charizard
          p.team[0] = athleteOf(9);
          p.team[1] = athleteOf(3);
          p.team[2] = athleteOf(6);
        }
        const BMoveId saved[4] = {};
        EnergyPool en = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
        for (uint32_t day = 1; day <= 7; ++day) {
          for (int i = 0; i < 3; ++i) athleteApplyMoves(p.team[i], p.levels[i], saved);
          lutas += teamRodarOnline(s, p, en, base + day * DIA);
        }
        vit += s.repWins;
      }
      r[region] = 100.0 * vit / lutas;
      CHECK_RANGE(r[region], minWin, 93.0);
    }
    printf("  nv %2u: %5.1f%% / %5.1f%% / %5.1f%%\n", (unsigned)lv, r[0], r[1], r[2]);
  }
}

TEST(team, rivais_da_rota_sao_comuns_e_o_treino_segue_o_equipo) {
  IdlePet p = equipo(20, 20, 20);
  CHECK_EQ(idleFoeTraining(p), 0);
  for (int i = 0; i < 3; ++i) p.team[i].trAtk = p.team[i].trDef = p.team[i].trSpe = (uint8_t)(10 * (i + 1));
  CHECK_EQ(idleFoeTraining(p), 20);       // media de 10, 20 e 30
  CHECK_EQ(idleFoeTraining(equipo(5, 0, 0, false)), 0);  // vagas vazias nao contam
  // o degrau de routeLv e o tope pesam mais com niveis altos
  IdleState s;
  idleDefaults(s);
  s.routeLv = IDLE_ROUTE_MAX;
  CHECK_EQ(idleFoeLevel(equipo(2, 2, 2), s), 2 + 2 * 1);       // tope = 2 degraus de 1
  CHECK_EQ(idleFoeLevel(equipo(60, 60, 60), s), 60 + 2 * 7);   // tope = 2 degraus de 7
  s.routeLv = 0;
  CHECK_EQ(idleFoeLevel(equipo(60, 60, 60), s), 60 - 3 * 7);
}

TEST(team, surto_teamMakeSpecial_genes_100_a_110_e_shiny) {
  int shinies = 0;
  const int N = 1600;
  for (int i = 0; i < N; ++i) {
    PetRec r;
    teamMakeRec(r, 131, 10, (uint32_t)(1000 + i), T0);
    teamMakeSpecial(r, (uint32_t)(50000 + i * 7));
    CHECK_RANGE(r.geneAtk, 100, 110);
    CHECK_RANGE(r.geneDef, 100, 110);
    CHECK_RANGE(r.geneSpe, 100, 110);
    CHECK_RANGE(r.geneHp, 100, 110);
    CHECK_RANGE(r.geneSpA, 100, 110);
    CHECK_RANGE(r.geneSpD, 100, 110);
    if (r.shiny) ++shinies;
  }
  // 1/16 de 1600 = 100
  CHECK_RANGE(shinies, 65, 140);
}
