#include "framework.h"
#include "../idle_battle.h"
#include <cstdio>
#include <cstring>

// Lutas idle em rotas (docs/battle/IDLE.md; 10.C, docs/battle/fase10/F10-C-ENERGIA.md).
// Tempo: epoch local, meia-noite.
static const uint32_t T0 = 20000u * 86400u;
static const uint32_t HORA = 3600u;
static const uint32_t DIA = 86400u;
static const uint32_t DAY0 = T0 / 86400u;

// pet com 3 atletas (Squirtle, Bulbasaur, Charmander) no nivel 30
static IdlePet petIdle(bool eligible) {
  IdlePet p = {};
  p.eligible = eligible;
  p.energy = 100;
  p.team[0] = athleteOf(7);
  p.team[1] = athleteOf(1);
  p.team[2] = athleteOf(4);
  p.levels[0] = p.levels[1] = p.levels[2] = 30;
  p.bonds[0] = p.bonds[1] = p.bonds[2] = 0;
  return p;
}

static EnergyPool reservaCheia() {
  return energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
}

// rota 0 ligada; a proxima luta cai em nextAt
static IdleState rotaLigada(uint32_t nextAt) {
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, T0);
  s.nextAt = nextAt;
  return s;
}

// Simula a placa ligada avancando de horario em horario (cadencia normal de 2 h) ate `ate`
static uint16_t rodarLigada(IdleState &s, IdlePet &p, EnergyPool &en, uint32_t ate, uint32_t *pontos = nullptr) {
  uint16_t n = 0;
  while (s.region < REGION_COUNT && s.nextAt && s.nextAt <= ate) {
    n += idleAdvance(s, p, en, s.nextAt, pontos);
  }
  return n;
}

static int treinoTotal(const IdlePet &p) {
  return p.team[0].trAtk + p.team[0].trDef + p.team[0].trSpe;
}

static bool mesmosBytes(const IdleState &a, const IdleState &b) {
  return memcmp(&a, &b, sizeof a) == 0;
}

TEST(idle, ligada_24h_de_tres_fases_da_12_lutas_sem_gastar_energia_do_pet) {
  const uint32_t fases[] = {0, 15 * HORA, 23 * HORA};
  for (uint32_t fase : fases) {
    const uint32_t inicio = T0 + fase;
    const uint32_t agora = inicio + 24 * HORA - 1;

    IdleState s = rotaLigada(inicio);
    IdlePet p = petIdle(true);
    EnergyPool en = reservaCheia();
    const int antes = treinoTotal(p);
    uint32_t pontos = 0;
    CHECK_EQ(rodarLigada(s, p, en, agora, &pontos), 12);
    CHECK_EQ(s.repFights, 12);
    CHECK_EQ(p.energy, 100);  // pet.energy intacta: debito sai da reserva de Rotas
    CHECK(s.trainToday <= IDLE_TRAIN_MAX_DAY);
    CHECK(treinoTotal(p) - antes <= 12);
    CHECK(s.nextAt > agora);

    // treino por dia local: uma luta por vez, contando o que cada dia ganhou
    IdleState s2 = rotaLigada(inicio);
    IdlePet p2 = petIdle(true);
    EnergyPool en2 = reservaCheia();
    int porDia[3] = {0, 0, 0};
    while (s2.nextAt <= agora) {
      const int b = treinoTotal(p2);
      idleAdvance(s2, p2, en2, s2.nextAt, nullptr);
      const uint32_t idx = s2.day - DAY0;
      CHECK(idx < 3);
      if (idx < 3) porDia[idx] += treinoTotal(p2) - b;
    }
    CHECK(porDia[0] <= IDLE_TRAIN_MAX_DAY);
    CHECK(porDia[1] <= IDLE_TRAIN_MAX_DAY);
    CHECK(porDia[2] == 0);
    CHECK(porDia[0] + porDia[1] <= 2 * IDLE_TRAIN_MAX_DAY);
  }
}

