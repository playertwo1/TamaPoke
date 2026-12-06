#include "framework.h"
#include "../idle_battle.h"
#include <cstddef>
#include <cstdio>
#include <cstring>

// Trilha de nos das Rotas (docs/battle/FASE6-MAPA.md). Tempo: epoch local, meia-noite.
static const uint32_t T0 = 20000u * 86400u;

static IdlePet petTrilha() {
  IdlePet p = {};
  p.eligible = true;
  p.energy = 100;
  p.team[0] = athleteOf(7);
  p.team[1] = athleteOf(1);
  p.team[2] = athleteOf(4);
  p.levels[0] = p.levels[1] = p.levels[2] = 30;
  return p;
}

static int indiceDe(uint8_t region, uint8_t lap, uint8_t tipo) {
  uint8_t lay[TRAIL_LEN];
  trailLayout(region, lap, lay);
  for (int i = 0; i < TRAIL_LEN; ++i)
    if (lay[i] == tipo) return i;
  return -1;
}

static EnergyPool trilhaEn() {
  return energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
}

// o primeiro salt que faz a luta do no atual terminar como pedido (a luta e deterministica na semente)
static uint32_t saltQue(const IdleState& s, const IdlePet& p, uint8_t region, bool ganha) {
  static BattleState st;
  static BattleLog lg;
  for (uint32_t salt = 1; salt < 5000; ++salt) {
    IdleState s2 = s;
    IdlePet p2 = p;
    EnergyPool en = trilhaEn();
    p2.tstate = nullptr;  // a busca nao pode gastar o teto de recrutas do TeamState compartilhado
    const IdleFight f = idleFightRun(s2, p2, en, region, T0, salt, st, lg);
    if (f.fought && f.won == ganha) return salt;
  }
  return 0;
}

static IdleFight luta(IdleState& s, IdlePet& p, uint8_t region, uint32_t salt, EnergyPool* en = nullptr) {
  static BattleState st;
  static BattleLog lg;
  EnergyPool tmp = trilhaEn();
  return idleFightRun(s, p, en ? *en : tmp, region, T0, salt, st, lg);
}

TEST(trail, golpes_do_rival_usam_nivel_da_rota_e_deixam_vagas_vazias) {
  IdleState route;
  idleDefaults(route);
  IdlePet pet = petTrilha();
  EnergyPool en = trilhaEn();
  const uint8_t level = idleFoeLevel(pet, route);
  BattleState state;
  BattleLog log;
  CHECK(idleFightRun(route, pet, en, 0, T0, 0, state, log).fought);
  const BattleMon& rival = battleSlot(state, 3);
  CHECK_EQ(rival.lv, level);
  CHECK(rival.moves[0] < BMOVE_COUNT);
  uint8_t expected[4];
  battleAutoMoves(rival.dex, level, 0, expected);
  for (int k = 0; k < 4; ++k) {
    CHECK_EQ(rival.moves[k], expected[k]);
    CHECK_EQ(battleSlot(state, 4).moves[k], BATTLE_MOVE_STD);
    CHECK_EQ(battleSlot(state, 5).moves[k], BATTLE_MOVE_STD);
  }
}

