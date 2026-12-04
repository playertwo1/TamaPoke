#include "framework.h"
#include "../idle_battle.h"
#include <cstdio>
#include <cstring>

// Lutas idle em rotas (docs/battle/IDLE.md, secao "Testes"). Tempo: epoch local, meia-noite.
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

// rota 0 ligada; a proxima luta cai em nextAt
static IdleState rotaLigada(uint32_t nextAt) {
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, T0);
  s.nextAt = nextAt;
  return s;
}

static int treinoTotal(const IdlePet &p) {
  return p.team[0].trAtk + p.team[0].trDef + p.team[0].trSpe;
}

static bool mesmosBytes(const IdleState &a, const IdleState &b) {
  return memcmp(&a, &b, sizeof a) == 0;
}

TEST(idle, offline_24h_de_tres_fases_da_12_lutas) {
  const uint32_t fases[] = {0, 15 * HORA, 23 * HORA};
  for (uint32_t fase : fases) {
    const uint32_t inicio = T0 + fase;
    const uint32_t agora = inicio + 24 * HORA - 1;

    IdleState s = rotaLigada(inicio);
    IdlePet p = petIdle(true);
    const int antes = treinoTotal(p);
    uint32_t pontos = 0;
    CHECK_EQ(idleAdvance(s, p, agora, true, IDLE_CATCHUP_MAX, &pontos), 12);
    CHECK_EQ(s.repFights, 12);
    CHECK_EQ(p.energy, 100);
    CHECK(s.trainToday <= IDLE_TRAIN_MAX_DAY);
    CHECK(treinoTotal(p) - antes <= 12);
    CHECK(s.nextAt > agora);

    // treino por dia local: uma luta por vez, contando o que cada dia ganhou
    IdleState s2 = rotaLigada(inicio);
    IdlePet p2 = petIdle(true);
    int porDia[3] = {0, 0, 0};
    while (s2.nextAt <= agora) {
      const int b = treinoTotal(p2);
      idleAdvance(s2, p2, agora, true, 1, nullptr);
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

TEST(idle, ligado_12_horarios_com_energia_cheia_da_10_lutas) {
  IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
  IdlePet p = petIdle(true);
  p.energy = 100;
  const uint32_t agora = s.nextAt + 11 * IDLE_INTERVAL_S;
  CHECK_EQ(idleAdvance(s, p, agora, false, 12, nullptr), 10);
  CHECK_EQ(p.energy, 0);
  CHECK_EQ(s.repFights, 10);
  CHECK_EQ(s.nextAt, agora + IDLE_INTERVAL_S);
}

TEST(idle, ligado_sem_energia_pula_o_horario_sem_desconto) {
  IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
  IdlePet p = petIdle(true);
  p.energy = 5;
  const uint32_t antes = s.nextAt;
  // um horario vencido: agora == nextAt
  CHECK_EQ(idleAdvance(s, p, antes, false, 12, nullptr), 0);
  CHECK_EQ(p.energy, 5);
  CHECK_EQ(s.nextAt, antes + IDLE_INTERVAL_S);
  CHECK_EQ(s.repFights, 0);
}

TEST(idle, inelegivel_nao_luta_nem_acumula) {
  IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
  IdlePet p = petIdle(false);
  const uint32_t agora = s.nextAt + 24 * HORA - 1;
  CHECK_EQ(idleAdvance(s, p, agora, true, IDLE_CATCHUP_MAX, nullptr), 0);
  CHECK_EQ(s.repFights, 0);
  CHECK(s.nextAt > agora);
  CHECK_EQ(p.energy, 100);
}

TEST(idle, virada_do_dia_zera_contadores_so_quando_o_dia_avanca) {
  // dia D: os 12 horarios (00h..22h) enchem o limite de lutas do dia
  IdleState s = rotaLigada(T0);
  IdlePet p = petIdle(true);
  CHECK_EQ(idleAdvance(s, p, T0 + 23 * HORA, true, IDLE_CATCHUP_MAX, nullptr), 12);
  CHECK_EQ(s.foughtToday, 12);
  CHECK_EQ(s.day, DAY0);

  // dia D+1: o horario das 00h zera os contadores antes de lutar
  CHECK_EQ(idleAdvance(s, p, T0 + DIA, true, IDLE_CATCHUP_MAX, nullptr), 1);
  CHECK_EQ(s.foughtToday, 1);
  CHECK_EQ(s.day, DAY0 + 1);
  CHECK(s.trainToday <= 1);

  // relogio voltou: s.day ja esta no dia seguinte ao horario; os contadores NAO zeram
  IdleState r = rotaLigada(T0);
  r.day = DAY0 + 1;
  r.foughtToday = 3;
  r.trainToday = 4;
  IdlePet q = petIdle(true);
  CHECK_EQ(idleAdvance(r, q, T0, true, 1, nullptr), 1);
  CHECK_EQ(r.foughtToday, 4);
  CHECK(r.trainToday >= 4 && r.trainToday <= 5);
  CHECK_EQ(r.day, DAY0 + 1);
}

TEST(idle, offline_14_dias_no_maximo_84_lutas_nos_7_dias_recentes) {
  const uint32_t agora = T0 + 14 * DIA;

  IdleState s = rotaLigada(T0);
  s.nextAt = T0;
  IdlePet p = petIdle(true);
  const uint16_t total = idleAdvance(s, p, agora, true, IDLE_CATCHUP_MAX, nullptr);
  CHECK(total <= 84);
  CHECK_EQ(total, 84);
  CHECK_EQ(s.day, DAY0 + 13);
  CHECK(s.nextAt > agora);

  // passo a passo (uma luta por chamada): nenhuma luta antes de agora - 7 dias
  IdleState w = rotaLigada(T0);
  w.nextAt = T0;
  IdlePet q = petIdle(true);
  int lutas = 0;
  int menorDia = 99;
  for (int i = 0; i < 84 && w.nextAt <= agora; ++i) {
    if (idleAdvance(w, q, agora, true, 1, nullptr)) {
      ++lutas;
      const int idx = (int)(w.day - DAY0);
      if (idx < menorDia) menorDia = idx;
    }
  }
  CHECK_EQ(lutas, 84);
  CHECK_EQ(menorDia, 7);
}

TEST(idle, rota_desligada_ou_sem_agenda_ou_sem_relogio_nao_muda_nada) {
  const uint32_t agora = T0 + DIA;
  IdlePet p = petIdle(true);

  // rota desligada (idleDisable zera a agenda)
  IdleState a = rotaLigada(T0 + IDLE_INTERVAL_S);
  idleDisable(a);
  IdleState antesA;
  memcpy(&antesA, &a, sizeof a);
  uint32_t ptsA = 0;
  CHECK_EQ(idleAdvance(a, p, agora, true, IDLE_CATCHUP_MAX, &ptsA), 0);
  CHECK(mesmosBytes(a, antesA));
  CHECK_EQ(ptsA, 0u);

  // rota ligada, mas sem agenda (nextAt == 0)
  IdleState b = rotaLigada(T0);
  b.nextAt = 0;
  IdleState antesB;
  memcpy(&antesB, &b, sizeof b);
  CHECK_EQ(idleAdvance(b, p, agora, true, IDLE_CATCHUP_MAX, nullptr), 0);
  CHECK(mesmosBytes(b, antesB));

  // rota ligada e agendada, mas sem relogio (now == 0)
  IdleState c = rotaLigada(T0);
  IdleState antesC;
  memcpy(&antesC, &c, sizeof c);
  CHECK_EQ(idleAdvance(c, p, 0, true, IDLE_CATCHUP_MAX, nullptr), 0);
  CHECK(mesmosBytes(c, antesC));
}

TEST(idle, relogio_para_tras_nao_luta_e_puxa_a_agenda) {
  const uint32_t agora = T0 + DIA;
  IdleState s = rotaLigada(T0);
  s.nextAt = agora + 5 * DIA;
  IdlePet p = petIdle(true);
  CHECK_EQ(idleAdvance(s, p, agora, true, IDLE_CATCHUP_MAX, nullptr), 0);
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

TEST(idle, saturacao_30_dias_sem_fechar_relatorio) {
  IdleState s = rotaLigada(T0);
  IdlePet p = petIdle(true);
  uint32_t pontos = 0;
  uint32_t agora = T0;
  for (int dia = 0; dia < 30; ++dia) {
    agora += DIA;
    idleAdvance(s, p, agora, true, IDLE_CATCHUP_MAX, &pontos);
  }
  CHECK_EQ(s.repFights, 255);
  CHECK(s.repWins <= 255);
}

TEST(idle, vagas_vazias_rodam_lutas_sem_travar) {
  // as duas vagas do time com dex 0: so o pet
  {
    IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
    IdlePet p = petIdle(true);
    p.team[1] = athleteOf(0);
    p.team[2] = athleteOf(0);
    const uint32_t agora = s.nextAt + 24 * HORA - 1;
    idleAdvance(s, p, agora, true, IDLE_CATCHUP_MAX, nullptr);
    CHECK(s.repFights > 0);
  }
  // so a ultima vaga vazia
  {
    IdleState s = rotaLigada(T0 + IDLE_INTERVAL_S);
    IdlePet p = petIdle(true);
    p.team[2] = athleteOf(0);
    const uint32_t agora = s.nextAt + 24 * HORA - 1;
    idleAdvance(s, p, agora, true, IDLE_CATCHUP_MAX, nullptr);
    CHECK(s.repFights > 0);
  }
}

TEST(idle, mesmo_estado_e_mesmo_now_dao_o_mesmo_resultado) {
  IdleState a = rotaLigada(T0);
  IdleState b = rotaLigada(T0);
  IdlePet pa = petIdle(true);
  IdlePet pb = petIdle(true);
  const uint32_t agora = T0 + 3 * DIA;
  uint32_t ptsA = 0, ptsB = 0;
  const uint16_t fa = idleAdvance(a, pa, agora, true, IDLE_CATCHUP_MAX, &ptsA);
  const uint16_t fb = idleAdvance(b, pb, agora, true, IDLE_CATCHUP_MAX, &ptsB);
  CHECK(fa > 0);
  CHECK_EQ(fa, fb);
  CHECK_EQ(ptsA, ptsB);
  CHECK(mesmosBytes(a, b));
  CHECK_EQ(pa.team[0].trAtk, pb.team[0].trAtk);
  CHECK_EQ(pa.team[0].trDef, pb.team[0].trDef);
  CHECK_EQ(pa.team[0].trSpe, pb.team[0].trSpe);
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
    const uint8_t saved[4] = {};
    athleteApplyMoves(forte.team[i], forte.levels[i], saved);
  }

  // sobe: IDLE_WINS_UP vitorias seguidas (6 desde a trilha, FASE6-MAPA.md)
  IdleState s = rotaLigada(T0);
  for (int k = 0; k < (int)IDLE_WINS_UP; ++k) {
    const IdleFight f = idleFight(s, forte, T0 + k * HORA, true);
    CHECK(f.fought);
    CHECK(f.won);
  }
  CHECK_EQ(s.routeLv, IDLE_ROUTE_START + 1);
  CHECK_EQ(s.streak, 0);

  // troca de sinal: uma derrota (streak -1) e depois uma vitoria recomeca em +1
  s.streak = -1;
  CHECK(idleFight(s, forte, T0 + 10 * HORA, true).won);
  CHECK_EQ(s.streak, 1);

  // no teto: IDLE_WINS_UP vitorias nao passam de IDLE_ROUTE_MAX
  IdleState teto = rotaLigada(T0);
  teto.routeLv = IDLE_ROUTE_MAX;
  for (int k = 0; k < (int)IDLE_WINS_UP; ++k) idleFight(teto, forte, T0 + k * HORA, true);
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
    const IdleFight f = idleFight(d, fraco, T0 + k * HORA, true);
    CHECK(f.fought);
    CHECK(!f.won);
  }
  CHECK_EQ(d.routeLv, 18);  // cada derrota desce um (IDLE_LOSSES_DOWN = 1)
  CHECK_EQ(d.streak, 0);

  // no chao: derrotas seguidas nunca levam routeLv abaixo de 0 nem acima do teto
  IdleState chao = rotaLigada(T0);
  chao.routeLv = 0;
  for (int k = 0; k < 40; ++k) idleFight(chao, fraco, T0 + k * HORA, true);
  CHECK(chao.routeLv <= IDLE_ROUTE_MAX);
}

TEST(idle, simulacao_7_dias_kanto_taxa_e_pontos) {
  IdleState s = rotaLigada(T0);
  s.nextAt = T0;
  IdlePet p = petIdle(true);
  uint32_t pontos = 0;
  const uint16_t lutas = idleAdvance(s, p, T0 + 7 * DIA, true, IDLE_CATCHUP_MAX, &pontos);
  const double taxa = lutas ? 100.0 * s.repWins / lutas : 0.0;
  const double porDia = pontos / 7.0;
  printf("  idle 7 dias (Kanto, nivel 30): %u lutas, %u vitorias (%.1f%%), %.1f pontos/dia, routeLv %u\n",
         (unsigned)lutas, (unsigned)s.repWins, taxa, porDia, (unsigned)s.routeLv);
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
  uint8_t ovos = 0;
  BattleState st;
  BattleLog lg;
  for (int volta = 0; volta < 3; ++volta) {
    for (int k = 0; k < 80 && trailLap(s, 0) == volta; ++k) {  // perder volta ao no 1: algumas tentativas
      forte.energy = 100;
      const IdleFight f = idleFightRun(s, forte, 0, T0 + (volta * 80 + k) * HORA, true, 0, st, lg);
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