TEST(idle, reserva_cheia_permite_10_lutas_e_a_11a_bloqueia_sem_gasto) {
  IdleState s = rotaLigada(T0);
  IdlePet p = petIdle(true);
  EnergyPool en = reservaCheia();
  for (int i = 0; i < 10; ++i) {
    const IdleFight f = idleFight(s, p, en, T0);
    CHECK(f.fought);
    CHECK_EQ(en.cur, (uint8_t)(ENERGY_ROUTES_CAP - (i + 1) * ENERGY_ROUTE_FIGHT_COST));
  }
  CHECK_EQ(en.cur, 0);
  CHECK_EQ(p.energy, 100);  // pet.energy nao foi tocada
  const IdleState antes = s;
  const IdleFight f11 = idleFight(s, p, en, T0);
  CHECK(!f11.fought);
  CHECK_EQ(en.cur, 0);
  CHECK(mesmosBytes(s, antes));
}

TEST(idle, ligado_sem_energia_pula_o_horario_sem_desconto_nem_fila) {
  IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
  IdlePet p = petIdle(true);
  EnergyPool en = energyPoolInit(1, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, s.nextAt);
  const uint32_t antes = s.nextAt;
  // um horario vencido: agora == nextAt, saldo 1 < custo 2
  CHECK_EQ(idleAdvance(s, p, en, antes, nullptr), 0);
  CHECK_EQ(en.cur, 1);
  CHECK_EQ(p.energy, 100);
  CHECK_EQ(s.nextAt, antes + IDLE_INTERVAL_S);
  CHECK_EQ(s.repFights, 0);
}

TEST(idle, inelegivel_nao_luta_nem_acumula_nem_debita) {
  IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
  IdlePet p = petIdle(false);
  EnergyPool en = reservaCheia();
  const uint32_t agora = s.nextAt + 24 * HORA - 1;
  CHECK_EQ(rodarLigada(s, p, en, agora, nullptr), 0);
  CHECK_EQ(s.repFights, 0);
  CHECK(s.nextAt > agora);
  CHECK_EQ(en.cur, ENERGY_ROUTES_CAP);
  CHECK_EQ(p.energy, 100);
}

TEST(idle, virada_do_dia_zera_contadores_so_quando_o_dia_avanca) {
  // dia D: os 12 horarios (00h..22h) enchem o limite de lutas do dia (ligada)
  IdleState s = rotaLigada(T0);
  IdlePet p = petIdle(true);
  EnergyPool en = reservaCheia();
  CHECK_EQ(rodarLigada(s, p, en, T0 + 23 * HORA, nullptr), 12);
  CHECK_EQ(s.foughtToday, 12);
  CHECK_EQ(s.day, DAY0);

  // dia D+1: o horario das 00h zera os contadores antes de lutar
  CHECK_EQ(idleAdvance(s, p, en, T0 + DIA, nullptr), 1);
  CHECK_EQ(s.foughtToday, 1);
  CHECK_EQ(s.day, DAY0 + 1);
  CHECK(s.trainToday <= 1);

  // relogio voltou: s.day ja esta no dia seguinte ao horario; os contadores NAO zeram
  IdleState r = rotaLigada(T0);
  r.day = DAY0 + 1;
  r.foughtToday = 3;
  r.trainToday = 4;
  IdlePet q = petIdle(true);
  EnergyPool en2 = reservaCheia();
  CHECK_EQ(idleAdvance(r, q, en2, T0, nullptr), 1);
  CHECK_EQ(r.foughtToday, 4);
  CHECK(r.trainToday >= 4 && r.trainToday <= 5);
  CHECK_EQ(r.day, DAY0 + 1);
}