TEST(trail, layout_6_treinadores_1_item_2_selvagens_e_o_lider_no_fim) {
  for (uint8_t r = 0; r < REGION_COUNT; ++r)
    for (uint8_t lap = 0; lap < 16; ++lap) {
      uint8_t a[TRAIL_LEN], b[TRAIL_LEN];
      trailLayout(r, lap, a);
      trailLayout(r, lap | 0x10, b);  // so 4 bits de volta
      CHECK(memcmp(a, b, TRAIL_LEN) == 0);
      int n[NODE_KINDS] = {};
      for (int i = 0; i < TRAIL_LEN; ++i) ++n[a[i]];
      CHECK_EQ(n[NODE_TRAINER], 6);
      CHECK_EQ(n[NODE_ITEM], 1);
      CHECK_EQ(n[NODE_WILD], 2);
      CHECK_EQ(n[NODE_LEADER], 1);
      CHECK_EQ(a[TRAIL_LEN - 1], NODE_LEADER);
    }
  // varia com a volta e com a regiao
  int difere = 0;
  uint8_t base[TRAIL_LEN];
  trailLayout(0, 0, base);
  for (uint8_t lap = 1; lap < 16; ++lap) {
    uint8_t a[TRAIL_LEN];
    trailLayout(0, lap, a);
    difere += memcmp(a, base, TRAIL_LEN) != 0;
  }
  CHECK(difere >= 10);
  uint8_t c[TRAIL_LEN];
  difere = 0;
  for (uint8_t r = 1; r < REGION_COUNT; ++r) {
    trailLayout(r, 0, c);
    difere += memcmp(c, base, TRAIL_LEN) != 0;
  }
  CHECK(difere >= 6);
}

TEST(trail, item_ovo_pct_e_itens_basicos) {
  for (uint32_t r = 0; r < 500; ++r) {
    CHECK_EQ(trailItemRoll(r, 100), IDLE_ITEM_KINDS - 1);
    CHECK(trailItemRoll(r, 0) < IDLE_ITEM_KINDS - 1);
  }
  int vistos[IDLE_ITEM_KINDS] = {};
  int ovos = 0;
  for (uint32_t r = 0; r < 10000; ++r) {
    const uint8_t k = trailItemRoll(idleHash(r), IDLE_ITEM_EGG_PCT);
    CHECK(k < IDLE_ITEM_KINDS);
    ++vistos[k];
    ovos += k == IDLE_ITEM_KINDS - 1;
  }
  for (int k = 0; k < IDLE_ITEM_KINDS; ++k) CHECK(vistos[k] > 0);
  CHECK(ovos > 350 && ovos < 650);  // ~5 %
  CHECK_EQ(IDLE_ITEM_ID[IDLE_ITEM_KINDS - 1], ITEM_EGG_RARE);
}

TEST(trail, estado_v2_mede_36_e_o_prefixo_v1_nao_mudou) {
  CHECK_EQ(sizeof(IdleState), (size_t)36);
  CHECK_EQ(offsetof(IdleState, repPoints), (size_t)20);
  CHECK_EQ(offsetof(IdleState, trail), (size_t)22);
  IdleState s;
  idleDefaults(s);
  CHECK_EQ(s.ver, 2);
  CHECK(idleValid(s));
  for (int r = 0; r < REGION_COUNT; ++r) {
    CHECK_EQ(trailNode(s, r), 0);
    CHECK_EQ(trailLap(s, r), 0);
    CHECK(!trailItemTaken(s, r));
  }
}

TEST(trail, valid_rejeita_no_10_a_15_em_qualquer_regiao_e_itemDone_alto) {
  for (int r = 0; r < REGION_COUNT; ++r)
    for (uint8_t n = 10; n < 16; ++n) {
      IdleState s;
      idleDefaults(s);
      s.trail[r] = n;
      CHECK(!idleValid(s));
      s.trail[r] = (uint8_t)(0xA0 | n);  // a volta nao muda nada
      CHECK(!idleValid(s));
    }
  IdleState s;
  idleDefaults(s);
  for (int r = 0; r < REGION_COUNT; ++r) trailSet(s, r, 9, 15);
  CHECK(idleValid(s));
  s.itemDone[1] = 2;
  CHECK(!idleValid(s));
  idleDefaults(s);
  s.ver = 1;
  CHECK(!idleValid(s));
  idleDefaults(s);
  s.trail[3] = 10;  // fora da faixa: a luta trata como no 0 (defesa)
  CHECK_EQ(trailNode(s, 3), 0);
}