TEST(idle, offline_48h_e_7_dias_zero_lutas_retroativas_e_reserva_cheia) {
  for (uint32_t span : {48u * HORA, 7u * DIA}) {
    const uint32_t agora = T0 + span;
    IdleState s = rotaLigada(T0);
    IdlePet p = petIdle(true);
    EnergyState es;
    energyDefaults(es);
    es.routes = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
    es.lazer = energyPoolInit(0, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);

    // boot/retorno: recarrega reserva offline, descarta horarios vencidos sem lutar
    energyTickAll(es, agora);
    CHECK(idleDiscardOverdue(s, agora));
    CHECK_EQ(es.routes.cur, ENERGY_ROUTES_CAP);
    CHECK_EQ(es.lazer.cur, ENERGY_LAZER_CAP);
    CHECK_EQ(s.repFights, 0);
    CHECK_EQ(s.region, 0);  // automatico permanece ligado
    CHECK(s.nextAt > agora);
    CHECK(s.nextAt <= agora + IDLE_INTERVAL_S);

    // mesmo chamando idleAdvance direto com um salto longo: zero lutas retroativas
    IdleState s2 = rotaLigada(T0);
    EnergyPool en2 = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
    uint32_t pts = 0;
    CHECK_EQ(idleAdvance(s2, p, en2, agora, &pts), 0);
    CHECK_EQ(pts, 0u);
    CHECK_EQ(s2.repFights, 0);
    CHECK_EQ(en2.cur, ENERGY_ROUTES_CAP);
    CHECK(s2.nextAt > agora);
    CHECK(s2.nextAt <= agora + IDLE_INTERVAL_S);
  }
}

TEST(idle, rota_desligada_ou_sem_agenda_ou_sem_relogio_nao_muda_nada) {
  const uint32_t agora = T0 + DIA;
  IdlePet p = petIdle(true);
  EnergyPool en = reservaCheia();

  // rota desligada (idleDisable zera a agenda)
  IdleState a = rotaLigada(T0 + IDLE_INTERVAL_S);
  idleDisable(a);
  IdleState antesA;
  memcpy(&antesA, &a, sizeof a);
  uint32_t ptsA = 0;
  CHECK_EQ(idleAdvance(a, p, en, agora, &ptsA), 0);
  CHECK(mesmosBytes(a, antesA));
  CHECK_EQ(ptsA, 0u);

  // rota ligada, mas sem agenda (nextAt == 0)
  IdleState b = rotaLigada(T0);
  b.nextAt = 0;
  IdleState antesB;
  memcpy(&antesB, &b, sizeof b);
  CHECK_EQ(idleAdvance(b, p, en, agora, nullptr), 0);
  CHECK(mesmosBytes(b, antesB));

  // rota ligada e agendada, mas sem relogio (now == 0)
  IdleState c = rotaLigada(T0);
  IdleState antesC;
  memcpy(&antesC, &c, sizeof c);
  CHECK_EQ(idleAdvance(c, p, en, 0, nullptr), 0);
  CHECK(mesmosBytes(c, antesC));
}

TEST(idle, relogio_para_tras_nao_luta_e_puxa_a_agenda) {
  const uint32_t agora = T0 + DIA;
  IdleState s = rotaLigada(T0);
  s.nextAt = agora + 5 * DIA;
  IdlePet p = petIdle(true);
  EnergyPool en = reservaCheia();
  CHECK_EQ(idleAdvance(s, p, en, agora, nullptr), 0);
  CHECK(s.nextAt <= agora + IDLE_INTERVAL_S);
  CHECK_EQ(s.repFights, 0);
}

TEST(idle, skip_jump_descarta_atraso_grande_sem_luta) {
  const uint32_t agora = T0 + 5 * DIA;

  IdleState s = rotaLigada(T0);
  s.repFights = 5;
  s.nextAt = agora - 3 * IDLE_INTERVAL_S;
  CHECK(idleSkipJump(s, agora));
  CHECK(s.nextAt > agora);
  CHECK_EQ(s.repFights, 5);

  IdleState q = rotaLigada(T0);
  q.nextAt = agora - 100;
  const uint32_t antes = q.nextAt;
  CHECK(!idleSkipJump(q, agora));
  CHECK_EQ(q.nextAt, antes);
}

TEST(idle, valid_reprova_versao_regiao_rota_e_rotacao_fora_de_faixa) {
  IdleState s;
  idleDefaults(s);
  CHECK(idleValid(s));

  IdleState ver = s;
  ver.ver = 1;  // o formato antigo so entra pela migracao (idleMigrateV1)
  CHECK(!idleValid(ver));
  ver.ver = IDLE_VER + 1;
  CHECK(!idleValid(ver));

  IdleState reg = s;
  reg.region = REGION_COUNT;
  CHECK(!idleValid(reg));

  IdleState rota = s;
  rota.routeLv = IDLE_ROUTE_MAX + 1;
  CHECK(!idleValid(rota));

  IdleState rot = s;
  rot.trainRot = 3;
  CHECK(!idleValid(rot));
}

TEST(idle, saturacao_30_dias_ligada_sem_fechar_relatorio) {
  IdleState s = rotaLigada(T0);
  IdlePet p = petIdle(true);
  EnergyPool en = reservaCheia();
  uint32_t pontos = 0;
  rodarLigada(s, p, en, T0 + 30 * DIA, &pontos);
  CHECK_EQ(s.repFights, 255);
  CHECK(s.repWins <= 255);
}

TEST(idle, vagas_vazias_rodam_lutas_sem_travar) {
  // as duas vagas do time com dex 0: so o pet
  {
    IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
    IdlePet p = petIdle(true);
    EnergyPool en = reservaCheia();
    p.team[1] = athleteOf(0);
    p.team[2] = athleteOf(0);
    const uint32_t agora = s.nextAt + 24 * HORA - 1;
    rodarLigada(s, p, en, agora, nullptr);
    CHECK(s.repFights > 0);
  }
  // so a ultima vaga vazia
  {
    IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
    IdlePet p = petIdle(true);
    EnergyPool en = reservaCheia();
    p.team[2] = athleteOf(0);
    const uint32_t agora = s.nextAt + 24 * HORA - 1;
    rodarLigada(s, p, en, agora, nullptr);
    CHECK(s.repFights > 0);
  }
}

TEST(idle, mesmo_estado_e_mesmo_now_dao_o_mesmo_resultado) {
  IdleState a = rotaLigada(T0);
  IdleState b = rotaLigada(T0);
  IdlePet pa = petIdle(true);
  IdlePet pb = petIdle(true);
  EnergyPool ea = reservaCheia();
  EnergyPool eb = reservaCheia();
  const uint32_t agora = T0 + 3 * DIA;
  uint32_t ptsA = 0, ptsB = 0;
  const uint16_t fa = rodarLigada(a, pa, ea, agora, &ptsA);
  const uint16_t fb = rodarLigada(b, pb, eb, agora, &ptsB);
  CHECK(fa > 0);
  CHECK_EQ(fa, fb);
  CHECK_EQ(ptsA, ptsB);
  CHECK(mesmosBytes(a, b));
  CHECK_EQ(pa.team[0].trAtk, pb.team[0].trAtk);
  CHECK_EQ(pa.team[0].trDef, pb.team[0].trDef);
  CHECK_EQ(pa.team[0].trSpe, pb.team[0].trSpe);
  CHECK_EQ(ea.cur, eb.cur);
  CHECK_EQ(pa.energy, pb.energy);
}