TEST(trail, migracao_v1_de_24_bytes_comeca_no_no_1_mesmo_com_lixo_no_padding) {
  uint8_t blob[IDLE_V1_SIZE];
  memset(blob, 0xEE, sizeof blob);  // lixo, inclusive nos 2 bytes de padding finais
  IdleState v1 = {};
  v1.ver = 1;
  v1.region = 4;
  v1.routeLv = 7;
  v1.streak = -1;
  v1.nextAt = T0 + 123;
  v1.day = 20000;
  v1.foughtToday = 3;
  v1.trainToday = 2;
  v1.trainRot = 1;
  v1.repFights = 9;
  v1.repWins = 5;
  v1.repTrain[0] = 1;
  v1.repTrain[2] = 2;
  v1.repPoints = 77;
  memcpy(blob, &v1, IDLE_V1_BYTES);
  IdleState m;
  CHECK(idleMigrateV1(m, blob));
  CHECK_EQ(m.ver, 2);
  CHECK(idleValid(m));
  CHECK_EQ(m.region, 4);
  CHECK_EQ(m.routeLv, 7);
  CHECK_EQ(m.streak, -1);
  CHECK_EQ(m.nextAt, T0 + 123);
  CHECK_EQ(m.day, 20000u);
  CHECK_EQ(m.repPoints, 77);
  CHECK_EQ(m.repTrain[2], 2);
  for (int r = 0; r < REGION_COUNT; ++r) CHECK_EQ(m.trail[r], 0);
  CHECK_EQ(m.itemDone[0], 0);
  CHECK_EQ(m.itemDone[1], 0);
  blob[0] = 2;  // um blob que nao e v1 nao migra
  CHECK(!idleMigrateV1(m, blob));
}

TEST(trail, vitoria_de_treinador_avanca_o_no_e_derrota_volta_ao_no_1) {
  IdleState s;
  idleDefaults(s);
  IdlePet p = petTrilha();
  trailSet(s, 0, 3, 2);
  const int idx = indiceDe(0, 2, NODE_TRAINER);
  CHECK(idx >= 0);
  uint8_t lay[TRAIL_LEN];
  trailLayout(0, 2, lay);
  // um no de luta de verdade a partir do indice 3
  while (lay[trailNode(s, 0)] == NODE_ITEM || lay[trailNode(s, 0)] == NODE_LEADER) trailSet(s, 0, trailNode(s, 0) + 1, 2);
  const uint8_t n0 = trailNode(s, 0);
  const uint32_t sw = saltQue(s, p, 0, true), sl = saltQue(s, p, 0, false);
  CHECK(sw && sl);
  IdleState a = s;
  IdlePet pa = p;
  IdleFight f = luta(a, pa, 0, sw);
  CHECK(f.fought && f.won);
  CHECK_EQ(f.node, lay[n0]);
  CHECK_EQ(trailNode(a, 0), n0 + 1);
  CHECK_EQ(trailLap(a, 0), 2);
  IdleState b = s;
  IdlePet pb = p;
  f = luta(b, pb, 0, sl);
  CHECK(f.fought && !f.won);
  CHECK_EQ(trailNode(b, 0), 0);  // D8
  CHECK_EQ(trailLap(b, 0), 2);   // a volta (o layout) nao muda
  CHECK_EQ(f.points, 0);
}

TEST(trail, a_trilha_de_cada_regiao_e_independente) {
  IdleState s;
  idleDefaults(s);
  IdlePet p = petTrilha();
  trailSet(s, 0, 4, 1);
  trailSet(s, 5, 2, 7);
  const uint32_t sw = saltQue(s, p, 1, true);
  CHECK(sw);
  luta(s, p, 1, sw);  // regiao 1
  CHECK_EQ(trailNode(s, 0), 4);
  CHECK_EQ(trailLap(s, 0), 1);
  CHECK_EQ(trailNode(s, 5), 2);
  CHECK_EQ(trailLap(s, 5), 7);
  CHECK(trailNode(s, 1) > 0);
}