TEST(idle, route_level_sobe_com_6_vitorias_e_desce_com_1_derrota) {
  // time forte: Mewtwo x3 no nivel 100
  IdlePet forte = {};
  forte.eligible = true;
  forte.energy = 100;
  for (int i = 0; i < 3; ++i) {
    forte.team[i] = athleteOf(150);
    forte.team[i].trAtk = forte.team[i].trDef = forte.team[i].trSpe = 100;  // o rival nasce no mesmo nivel
    forte.team[i].geneAtk = forte.team[i].geneDef = forte.team[i].geneSpe = 110;
    forte.levels[i] = 100;
    forte.bonds[i] = 0;
    const BMoveId saved[4] = {};
    athleteApplyMoves(forte.team[i], forte.levels[i], saved);
  }

  // sobe: IDLE_WINS_UP vitorias seguidas (6 desde a trilha, FASE6-MAPA.md)
  IdleState s = rotaLigada(T0);
  EnergyPool en = reservaCheia();
  for (int k = 0; k < (int)IDLE_WINS_UP; ++k) {
    en.cur = ENERGY_ROUTES_CAP;
    const IdleFight f = idleFight(s, forte, en, T0 + k * HORA);
    CHECK(f.fought);
    CHECK(f.won);
  }
  CHECK_EQ(s.routeLv, IDLE_ROUTE_START + 1);
  CHECK_EQ(s.streak, 0);

  // troca de sinal: uma derrota (streak -1) e depois uma vitoria recomeca em +1
  s.streak = -1;
  en.cur = ENERGY_ROUTES_CAP;
  CHECK(idleFight(s, forte, en, T0 + 10 * HORA).won);
  CHECK_EQ(s.streak, 1);

  // no teto: IDLE_WINS_UP vitorias nao passam de IDLE_ROUTE_MAX
  IdleState teto = rotaLigada(T0);
  teto.routeLv = IDLE_ROUTE_MAX;
  for (int k = 0; k < (int)IDLE_WINS_UP; ++k) {
    en.cur = ENERGY_ROUTES_CAP;
    idleFight(teto, forte, en, T0 + k * HORA);
  }
  CHECK_EQ(teto.routeLv, IDLE_ROUTE_MAX);
  CHECK_EQ(teto.streak, 0);

  // desce: time fraco (Caterpie nivel 1, duas vagas vazias), 1 derrota = 1 degrau
  IdlePet fraco = {};
  fraco.eligible = true;
  fraco.energy = 100;
  fraco.team[0] = athleteOf(10);
  fraco.levels[0] = fraco.levels[1] = fraco.levels[2] = 1;
  IdleState d = rotaLigada(T0);
  d.routeLv = 20;  // rival no tope (media + 2 degraus): perde sempre
  for (int k = 0; k < 2; ++k) {
    en.cur = ENERGY_ROUTES_CAP;
    const IdleFight f = idleFight(d, fraco, en, T0 + k * HORA);
    CHECK(f.fought);
    CHECK(!f.won);
  }
  CHECK_EQ(d.routeLv, 18);  // cada derrota desce um (IDLE_LOSSES_DOWN = 1)
  CHECK_EQ(d.streak, 0);

  // no chao: derrotas seguidas nunca levam routeLv abaixo de 0 nem acima do teto
  IdleState chao = rotaLigada(T0);
  chao.routeLv = 0;
  for (int k = 0; k < 40; ++k) {
    en.cur = ENERGY_ROUTES_CAP;
    idleFight(chao, fraco, en, T0 + k * HORA);
  }
  CHECK(chao.routeLv <= IDLE_ROUTE_MAX);
}

TEST(idle, simulacao_7_dias_ligada_kanto_taxa_e_pontos) {
  IdleState s = rotaLigada(T0);
  s.nextAt = T0;
  IdlePet p = petIdle(true);
  EnergyPool en = reservaCheia();
  uint32_t pontos = 0;
  const uint16_t lutas = rodarLigada(s, p, en, T0 + 7 * DIA - 1, &pontos);
  const double taxa = lutas ? 100.0 * s.repWins / lutas : 0.0;
  const double porDia = pontos / 7.0;
  printf("  idle 7 dias (Kanto, nivel 30): %u lutas, %u vitorias (%.1f%%), %.1f pontos/dia, routeLv %u\n",
         (unsigned)lutas, (unsigned)s.repWins, taxa, porDia, (unsigned)s.routeLv);
  CHECK_EQ(lutas, 84);
  CHECK(taxa >= 20.0 && taxa <= 95.0);
  CHECK(porDia <= 170.0);
}

// A trilha de Kanto ensina: volta 1 = 1v1, volta 2 = 2v2, depois 3v3 (as outras regioes sempre 3v3), com um ovo
// comum garantido ao vencer o lider das duas primeiras voltas.
TEST(idle, trilha_de_kanto_comeca_1v1_depois_2v2_e_da_um_ovo_por_volta) {
  CHECK_EQ(idleTrailSize(0, 0, 3), 1);
  CHECK_EQ(idleTrailSize(0, 1, 3), 2);
  CHECK_EQ(idleTrailSize(0, 2, 3), 3);
  CHECK_EQ(idleTrailSize(1, 0, 3), 3);
  CHECK_EQ(idleTrailSize(0, 1, 1), 1);  // sem ninguem mais, nao inventa gente
  IdlePet forte = {};
  forte.eligible = true;
  forte.energy = 100;
  forte.team[0] = athleteOf(150);  // so um: Mewtwo no nivel 100
  forte.team[0].geneAtk = forte.team[0].geneDef = forte.team[0].geneSpe = 110;
  forte.team[0].trAtk = forte.team[0].trDef = forte.team[0].trSpe = 100;
  forte.levels[0] = 100;
  IdleState s = rotaLigada(T0);
  EnergyPool en = reservaCheia();
  uint8_t ovos = 0;
  BattleState st;
  BattleLog lg;
  for (int volta = 0; volta < 3; ++volta) {
    for (int k = 0; k < 80 && trailLap(s, 0) == volta; ++k) {  // perder volta ao no 1: algumas tentativas
      en.cur = ENERGY_ROUTES_CAP;
      const IdleFight f = idleFightRun(s, forte, en, 0, T0 + (volta * 80 + k) * HORA, 0, st, lg);
      CHECK(f.fought);
      CHECK_EQ(f.mask, 1);  // so o Mewtwo
      CHECK(st.side[0].mon[0].maxHp > 0);
      CHECK_EQ(st.side[0].mon[1].maxHp, 0);
      CHECK_EQ(st.side[1].mon[1].maxHp, 0);  // 1v1: um rival so
      CHECK(st.side[1].mon[0].maxHp > 0);
      if (f.egg) ++ovos;
    }
    CHECK_EQ(trailLap(s, 0), (uint8_t)(volta + 1));  // vence (forte) e a trilha avanca
  }
  CHECK_EQ(ovos, 2);  // volta 1 e 2; a 3 ja nao
  CHECK_EQ(forte.eggGain, 2);
}

// Helper: encontra um salt onde o no atual e NODE_WILD e o surto aparece (idleHash(seed ^ 0x0B0B) % 100 < 60)
static uint32_t findOutbreakWildSalt(const IdleState& s, int16_t pet0Dex, uint8_t region, uint32_t t) {
  const uint8_t node = trailNode(s, region);
  const uint8_t lap = trailLap(s, region);
  uint8_t lay[TRAIL_LEN];
  trailLayout(region, lap, lay);
  if (lay[node] != NODE_WILD) return 0;
  for (uint32_t salt = 1; salt < 500; ++salt) {
    const uint32_t base = t ^ (uint32_t(uint16_t(pet0Dex)) << 16) ^ region ^ salt;
    const uint32_t seed = idleHash(base ^ (uint32_t(node + 1) << 24));
    if ((idleHash(seed ^ 0x0B0Bu) % 100u) < OB_ENC_PCT) return salt;
  }
  return 0;
}