TEST(trail, item_nao_gasta_energia_nem_horario_e_so_paga_uma_vez_por_volta) {
  IdleState s;
  idleDefaults(s);
  IdlePet p = petTrilha();
  const int it = indiceDe(0, 0, NODE_ITEM);
  trailSet(s, 0, it, 0);
  const uint32_t sw = saltQue(s, p, 0, true), sl = saltQue(s, p, 0, false);
  CHECK(sw && sl);
  // 10.C: 2 da reserva de Rotas pela luta (pet.energy intacta) e o item vem junto, na mesma chamada
  IdleState a = s;
  IdlePet pa = p;
  EnergyPool ea = trilhaEn();
  IdleFight f = luta(a, pa, 0, sw, &ea);
  CHECK(f.fought && f.won);
  CHECK_EQ(ea.cur, (uint8_t)(ENERGY_ROUTES_CAP - ENERGY_ROUTE_FIGHT_COST));
  CHECK_EQ(pa.energy, 100);
  CHECK_EQ(f.items, 1);
  CHECK(f.itemKind >= 0);
  CHECK_EQ(pa.itemGain[f.itemKind], 1);
  CHECK_EQ(a.repItems, 1);
  CHECK(trailItemTaken(a, 0));
  CHECK_EQ(trailNode(a, 0), it + 2);  // passou pelo item e venceu o seguinte
  // perder logo depois do item: volta ao no 1 e, na proxima passada, nao paga de novo
  IdleState b = s;
  IdlePet pb = p;
  f = luta(b, pb, 0, sl);
  CHECK(f.fought && !f.won);
  CHECK_EQ(f.items, 1);
  CHECK_EQ(trailNode(b, 0), 0);
  CHECK(trailItemTaken(b, 0));
  trailSet(b, 0, it, 0);
  IdlePet pc = petTrilha();
  const uint32_t sw2 = saltQue(b, pc, 0, true);
  CHECK(sw2);
  f = luta(b, pc, 0, sw2);
  CHECK(f.fought);
  CHECK_EQ(f.items, 0);
  CHECK_EQ(f.itemKind, -1);
  CHECK_EQ(b.repItems, 1);
  for (int k = 0; k < IDLE_ITEM_KINDS; ++k) CHECK_EQ(pc.itemGain[k], 0);
}