TEST(idle, surto_bonus_recruta_com_teto_semanal_cheio_e_sem_segunda_luta) {
  IdleState s = rotaLigada(T0);
  // Avanca ate um NODE_WILD na regiao 0
  uint8_t lay[TRAIL_LEN];
  trailLayout(0, 0, lay);
  uint8_t wildNode = 0;
  while (wildNode < TRAIL_LEN && lay[wildNode] != NODE_WILD) ++wildNode;
  CHECK(wildNode < TRAIL_LEN);
  trailSet(s, 0, wildNode, 0);

  TeamState ts;
  teamDefaults(ts);
  ts.recAt[0] = T0 - 100;
  ts.recAt[1] = T0 - 200;
  ts.recAt[2] = T0 - 300;
  CHECK_EQ(teamRecentCount(ts, T0), TEAM_CAP);
  const TeamState tsBefore = ts;

  IdlePet p = {};
  p.eligible = true;
  p.energy = 100;
  p.team[0] = athleteOf(150);  // Mewtwo nv 100 garante vitoria
  p.team[0].geneAtk = p.team[0].geneDef = p.team[0].geneSpe = 110;
  p.team[0].trAtk = p.team[0].trDef = p.team[0].trSpe = 100;
  p.levels[0] = 100;
  const BMoveId saved[4] = {};
  athleteApplyMoves(p.team[0], p.levels[0], saved);
  p.tstate = &ts;
  p.farmOk = true;
  p.petDex = 150;
  p.obRegion = 0;
  p.obDex = 131;  // Lapras (R_RARO basico de Kanto)
  p.obBonus = true;

  const uint32_t salt = findOutbreakWildSalt(s, 150, 0, T0);
  CHECK(salt != 0);

  EnergyPool en = reservaCheia();
  BattleState st;
  BattleLog lg;
  const IdleFight f1 = idleFightRun(s, p, en, 0, T0, salt, st, lg);
  CHECK(f1.fought);
  CHECK(f1.won);
  CHECK(f1.obBonus);
  CHECK_EQ(f1.recruit, (int16_t)131);
  CHECK_EQ(f1.points, (uint8_t)0);
  CHECK(!p.obBonus);
  CHECK_EQ(p.nRec, (uint8_t)1);
  CHECK_EQ(p.rec[0].dex, (int16_t)131);
  CHECK_EQ(p.rec[0].special, (uint8_t)(TEAM_SP_OUTBREAK | TEAM_SP_BONUS));
  CHECK(teamFarmHas(p.farmReg, 131));
  CHECK_EQ(memcmp(&ts, &tsBefore, sizeof(TeamState)), 0);  // teto semanal nao e tocado

  // 2a luta no mesmo no selvagem com obBonus=false nao da bonus
  trailSet(s, 0, wildNode, 0);
  const IdleFight f2 = idleFightRun(s, p, en, 0, T0, salt, st, lg);
  CHECK(f2.fought);
  CHECK(f2.won);
  CHECK(!f2.obBonus);
}

TEST(idle, surto_sem_bonus_quando_bloqueado) {
  uint8_t lay[TRAIL_LEN];
  trailLayout(0, 0, lay);
  uint8_t wildNode = 0;
  while (wildNode < TRAIL_LEN && lay[wildNode] != NODE_WILD) ++wildNode;

  for (int caso = 0; caso < 3; ++caso) {
    IdleState s = rotaLigada(T0);
    trailSet(s, 0, wildNode, 0);
    TeamState ts;
    teamDefaults(ts);
    ts.recAt[0] = T0 - 100;
    ts.recAt[1] = T0 - 200;
    ts.recAt[2] = T0 - 300;  // teto cheio para nao acionar recruta normal

    IdlePet p = {};
    p.eligible = true;
    p.energy = 100;
    p.team[0] = athleteOf(150);
    p.team[0].geneAtk = p.team[0].geneDef = p.team[0].geneSpe = 110;
    p.team[0].trAtk = p.team[0].trDef = p.team[0].trSpe = 100;
    p.levels[0] = 100;
    const BMoveId saved[4] = {};
    athleteApplyMoves(p.team[0], p.levels[0], saved);
    p.tstate = &ts;
    p.petDex = 150;
    p.obRegion = 0;
    p.obDex = 131;
    p.farmOk = (caso != 0);
    if (caso == 1) teamFarmMark(p.farmReg, 131);
    p.obBonus = (caso != 2);

    const uint32_t salt = findOutbreakWildSalt(s, 150, 0, T0);
    CHECK(salt != 0);

    EnergyPool en = reservaCheia();
    BattleState st;
    BattleLog lg;
    const IdleFight f = idleFightRun(s, p, en, 0, T0, salt, st, lg);
    CHECK(f.fought);
    CHECK(f.won);
    CHECK(!f.obBonus);
    CHECK_EQ(p.nRec, (uint8_t)0);
  }
}