TEST(trail, sem_energia_ligada_nao_muda_nada_nem_recolhe_o_item) {
  IdleState s;
  idleDefaults(s);
  IdlePet p = petTrilha();
  trailSet(s, 0, indiceDe(0, 0, NODE_ITEM), 0);
  EnergyPool en = energyPoolInit(ENERGY_ROUTE_FIGHT_COST - 1, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
  const IdleState antes = s;
  const IdleFight f = luta(s, p, 0, 1, &en);
  CHECK(!f.fought);
  CHECK_EQ(memcmp(&antes, &s, sizeof s), 0);
  CHECK_EQ(en.cur, (uint8_t)(ENERGY_ROUTE_FIGHT_COST - 1));
  CHECK_EQ(p.energy, 100);
  for (int k = 0; k < IDLE_ITEM_KINDS; ++k) CHECK_EQ(p.itemGain[k], 0);
  CHECK_EQ(f.itemKind, -1);
}

TEST(trail, lider_vencido_zera_a_trilha_sobe_a_volta_e_routeLv_uma_vez) {
  IdleState s;
  idleDefaults(s);
  IdlePet p = petTrilha();
  s.routeLv = 6;
  s.streak = IDLE_WINS_UP - 1;  // com a regra das vitorias seguidas subiria 2 degraus numa luta so
  trailSet(s, 2, TRAIL_LEN - 1, 5);
  trailItemMark(s, 2, true);
  const uint32_t sw = saltQue(s, p, 2, true);
  CHECK(sw);
  IdleFight f = luta(s, p, 2, sw);
  CHECK(f.fought && f.won);
  CHECK_EQ(f.node, NODE_LEADER);
  CHECK_EQ(trailNode(s, 2), 0);
  CHECK_EQ(trailLap(s, 2), 6);
  CHECK(!trailItemTaken(s, 2));
  CHECK_EQ(s.routeLv, 7);
  CHECK_EQ(s.streak, 0);
  CHECK_EQ(s.repLeaders, 1);
  CHECK_EQ(f.points, battleReward(idleDifficultyFor(2, 6), 0).points);
  CHECK_EQ(f.items, 1);
  // a volta recomeca em 0 depois da 15
  IdleState t2;
  idleDefaults(t2);
  trailSet(t2, 2, TRAIL_LEN - 1, 15);
  IdlePet p2 = petTrilha();
  const uint32_t s2 = saltQue(t2, p2, 2, true);
  CHECK(s2);
  luta(t2, p2, 2, s2);
  CHECK_EQ(trailLap(t2, 2), 0);
  // perder para o lider volta ao no 1 sem mudar a volta
  IdleState t3;
  idleDefaults(t3);
  trailSet(t3, 2, TRAIL_LEN - 1, 5);
  IdlePet p3 = petTrilha();
  const uint32_t s3 = saltQue(t3, p3, 2, false);
  CHECK(s3);
  f = luta(t3, p3, 2, s3);
  CHECK(f.fought && !f.won);
  CHECK_EQ(trailNode(t3, 2), 0);
  CHECK_EQ(trailLap(t3, 2), 5);
  CHECK_EQ(t3.repLeaders, 0);
}

TEST(trail, so_o_no_selvagem_recruta_e_recruta_no_lugar_dos_pontos) {
  for (int tipo = NODE_TRAINER; tipo <= NODE_WILD; tipo += 2) {  // treinador e selvagem
    IdleState s;
    idleDefaults(s);
    TeamState t;
    teamDefaults(t);
    IdlePet p = petTrilha();
    p.tstate = &t;
    p.farmOk = true;
    p.petDex = 7;
    const int no = indiceDe(1, 0, (uint8_t)tipo);
    trailSet(s, 1, no, 0);
    const uint32_t sw = saltQue(s, p, 1, true);
    CHECK(sw);
    const IdleFight f = luta(s, p, 1, sw);
    CHECK(f.won);
    CHECK_EQ(f.node, tipo);
    if (tipo == NODE_WILD) {
      CHECK_EQ(p.nRec, 1);
      CHECK_EQ(p.rec[0].kind, TEAM_KIND_RECRUIT);
      CHECK(f.recruit > 0);
      CHECK_EQ(f.recruit, p.rec[0].dex);
      CHECK_EQ(f.points, 0);
      CHECK_EQ(s.repPoints, 0);
      CHECK_EQ(teamRecentCount(t, T0), 1);
    } else {
      CHECK_EQ(p.nRec, 0);
      CHECK_EQ(f.recruit, 0);
      CHECK_EQ(t.recAt[0], 0u);  // o treinador nem gasta o teto
      CHECK(f.points > 0);
    }
  }
}

TEST(trail, selvagem_com_o_teto_cheio_ou_sem_sd_paga_pontos) {
  for (int caso = 0; caso < 3; ++caso) {
    IdleState s;
    idleDefaults(s);
    TeamState t;
    teamDefaults(t);
    IdlePet p = petTrilha();
    p.tstate = &t;
    p.farmOk = caso != 1;  // 1: sem SD
    p.petDex = 7;
    if (caso == 0)  // teto semanal cheio
      for (int i = 0; i < 3; ++i) t.recAt[i] = T0 - 3600;
    if (caso == 2) p.nRec = TEAM_PEND_MAX;  // fila cheia
    trailSet(s, 1, indiceDe(1, 0, NODE_WILD), 0);
    const uint8_t nRec0 = p.nRec;
    const uint32_t sw = saltQue(s, p, 1, true);
    CHECK(sw);
    const IdleFight f = luta(s, p, 1, sw);
    CHECK(f.won);
    CHECK_EQ(p.nRec, nRec0);
    CHECK(f.points > 0);
  }
}

TEST(trail, mesma_entrada_mesmo_resultado_e_o_no_entra_na_semente) {
  IdleState s;
  idleDefaults(s);
  IdlePet p = petTrilha();
  IdleState a = s, b = s;
  IdlePet pa = p, pb = p;
  const IdleFight fa = luta(a, pa, 0, 9), fb = luta(b, pb, 0, 9);
  CHECK_EQ(memcmp(&a, &b, sizeof a), 0);
  CHECK_EQ(fa.won, fb.won);
  CHECK_EQ(fa.points, fb.points);
}

TEST(trail, ligada_24h_dao_12_lutas_com_a_trilha_valida) {
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, T0);
  s.nextAt = T0;
  IdlePet p = petTrilha();
  EnergyPool en = trilhaEn();
  uint32_t pts = 0;
  uint16_t total = 0;
  while (s.nextAt <= T0 + 24 * 3600 - 1) total += idleAdvance(s, p, en, s.nextAt, &pts);
  CHECK_EQ(total, 12);
  CHECK_EQ(s.repFights, 12);
  CHECK_EQ(s.foughtToday, 12);
  CHECK(idleValid(s));
  CHECK(trailNode(s, 0) < TRAIL_LEN);
  CHECK_EQ(p.energy, 100);
}

TEST(trail, trilhas_longas_ficam_validas_e_o_item_ganho_tem_tipo_valido) {
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 3, T0);
  s.nextAt = T0;
  IdlePet p = petTrilha();
  EnergyPool en = trilhaEn();
  p.levels[0] = p.levels[1] = p.levels[2] = 60;
  for (int dia = 0; dia < 30; ++dia) {
    const uint8_t saved[4] = {};
    for (int i = 0; i < 3; ++i) athleteApplyMoves(p.team[i], p.levels[i], saved);
    const uint32_t ate = T0 + (dia + 1) * 86400u;
    while (s.nextAt <= ate) idleAdvance(s, p, en, s.nextAt, nullptr);
    CHECK(idleValid(s));
  }
  int itens = 0;
  for (int k = 0; k < IDLE_ITEM_KINDS; ++k) itens += p.itemGain[k];
  CHECK(itens >= 1);
  CHECK(s.repLeaders >= 1);
}

TEST(trail, relatorio_zera_itens_e_lideres_ao_fechar) {
  IdleState s;
  idleDefaults(s);
  s.repItems = 7;
  s.repLeaders = 3;
  s.repFights = 4;
  idleReportClear(s);
  CHECK_EQ(s.repItems, 0);
  CHECK_EQ(s.repLeaders, 0);
  CHECK_EQ(s.repFights, 0);
}

TEST(trail, item_no_9_e_lider_na_mesma_acao_da_dois_itens) {
  int r = -1, lap = -1;
  for (int rr = 0; rr < REGION_COUNT && r < 0; ++rr)
    for (int l = 0; l < 16 && r < 0; ++l)
      if (indiceDe((uint8_t)rr, (uint8_t)l, NODE_ITEM) == TRAIL_LEN - 2) { r = rr; lap = l; }
  CHECK(r >= 0);
  IdleState s;
  idleDefaults(s);
  IdlePet p = petTrilha();
  trailSet(s, (uint8_t)r, TRAIL_LEN - 2, (uint8_t)lap);
  const uint32_t sw = saltQue(s, p, (uint8_t)r, true);
  CHECK(sw);
  const IdleFight f = luta(s, p, (uint8_t)r, sw);
  CHECK(f.won);
  CHECK_EQ(f.node, NODE_LEADER);
  CHECK_EQ(f.items, 2);
  CHECK(f.itemKind >= 0 && f.itemKind2 >= 0);
  int soma = 0;
  for (int k = 0; k < IDLE_ITEM_KINDS; ++k) soma += p.itemGain[k];
  CHECK_EQ(soma, 2);
  CHECK_EQ(s.repItems, 2);
  CHECK_EQ(s.repLeaders, 1);
}
