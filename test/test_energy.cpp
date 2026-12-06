// Fase 10-C (docs/battle/fase10/F10-C-ENERGIA.md, spec #12): testes da logica pura de energia
// (energy.h) e integracao com Rotas (idle_battle.h: debito de 2, sem lutas offline).
#include "framework.h"
#include "shim/Preferences.h"
#include "../energy.h"
#include "../idle_battle.h"
#include "../fun.h"
#include <cstring>

namespace {
const uint32_t T0 = 20000u * 86400u;
const uint32_t HORA = 3600u;
const uint32_t DIA = 86400u;

IdlePet equipe(uint16_t lv) {
  IdlePet p = {};
  p.eligible = true;
  p.energy = 80;  // cuidado do pet: lutas de rota nunca podem alterar isso
  p.team[0] = athleteOf(7);
  p.team[1] = athleteOf(1);
  p.team[2] = athleteOf(4);
  p.levels[0] = p.levels[1] = p.levels[2] = lv;
  return p;
}
}  // namespace

TEST(energy, defaults_constantes_e_independencia_entre_reservas) {
  EnergyState st;
  energyDefaults(st);
  CHECK(energyValid(st));
  CHECK_EQ(st.ver, ENERGY_VER);
  CHECK_EQ(st.routes.cur, (uint8_t)10);
  CHECK_EQ(st.routes.cap, (uint8_t)20);
  CHECK_EQ(st.routes.regen, (uint8_t)2);
  CHECK_EQ(st.lazer.cur, (uint8_t)8);
  CHECK_EQ(st.lazer.cap, (uint8_t)8);
  CHECK_EQ(st.lazer.regen, (uint8_t)2);
  CHECK_EQ(ENERGY_ROUTE_FIGHT_COST, (uint8_t)2);
  CHECK_EQ(ENERGY_LAZER_QUIZ_COST, (uint8_t)1);
  CHECK_EQ(ENERGY_LAZER_COOK_COST, (uint8_t)2);
  CHECK_EQ(ENERGY_LAZER_DOJO_COST, (uint8_t)2);
  CHECK_EQ(ENERGY_LAZER_SAFARI_COST, (uint8_t)3);

  // gastar em Lazer nao mexe em Rotas e vice-versa
  CHECK(energySpend(st.lazer, ENERGY_LAZER_SAFARI_COST, T0));
  CHECK_EQ(st.lazer.cur, (uint8_t)5);
  CHECK_EQ(st.routes.cur, (uint8_t)10);
  CHECK(energySpend(st.routes, ENERGY_ROUTE_FIGHT_COST, T0));
  CHECK_EQ(st.routes.cur, (uint8_t)8);
  CHECK_EQ(st.lazer.cur, (uint8_t)5);
}

TEST(energy, dez_iniciais_cabem_5_lutas_e_sexta_bloqueia_sem_gasto) {
  EnergyState st;
  energyDefaults(st);
  energyTickAll(st, T0);  // ancora stamp em T0 sem dar pontos
  CHECK_EQ(st.routes.cur, (uint8_t)10);
  CHECK_EQ(st.routes.stamp, T0);

  IdleState s;
  idleDefaults(s);
  IdlePet p = equipe(30);
  BattleState bs;
  BattleLog bl;
  for (int i = 0; i < 5; ++i) {
    const IdleFight f = idleFightRun(s, p, st.routes, 0, T0, 100 + i, bs, bl);
    CHECK(f.fought);
    CHECK_EQ(st.routes.cur, (uint8_t)(10 - (i + 1) * 2));
  }
  CHECK_EQ(st.routes.cur, (uint8_t)0);
  CHECK_EQ(p.energy, (uint8_t)80);  // pet.energy intacta
  const IdleState antes = s;
  const IdleFight f6 = idleFightRun(s, p, st.routes, 0, T0, 200, bs, bl);
  CHECK(!f6.fought);
  CHECK_EQ(st.routes.cur, (uint8_t)0);
  CHECK_EQ(memcmp(&antes, &s, sizeof(s)), 0);
}

TEST(energy, cheia_cabem_10_lutas_11a_bloqueia_e_1h_depois_cabe_mais_uma) {
  EnergyPool routes = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  IdleState s;
  idleDefaults(s);
  IdlePet p = equipe(30);
  BattleState bs;
  BattleLog bl;
  for (int i = 0; i < 10; ++i) {
    const IdleFight f = idleFightRun(s, p, routes, 0, T0, 10 + i, bs, bl);
    CHECK(f.fought);
    CHECK_EQ(routes.cur, (uint8_t)(20 - (i + 1) * 2));
  }
  CHECK_EQ(routes.cur, (uint8_t)0);
  CHECK_EQ(routes.stamp, T0);  // saiu de cheia em T0: a nova hora comecou ali
  CHECK_EQ(p.energy, (uint8_t)80);

  // 11a bloqueia sem gasto nem progresso
  const IdleState antes = s;
  CHECK(!idleFightRun(s, p, routes, 0, T0, 99, bs, bl).fought);
  CHECK_EQ(routes.cur, (uint8_t)0);
  CHECK_EQ(memcmp(&antes, &s, sizeof(s)), 0);

  // 59:59 ainda bloqueia
  CHECK_EQ(energyTick(routes, T0 + HORA - 1), (uint8_t)0);
  CHECK(!energyCanSpend(routes, ENERGY_ROUTE_FIGHT_COST));
  CHECK(!idleFightRun(s, p, routes, 0, T0 + HORA - 1, 99, bs, bl).fought);

  // 60:00 recarrega +2 e volta a caber 1 luta
  CHECK_EQ(energyTick(routes, T0 + HORA), (uint8_t)2);
  CHECK_EQ(routes.cur, (uint8_t)2);
  CHECK(idleFightRun(s, p, routes, 0, T0 + HORA, 99, bs, bl).fought);
  CHECK_EQ(routes.cur, (uint8_t)0);
}

TEST(energy, vitoria_derrota_chefe_e_rota_10b_debitam_2_sem_mexer_em_pet_energy) {
  EnergyPool routes = energyPoolInit(ENERGY_ROUTES_CAP, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  BattleState bs;
  BattleLog bl;

  // vitoria em chefe de trilha (NODE_LEADER) com pet.energy == 0
  IdleState s;
  idleDefaults(s);
  trailSet(s, 0, TRAIL_LEN - 1, 2);
  IdlePet forte = {};
  forte.eligible = true;
  forte.energy = 0;  // cuidado do pet zerado nao impede nem muda
  forte.team[0] = athleteOf(150);
  forte.team[0].geneAtk = forte.team[0].geneDef = forte.team[0].geneSpe = 110;
  forte.team[0].trAtk = forte.team[0].trDef = forte.team[0].trSpe = 100;
  forte.levels[0] = 100;
  const IdleFight fw = idleFightRun(s, forte, routes, 0, T0, 1, bs, bl);
  CHECK(fw.fought && fw.won);
  CHECK_EQ(fw.node, NODE_LEADER);
  CHECK_EQ(routes.cur, (uint8_t)18);
  CHECK_EQ(forte.energy, (uint8_t)0);

  // derrota em chefe tambem debita 2
  IdleState s2;
  idleDefaults(s2);
  s2.routeLv = 20;
  trailSet(s2, 0, TRAIL_LEN - 1, 0);
  IdlePet fraco = {};
  fraco.eligible = true;
  fraco.energy = 55;
  fraco.team[0] = athleteOf(10);
  fraco.levels[0] = 1;
  const IdleFight fl = idleFightRun(s2, fraco, routes, 0, T0, 1, bs, bl);
  CHECK(fl.fought && !fl.won);
  CHECK_EQ(fl.node, NODE_LEADER);
  CHECK_EQ(routes.cur, (uint8_t)16);
  CHECK_EQ(fraco.energy, (uint8_t)55);

  // rota nova da F10-B (id 16) usa a mesma reserva de Rotas
  RouteProg rp = {};
  IdlePet eq = equipe(30);
  const IdleFight fx = idleFightRun(s, eq, routes, 0, T0, 7, bs, bl, true, 16, &rp);
  CHECK(fx.fought);
  CHECK_EQ(routes.cur, (uint8_t)14);
  CHECK_EQ(eq.energy, (uint8_t)80);
}

TEST(energy, recarga_59_59_vs_60_00_e_fracao_restante_abaixo_do_teto) {
  EnergyPool p = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
  CHECK_EQ(energyTick(p, T0 + 3599), (uint8_t)0);
  CHECK_EQ(p.cur, (uint8_t)0);
  CHECK_EQ(energyNextTickSecs(p, T0 + 3599), 1u);
  CHECK_EQ(energyWaitSecs(p, 2, T0 + 3599), 1u);

  CHECK_EQ(energyTick(p, T0 + 3600), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)2);
  CHECK_EQ(p.stamp, T0 + 3600);
  CHECK_EQ(energyWaitSecs(p, 2, T0 + 3600), 0u);

  // 1h30m depois: ganha +2 e carrega os 30 min restantes
  CHECK_EQ(energyTick(p, T0 + 3600 + 5400), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)4);
  CHECK_EQ(p.stamp, T0 + 7200);
  CHECK_EQ(energyNextTickSecs(p, T0 + 3600 + 5400), 1800u);

  // gastar abaixo do teto NAO reinicia a fracao ja decorrida
  CHECK(energySpend(p, 2, T0 + 3600 + 5400));
  CHECK_EQ(p.cur, (uint8_t)2);
  CHECK_EQ(p.stamp, T0 + 7200);
  // mais 30 min completam a hora
  CHECK_EQ(energyTick(p, T0 + 10800), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)4);
}

TEST(energy, teto_rigido_descarta_excesso_e_nova_hora_comeca_ao_gastar) {
  // Rotas em 18/20: passar 1h30m chega a 20/20 e descarta os 30m sobrando
  EnergyPool r = energyPoolInit(18, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
  CHECK_EQ(energyTick(r, T0 + 5400), (uint8_t)2);
  CHECK_EQ(r.cur, ENERGY_ROUTES_CAP);
  CHECK_EQ(r.stamp, 0u);
  CHECK_EQ(energyNextTickSecs(r, T0 + 5400), 0u);

  // ao sair de cheia em T0 + 5400, a nova hora comeca em T0 + 5400 (nao usa os 30m descartados)
  CHECK(energySpend(r, 2, T0 + 5400));
  CHECK_EQ(r.cur, (uint8_t)18);
  CHECK_EQ(r.stamp, T0 + 5400);
  CHECK_EQ(energyTick(r, T0 + 5400 + 1800), (uint8_t)0);  // +30 min: nada
  CHECK_EQ(r.cur, (uint8_t)18);
  CHECK_EQ(energyTick(r, T0 + 5400 + 3599), (uint8_t)0);  // +59:59: nada
  CHECK_EQ(energyTick(r, T0 + 5400 + 3600), (uint8_t)2);  // +60:00: encheu
  CHECK_EQ(r.cur, ENERGY_ROUTES_CAP);
  CHECK_EQ(r.stamp, 0u);

  // Lazer em 6/8 com 10 horas: teto rigido 8/8
  EnergyPool l = energyPoolInit(6, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);
  CHECK_EQ(energyTick(l, T0 + 10 * HORA), (uint8_t)2);
  CHECK_EQ(l.cur, ENERGY_LAZER_CAP);
  CHECK_EQ(l.stamp, 0u);
}

TEST(energy, falta_e_tempo_de_espera_para_rotas_e_lazer) {
  EnergyPool l = energyPoolInit(0, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);
  // Safari custa 3: com 0 precisa 2 blocos (+2 -> 2, +2 -> 4 >= 3) = 7200 s
  CHECK_EQ(energyMissing(l, ENERGY_LAZER_SAFARI_COST), (uint8_t)3);
  CHECK_EQ(energyWaitSecs(l, ENERGY_LAZER_SAFARI_COST, T0), 2 * HORA);
  CHECK_EQ(energyWaitSecs(l, ENERGY_LAZER_SAFARI_COST, T0 + 1800), 2 * HORA - 1800);
  // com saldo 1 precisa 1 bloco (+2 -> 3 >= 3) = 3600 s
  l.cur = 1;
  CHECK_EQ(energyMissing(l, ENERGY_LAZER_SAFARI_COST), (uint8_t)2);
  CHECK_EQ(energyWaitSecs(l, ENERGY_LAZER_SAFARI_COST, T0 + 1800), 1800u);
  // Quiz custa 1: ja cabe
  CHECK_EQ(energyMissing(l, ENERGY_LAZER_QUIZ_COST), (uint8_t)0);
  CHECK_EQ(energyWaitSecs(l, ENERGY_LAZER_QUIZ_COST, T0 + 1800), 0u);
  // custo acima do teto: impossivel
  CHECK_EQ(energyWaitSecs(l, ENERGY_LAZER_CAP + 1, T0), ENERGY_WAIT_INF);
}

TEST(energy, offline_48h_e_7_dias_teto_cheio_e_zero_lutas_retroativas) {
  for (uint32_t off : {48u * HORA, 7u * DIA}) {
    EnergyState es;
    energyDefaults(es);
    es.routes = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
    es.lazer = energyPoolInit(0, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);

    IdleState s;
    idleDefaults(s);
    idleEnable(s, 0, T0);  // nextAt = T0 + 2h
    IdlePet p = equipe(30);
    const uint32_t retorno = T0 + off;

    // fluxo do boot: recarrega reservas, descarta todos os vencidos sem simular lutas
    energyTickAll(es, retorno);
    CHECK(idleDiscardOverdue(s, retorno));
    CHECK_EQ(es.routes.cur, ENERGY_ROUTES_CAP);
    CHECK_EQ(es.routes.stamp, 0u);
    CHECK_EQ(es.lazer.cur, ENERGY_LAZER_CAP);
    CHECK_EQ(es.lazer.stamp, 0u);
    CHECK_EQ(s.repFights, (uint8_t)0);
    CHECK_EQ(s.region, (uint8_t)0);  // automatico segue ligado
    CHECK(s.nextAt > retorno && s.nextAt <= retorno + IDLE_INTERVAL_S);
    CHECK_EQ(p.xpGain[0], 0u);

    // apos voltar, cabem no maximo 10 lutas seguidas sem recarga
    BattleState bs;
    BattleLog bl;
    int ok = 0;
    for (int i = 0; i < 12; ++i)
      if (idleFightRun(s, p, es.routes, 0, retorno, 50 + i, bs, bl).fought) ++ok;
    CHECK_EQ(ok, 10);
    CHECK_EQ(es.routes.cur, (uint8_t)0);
  }
}

TEST(energy, relogio_invalido_retrocesso_salto_suspeito_e_fuso) {
  // relogio invalido (0): nao da pontos nem ancora
  EnergyPool p = energyPoolInit(10, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  CHECK_EQ(energyTick(p, 0), (uint8_t)0);
  CHECK_EQ(p.cur, (uint8_t)10);
  CHECK_EQ(p.stamp, 0u);

  // ancora em T0
  CHECK_EQ(energyTick(p, T0), (uint8_t)0);
  CHECK_EQ(p.stamp, T0);

  // retrocesso (-2h) e volta para T0: zero pontos em ambos
  CHECK_EQ(energyTick(p, T0 - 2 * HORA), (uint8_t)0);
  CHECK_EQ(p.cur, (uint8_t)10);
  CHECK_EQ(p.stamp, T0);
  CHECK_EQ(energyTick(p, T0), (uint8_t)0);
  CHECK_EQ(p.cur, (uint8_t)10);
  // 1h legitima apos T0 funciona normalmente
  CHECK_EQ(energyTick(p, T0 + HORA), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)12);

  // salto suspeito (> 30 dias): nao da recarga retroativa sem revalidar
  const uint32_t salto = p.stamp + ENERGY_JUMP_MAX_S + 5 * DIA;
  CHECK(energyJumpSuspicious(p, salto));
  CHECK_EQ(energyTick(p, salto), (uint8_t)0);
  CHECK_EQ(p.cur, (uint8_t)12);
  CHECK_EQ(energyTick(p, salto + HORA), (uint8_t)0);  // ainda sem revalidar
  CHECK_EQ(p.cur, (uint8_t)12);
  // revalidado explicitamente: retoma a contagem a partir de agora, sem credito retroativo
  energyRevalidate(p, salto);
  CHECK_EQ(p.cur, (uint8_t)12);
  CHECK(!energyJumpSuspicious(p, salto));
  CHECK_EQ(energyTick(p, salto + HORA), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)14);

  // mudanca de fuso (+3h e -5h): nao altera saldo nem a fracao da hora
  const uint32_t agora = salto + HORA + 1200;  // 20 min decorridos (faltam 40 min)
  CHECK_EQ(energyNextTickSecs(p, agora), 2400u);
  energyRebase(p, agora, agora + 3 * HORA);
  CHECK_EQ(p.cur, (uint8_t)14);
  CHECK_EQ(energyTick(p, agora + 3 * HORA), (uint8_t)0);
  CHECK_EQ(energyNextTickSecs(p, agora + 3 * HORA), 2400u);
  energyRebase(p, agora + 3 * HORA, agora - 5 * HORA);
  CHECK_EQ(p.cur, (uint8_t)14);
  CHECK_EQ(energyTick(p, agora - 5 * HORA), (uint8_t)0);
  CHECK_EQ(energyNextTickSecs(p, agora - 5 * HORA), 2400u);
  CHECK_EQ(energyTick(p, agora - 5 * HORA + 2400), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)16);
}

TEST(energy, tempo_monotonico_sem_rtc_e_transicao_para_rtc) {
  EnergyPool p = energyPoolInit(10, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, 0);
  uint32_t acc = 0;
  CHECK_EQ(energyTickMono(p, 3599, acc), (uint8_t)0);
  CHECK_EQ(p.cur, (uint8_t)10);
  CHECK_EQ(energyNextTickSecsMono(p, acc), 1u);
  CHECK_EQ(energyTickMono(p, 1, acc), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)12);
  CHECK_EQ(acc, 0u);

  // acumula 25 min no monotonico e faz transicao para RTC validado (sem dar pontos extras)
  CHECK_EQ(energyTickMono(p, 1500, acc), (uint8_t)0);
  energyRevalidate(p, T0, acc);
  acc = 0;
  CHECK_EQ(p.cur, (uint8_t)12);
  CHECK_EQ(energyNextTickSecs(p, T0), 2100u);  // restam 35 min
  CHECK_EQ(energyTick(p, T0 + 2099), (uint8_t)0);
  CHECK_EQ(energyTick(p, T0 + 2100), (uint8_t)2);
  CHECK_EQ(p.cur, (uint8_t)14);

  // teto rigido no modo monotonico zera acumulador
  p.cur = 18;
  CHECK_EQ(energyTickMono(p, 5400, acc), (uint8_t)2);
  CHECK_EQ(p.cur, ENERGY_ROUTES_CAP);
  CHECK_EQ(acc, 0u);
}

TEST(energy, blob_versionado_migracao_save_antigo_e_persistencia_nvs) {
  CHECK_EQ(sizeof(EnergyPool), (size_t)8);
  CHECK_EQ(sizeof(EnergyState), (size_t)20);

  // save antigo (blob ausente): migra com 10/20 e 8/8
  EnergyState st;
  bool migrated = false;
  CHECK(!energyLoadBlob(st, nullptr, 0, &migrated));
  CHECK(migrated);
  CHECK_EQ(st.routes.cur, ENERGY_ROUTES_INIT);
  CHECK_EQ(st.lazer.cur, ENERGY_LAZER_INIT);

  // round-trip preserva saldo e stamp sem zerar nem reabastecer no reinicio
  energyTickAll(st, T0);
  CHECK(energySpend(st.routes, 4, T0));  // 10 -> 6
  CHECK(energySpend(st.lazer, 3, T0));   // 8 -> 5, stamp = T0
  uint8_t blob[sizeof(EnergyState)] = {};
  CHECK_EQ(energySaveBlob(st, blob, sizeof(blob)), sizeof(EnergyState));

  EnergyState loaded;
  CHECK(energyLoadBlob(loaded, blob, sizeof(blob), &migrated));
  CHECK(!migrated);
  CHECK_EQ(loaded.routes.cur, (uint8_t)6);
  CHECK_EQ(loaded.routes.stamp, T0);
  CHECK_EQ(loaded.lazer.cur, (uint8_t)5);
  CHECK_EQ(loaded.lazer.stamp, T0);

  // versao errada, tamanho errado, saldo acima do teto ou padding sujo sao rejeitados
  uint8_t bad[sizeof(EnergyState)];
  memcpy(bad, blob, sizeof(bad));
  bad[0] = 99;  // ver invalida
  CHECK(!energyLoadBlob(loaded, bad, sizeof(bad), &migrated));
  CHECK(migrated);
  CHECK(!energyLoadBlob(loaded, blob, sizeof(blob) - 1, &migrated));
  CHECK(migrated);

  EnergyState over = st;
  over.routes.cur = ENERGY_ROUTES_CAP + 1;
  CHECK(!energyValid(over));
  over = st;
  over.lazer.cap = 12;
  CHECK(!energyValid(over));
  over = st;
  over.pad = 1;
  CHECK(!energyValid(over));

  // NVS mock: migra uma vez sem tocar em "tpidle"/"st" nem em "tamapoke"
  mockNvsReset();
  {
    Preferences tp;
    tp.begin("tamapoke", false);
    tp.putInt("pts", 777);
    tp.end();
    Preferences id;
    id.begin(ENERGY_NVS_NS, false);
    IdleState oldIdle;
    idleDefaults(oldIdle);
    trailSet(oldIdle, 0, 5, 2);
    id.putBytes("st", &oldIdle, sizeof(oldIdle));
    id.end();
  }
  // primeira leitura: chave "en" ausente -> migra e grava
  {
    Preferences id;
    CHECK(id.begin(ENERGY_NVS_NS, true));
    CHECK(!id.isKey(ENERGY_NVS_KEY));
    id.end();

    EnergyState e1;
    CHECK(!energyLoadBlob(e1, nullptr, 0, &migrated));
    CHECK(migrated);
    energyTickAll(e1, T0);
    energySpend(e1.routes, 2, T0);  // 10 -> 8
    uint8_t b[sizeof(EnergyState)];
    energySaveBlob(e1, b, sizeof(b));
    CHECK(id.begin(ENERGY_NVS_NS, false));
    CHECK_EQ(id.putBytes(ENERGY_NVS_KEY, b, sizeof(b)), sizeof(b));
    id.end();
  }
  // segunda leitura: carrega saldo gravado e preserva dados do pet e da trilha
  {
    Preferences id;
    CHECK(id.begin(ENERGY_NVS_NS, true));
    CHECK(id.isKey(ENERGY_NVS_KEY));
    uint8_t b[sizeof(EnergyState)] = {};
    CHECK_EQ(id.getBytes(ENERGY_NVS_KEY, b, sizeof(b)), sizeof(b));
    EnergyState e2;
    CHECK(energyLoadBlob(e2, b, sizeof(b), &migrated));
    CHECK(!migrated);
    CHECK_EQ(e2.routes.cur, (uint8_t)8);
    CHECK_EQ(e2.lazer.cur, (uint8_t)8);

    IdleState chkIdle = {};
    CHECK_EQ(id.getBytes("st", &chkIdle, sizeof(chkIdle)), sizeof(chkIdle));
    CHECK_EQ(trailNode(chkIdle, 0), (uint8_t)5);
    CHECK_EQ(trailLap(chkIdle, 0), (uint8_t)2);
    id.end();

    Preferences tp;
    CHECK(tp.begin("tamapoke", true));
    CHECK_EQ(tp.getInt("pts", 0), 777);
    tp.end();
  }
}

// ---------- F10-C.3: Lazer (custos, saldo insuficiente, debito unico, rollback e independencia) ----------

TEST(energy, lazer_custos_por_atividade_e_reservas_independentes) {
  CHECK_EQ(funEnergyCost(FUN_QUIZ), ENERGY_LAZER_QUIZ_COST);
  CHECK_EQ(funEnergyCost(FUN_QUIZ), (uint8_t)1);
  CHECK_EQ(funEnergyCost(FUN_COOK), ENERGY_LAZER_COOK_COST);
  CHECK_EQ(funEnergyCost(FUN_COOK), (uint8_t)2);
  CHECK_EQ(funEnergyCost(FUN_DOJO), ENERGY_LAZER_DOJO_COST);
  CHECK_EQ(funEnergyCost(FUN_DOJO), (uint8_t)2);
  CHECK_EQ(funEnergyCost(FUN_SAFARI), ENERGY_LAZER_SAFARI_COST);
  CHECK_EQ(funEnergyCost(FUN_SAFARI), (uint8_t)3);
  // atividades antigas por tipo e indices fora de faixa nao debitam da reserva de Lazer
  CHECK_EQ(funEnergyCost(FUN_GARDEN), (uint8_t)0);
  CHECK_EQ(funEnergyCost(FUN_FISH), (uint8_t)0);
  CHECK_EQ(funEnergyCost(FUN_MINE), (uint8_t)0);
  CHECK_EQ(funEnergyCost(FUN_QUEST), (uint8_t)0);
  CHECK_EQ(funEnergyCost(FUN_COUNT), (uint8_t)0);

  EnergyState st;
  energyDefaults(st);
  energyTickAll(st, T0);
  const EnergyPool rotasAntes = st.routes;

  // fazer as 4 atividades (1+2+2+3 = 8) zera o Lazer e nao altera Rotas
  uint32_t seq = 0;
  LazerSession sess = {};
  int saves = 0;
  auto saveOk = [&]() { ++saves; return true; };
  const uint8_t acts[4] = { FUN_QUIZ, FUN_COOK, FUN_DOJO, FUN_SAFARI };
  const uint8_t esp[4]  = { 7, 5, 3, 0 };
  for (int i = 0; i < 4; ++i) {
    lazerSessionBegin(sess, seq);
    CHECK_EQ((int)lazerSessionCharge(sess, st.lazer, acts[i], T0, saveOk), (int)LZ_COMMIT_OK);
    CHECK_EQ(st.lazer.cur, esp[i]);
    CHECK_EQ(memcmp(&st.routes, &rotasAntes, sizeof(EnergyPool)), 0);
  }
  CHECK_EQ(saves, 4);
  CHECK_EQ(st.lazer.cur, (uint8_t)0);
  CHECK_EQ(st.lazer.stamp, T0);  // saiu de cheia na 1a atividade (Quiz)

  // gastar em Rotas nao altera Lazer
  CHECK(energySpend(st.routes, ENERGY_ROUTE_FIGHT_COST, T0));
  CHECK_EQ(st.routes.cur, (uint8_t)8);
  CHECK_EQ(st.lazer.cur, (uint8_t)0);
}

TEST(energy, lazer_saldo_insuficiente_nao_debita_e_informa_espera) {
  EnergyPool lz = energyPoolInit(2, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);
  uint32_t seq = 0;
  LazerSession sess = {};
  int saves = 0;
  auto saveOk = [&]() { ++saves; return true; };

  // Safari custa 3: saldo 2 e insuficiente -> nao debita nem salva
  lazerSessionBegin(sess, seq);
  CHECK_EQ((int)lazerSessionCharge(sess, lz, FUN_SAFARI, T0 + 600, saveOk), (int)LZ_COMMIT_NO_ENERGY);
  CHECK_EQ(lz.cur, (uint8_t)2);
  CHECK_EQ(lz.stamp, T0);
  CHECK_EQ(saves, 0);
  CHECK_EQ(sess.committed, 0u);
  CHECK_EQ(energyMissing(lz, funEnergyCost(FUN_SAFARI)), (uint8_t)1);
  CHECK_EQ(energyWaitSecs(lz, funEnergyCost(FUN_SAFARI), T0 + 600), 3000u);

  // Dojo custa 2: com saldo 2 cabe
  CHECK_EQ((int)lazerSessionCharge(sess, lz, FUN_DOJO, T0 + 600, saveOk), (int)LZ_COMMIT_OK);
  CHECK_EQ(lz.cur, (uint8_t)0);
  CHECK_EQ(saves, 1);

  // Quiz custa 1: com saldo 0 nao cabe
  lazerSessionBegin(sess, seq);
  CHECK_EQ((int)lazerSessionCharge(sess, lz, FUN_QUIZ, T0 + 600, saveOk), (int)LZ_COMMIT_NO_ENERGY);
  CHECK_EQ(lz.cur, (uint8_t)0);
  CHECK_EQ(saves, 1);
}

TEST(energy, lazer_debito_unico_toque_duplicado_e_rollback_em_falha_de_save) {
  EnergyPool lz = energyPoolInit(ENERGY_LAZER_CAP, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, 0);
  uint32_t seq = 0;
  LazerSession sess = {};
  int saves = 0;
  bool allowSave = false;
  auto saveDyn = [&]() { ++saves; return allowSave; };

  // 1) falha de energySave(): faz rollback total, nao debita e nao marca sessao como paga
  lazerSessionBegin(sess, seq);
  bool wasFull = false;
  EnergyPool backup = {};
  CHECK_EQ((int)lazerSessionCharge(sess, lz, FUN_COOK, T0, saveDyn, &wasFull, &backup),
           (int)LZ_COMMIT_SAVE_ERR);
  CHECK_EQ(lz.cur, ENERGY_LAZER_CAP);
  CHECK_EQ(lz.stamp, 0u);
  CHECK_EQ(sess.committed, 0u);
  CHECK_EQ(saves, 1);

  // 2) nova tentativa com gravacao ok debita uma vez; segundo toque na mesma sessao e ignorado
  allowSave = true;
  CHECK_EQ((int)lazerSessionCharge(sess, lz, FUN_COOK, T0, saveDyn, &wasFull, &backup),
           (int)LZ_COMMIT_OK);
  CHECK(wasFull);
  CHECK_EQ(lz.cur, (uint8_t)6);
  CHECK_EQ(lz.stamp, T0);
  CHECK_EQ(saves, 2);

  // toque duplicado na mesma sessao -> LZ_COMMIT_DUP, sem debitar nem gravar de novo
  CHECK_EQ((int)lazerSessionCharge(sess, lz, FUN_COOK, T0, saveDyn), (int)LZ_COMMIT_DUP);
  CHECK_EQ(lz.cur, (uint8_t)6);
  CHECK_EQ(saves, 2);

  // 3) falha externa apos save (ex: SD falhou no Dojo/Safari): rollback restaura saldo e ancora
  lazerSessionRollback(sess, lz, backup, saveDyn);
  CHECK_EQ(lz.cur, ENERGY_LAZER_CAP);
  CHECK_EQ(lz.stamp, 0u);
  CHECK_EQ(sess.committed, 0u);
  CHECK_EQ(saves, 3);
}

// ---------- F10-C.6: cobertura complementar (automatica futura, sem RTC, reinicio, backup, dupla/falha) ----------

TEST(energy, offline_7d_varios_vencidos_so_proximo_horario_futuro_aciona_automatica) {
  for (uint32_t off : {48u * HORA, 7u * DIA}) {
    EnergyState es;
    energyDefaults(es);
    es.routes = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
    es.lazer = energyPoolInit(0, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);

    IdleState s;
    idleDefaults(s);
    idleEnable(s, 0, T0);  // varios horarios vencidos entre T0+2h e T0+off
    IdlePet p = equipe(30);
    // volta no meio de um intervalo (ex.: +45 min apos a ultima hora par) para testar espera ate o proximo futuro
    const uint32_t retorno = T0 + off + 2700u;

    energyTickAll(es, retorno);
    CHECK(idleDiscardOverdue(s, retorno));
    CHECK_EQ(es.routes.cur, ENERGY_ROUTES_CAP);
    CHECK_EQ(es.lazer.cur, ENERGY_LAZER_CAP);
    CHECK_EQ(s.repFights, (uint8_t)0);
    CHECK(s.nextAt > retorno && s.nextAt <= retorno + IDLE_INTERVAL_S);
    const uint32_t proximoFuturo = s.nextAt;

    // antes do proximo horario futuro, a automatica NAO dispara nem gasta energia
    uint32_t pts = 0;
    CHECK_EQ(idleAdvance(s, p, es.routes, retorno, &pts), (uint16_t)0);
    CHECK_EQ(idleAdvance(s, p, es.routes, proximoFuturo - 1u, &pts), (uint16_t)0);
    CHECK_EQ(s.repFights, (uint8_t)0);
    CHECK_EQ(es.routes.cur, ENERGY_ROUTES_CAP);
    CHECK_EQ(es.lazer.cur, ENERGY_LAZER_CAP);
    CHECK_EQ(s.nextAt, proximoFuturo);

    // somente no proximo horario futuro a automatica aciona 1 luta e debita 2 de Rotas (Lazer intacto)
    CHECK_EQ(idleAdvance(s, p, es.routes, proximoFuturo, &pts), (uint16_t)1);
    CHECK_EQ(s.repFights, (uint8_t)1);
    CHECK_EQ(es.routes.cur, (uint8_t)(ENERGY_ROUTES_CAP - ENERGY_ROUTE_FIGHT_COST));
    CHECK_EQ(es.routes.stamp, proximoFuturo);
    CHECK_EQ(es.lazer.cur, ENERGY_LAZER_CAP);
    CHECK_EQ(p.energy, (uint8_t)80);
    CHECK_EQ(s.nextAt, proximoFuturo + IDLE_INTERVAL_S);
  }
}

TEST(energy, offline_sem_hora_valida_nao_concede_recarga_ate_revalidar) {
  EnergyState es;
  energyDefaults(es);
  es.routes = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
  es.lazer = energyPoolInit(0, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);

  // boot sem RTC valido (now == 0): nenhuma recarga offline e concedida
  CHECK_EQ(energyTickAll(es, 0), (uint8_t)0);
  CHECK_EQ(es.routes.cur, (uint8_t)0);
  CHECK_EQ(es.lazer.cur, (uint8_t)0);

  // ligada por 30 min sem hora de parede (apenas tempo monotonico): ainda 0 pontos ganhos
  uint32_t monoR = 0, monoL = 0;
  CHECK_EQ(energyTickMono(es.routes, 1800u, monoR), (uint8_t)0);
  CHECK_EQ(energyTickMono(es.lazer, 1800u, monoL), (uint8_t)0);
  CHECK_EQ(es.routes.cur, (uint8_t)0);
  CHECK_EQ(es.lazer.cur, (uint8_t)0);

  // apos 48h offline, revalida explicitamente com RTC valido: ZERO recarga retroativa do tempo offline,
  // preservando apenas os 30 min monotonicos ja cumpridos com a placa ligada
  const uint32_t agoraValido = T0 + 48u * HORA;
  energyRevalidateAll(es, agoraValido, monoR, monoL);
  monoR = monoL = 0;
  CHECK_EQ(es.routes.cur, (uint8_t)0);
  CHECK_EQ(es.lazer.cur, (uint8_t)0);
  CHECK_EQ(energyNextTickSecs(es.routes, agoraValido), 1800u);
  CHECK_EQ(energyNextTickSecs(es.lazer, agoraValido), 1800u);

  // 29:59 depois ainda nada; 30:00 depois completa a hora e concede +2 em cada reserva
  CHECK_EQ(energyTickAll(es, agoraValido + 1799u), (uint8_t)0);
  CHECK_EQ(es.routes.cur, (uint8_t)0);
  CHECK_EQ(es.lazer.cur, (uint8_t)0);
  CHECK_EQ(energyTickAll(es, agoraValido + 1800u), (uint8_t)4);
  CHECK_EQ(es.routes.cur, (uint8_t)2);
  CHECK_EQ(es.lazer.cur, (uint8_t)2);
}

TEST(energy, reinicio_nao_zera_nem_reabastece_e_preserva_fracao_da_hora) {
  mockNvsReset();

  // Caso A: saldo parcial com fracoes diferentes em Rotas e Lazer
  {
    EnergyState st;
    energyDefaults(st);
    st.routes = energyPoolInit(6, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
    st.lazer = energyPoolInit(5, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0 - 900u);
    uint8_t buf[sizeof(EnergyState)];
    CHECK_EQ(energySaveBlob(st, buf, sizeof(buf)), sizeof(EnergyState));
    Preferences p;
    CHECK(p.begin(ENERGY_NVS_NS, false));
    CHECK_EQ(p.putBytes(ENERGY_NVS_KEY, buf, sizeof(buf)), sizeof(buf));
    p.end();
  }
  // reinicio 25 min apos T0: nao zera, nao volta aos saldos iniciais (10/20, 8/8) e preserva fracoes
  {
    Preferences p;
    CHECK(p.begin(ENERGY_NVS_NS, true));
    uint8_t buf[sizeof(EnergyState)] = {};
    CHECK_EQ(p.getBytes(ENERGY_NVS_KEY, buf, sizeof(buf)), sizeof(buf));
    p.end();
    EnergyState loaded;
    bool migrated = true;
    CHECK(energyLoadBlob(loaded, buf, sizeof(buf), &migrated));
    CHECK(!migrated);
    const uint32_t tBoot = T0 + 1500u;  // +25 min em Rotas (faltam 35 min), +40 min em Lazer (faltam 20 min)
    CHECK_EQ(energyTickAll(loaded, tBoot), (uint8_t)0);
    CHECK_EQ(loaded.routes.cur, (uint8_t)6);
    CHECK_EQ(loaded.lazer.cur, (uint8_t)5);
    CHECK_EQ(energyNextTickSecs(loaded.routes, tBoot), 2100u);
    CHECK_EQ(energyNextTickSecs(loaded.lazer, tBoot), 1200u);
  }

  // Caso B: reinicio com reservas zeradas (59:59 -> continua 0/20 e 0/8; 60:00 -> +2 em cada)
  {
    EnergyState st;
    energyDefaults(st);
    st.routes = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
    st.lazer = energyPoolInit(0, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);
    uint8_t buf[sizeof(EnergyState)];
    CHECK_EQ(energySaveBlob(st, buf, sizeof(buf)), sizeof(EnergyState));
    Preferences p;
    CHECK(p.begin(ENERGY_NVS_NS, false));
    CHECK_EQ(p.putBytes(ENERGY_NVS_KEY, buf, sizeof(buf)), sizeof(buf));
    p.end();
  }
  {
    Preferences p;
    CHECK(p.begin(ENERGY_NVS_NS, true));
    uint8_t buf[sizeof(EnergyState)] = {};
    CHECK_EQ(p.getBytes(ENERGY_NVS_KEY, buf, sizeof(buf)), sizeof(buf));
    p.end();
    EnergyState loaded;
    CHECK(energyLoadBlob(loaded, buf, sizeof(buf)));
    CHECK_EQ(energyTickAll(loaded, T0 + 3599u), (uint8_t)0);
    CHECK_EQ(loaded.routes.cur, (uint8_t)0);
    CHECK_EQ(loaded.lazer.cur, (uint8_t)0);
    CHECK_EQ(energyTickAll(loaded, T0 + 3600u), (uint8_t)4);
    CHECK_EQ(loaded.routes.cur, (uint8_t)2);
    CHECK_EQ(loaded.lazer.cur, (uint8_t)2);
  }
}

TEST(energy, backup_restauracao_com_e_sem_chave_en_preserva_pet_fazenda_e_progresso) {
  // Simula o escopo de backup.cpp: namespaces "tamapoke" (pet/fazenda), "tpidle" (st/rp/rt/en) e "tpteam".
  mockNvsReset();

  // Estado inicial completo a ser salvo no backup (com "en")
  uint8_t farmRegOrig[TEAM_REG_BYTES] = {};
  farmRegOrig[0] = 0x55;
  farmRegOrig[3] = 0xA2;
  IdleState idleOrig;
  idleDefaults(idleOrig);
  trailSet(idleOrig, 0, 6, 2);
  RouteProg rpOrig = {};
  rpOrig.trail[0] = (uint8_t)((1u << 4) | 4u);  // rota 16, no 5, volta 1
  int16_t rtOrig[2] = {25, 6};
  EnergyState enOrig;
  energyDefaults(enOrig);
  enOrig.routes = energyPoolInit(12, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
  enOrig.lazer = energyPoolInit(3, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0 + 600u);
  uint8_t enBlobOrig[sizeof(EnergyState)];
  CHECK_EQ(energySaveBlob(enOrig, enBlobOrig, sizeof(enBlobOrig)), sizeof(EnergyState));

  // Parte 1: grava estado completo, faz "backup" em memoria, modifica o NVS vivo e restaura
  {
    Preferences tp, id;
    CHECK(tp.begin("tamapoke", false));
    tp.putInt("pts", 500);
    tp.putBytes("freg", farmRegOrig, sizeof(farmRegOrig));
    tp.end();
    CHECK(id.begin(ENERGY_NVS_NS, false));
    id.putBytes("st", &idleOrig, sizeof(idleOrig));
    id.putBytes("rp", &rpOrig, sizeof(rpOrig));
    id.putBytes("rt", rtOrig, sizeof(rtOrig));
    id.putBytes(ENERGY_NVS_KEY, enBlobOrig, sizeof(enBlobOrig));
    id.end();
  }
  // altera o estado vivo (como se o jogador tivesse gasto mais energia e mudado pontos)
  {
    EnergyState enDepois = enOrig;
    CHECK(energySpend(enDepois.routes, 8, T0));  // 12 -> 4
    CHECK(energySpend(enDepois.lazer, 2, T0));   // 3 -> 1
    uint8_t b[sizeof(EnergyState)];
    energySaveBlob(enDepois, b, sizeof(b));
    Preferences tp, id;
    CHECK(tp.begin("tamapoke", false));
    tp.putInt("pts", 120);
    tp.end();
    CHECK(id.begin(ENERGY_NVS_NS, false));
    id.putBytes(ENERGY_NVS_KEY, b, sizeof(b));
    id.end();
  }
  // restaura o backup (apaga namespaces e reescreve todas as entradas, inclusive "tpidle"/"en")
  mockNvsReset();
  {
    Preferences tp, id;
    CHECK(tp.begin("tamapoke", false));
    tp.putInt("pts", 500);
    tp.putBytes("freg", farmRegOrig, sizeof(farmRegOrig));
    tp.end();
    CHECK(id.begin(ENERGY_NVS_NS, false));
    id.putBytes("st", &idleOrig, sizeof(idleOrig));
    id.putBytes("rp", &rpOrig, sizeof(rpOrig));
    id.putBytes("rt", rtOrig, sizeof(rtOrig));
    id.putBytes(ENERGY_NVS_KEY, enBlobOrig, sizeof(enBlobOrig));
    id.end();
  }
  {
    Preferences tp, id;
    CHECK(id.begin(ENERGY_NVS_NS, true));
    uint8_t b[sizeof(EnergyState)] = {};
    CHECK_EQ(id.getBytes(ENERGY_NVS_KEY, b, sizeof(b)), sizeof(b));
    EnergyState restored;
    bool migrated = true;
    CHECK(energyLoadBlob(restored, b, sizeof(b), &migrated));
    CHECK(!migrated);
    CHECK_EQ(restored.routes.cur, (uint8_t)12);
    CHECK_EQ(restored.routes.stamp, T0);
    CHECK_EQ(restored.lazer.cur, (uint8_t)3);
    CHECK_EQ(restored.lazer.stamp, T0 + 600u);
    IdleState stChk = {};
    RouteProg rpChk = {};
    int16_t rtChk[2] = {};
    CHECK_EQ(id.getBytes("st", &stChk, sizeof(stChk)), sizeof(stChk));
    CHECK_EQ(id.getBytes("rp", &rpChk, sizeof(rpChk)), sizeof(rpChk));
    CHECK_EQ(id.getBytes("rt", rtChk, sizeof(rtChk)), sizeof(rtChk));
    CHECK_EQ(memcmp(&stChk, &idleOrig, sizeof(idleOrig)), 0);
    CHECK_EQ(memcmp(&rpChk, &rpOrig, sizeof(rpOrig)), 0);
    CHECK_EQ(rtChk[0], (int16_t)25);
    CHECK_EQ(rtChk[1], (int16_t)6);
    id.end();

    CHECK(tp.begin("tamapoke", true));
    CHECK_EQ(tp.getInt("pts", 0), 500);
    uint8_t fregChk[TEAM_REG_BYTES] = {};
    CHECK_EQ(tp.getBytes("freg", fregChk, sizeof(fregChk)), sizeof(fregChk));
    CHECK_EQ(memcmp(fregChk, farmRegOrig, sizeof(farmRegOrig)), 0);
    tp.end();
  }

  // Parte 2: backup antigo SEM a chave "en" -> migra uma unica vez (10/20 e 8/8) sem tocar pet/fazenda/progresso
  mockNvsReset();
  {
    Preferences tp, id;
    CHECK(tp.begin("tamapoke", false));
    tp.putInt("pts", 500);
    tp.putBytes("freg", farmRegOrig, sizeof(farmRegOrig));
    tp.end();
    CHECK(id.begin(ENERGY_NVS_NS, false));
    id.putBytes("st", &idleOrig, sizeof(idleOrig));
    id.putBytes("rp", &rpOrig, sizeof(rpOrig));
    id.putBytes("rt", rtOrig, sizeof(rtOrig));
    // propositalmente SEM chave "en"
    id.end();
  }
  {
    Preferences id;
    CHECK(id.begin(ENERGY_NVS_NS, true));
    CHECK(!id.isKey(ENERGY_NVS_KEY));
    id.end();

    EnergyState mig;
    bool migrated = false;
    CHECK(!energyLoadBlob(mig, nullptr, 0, &migrated));
    CHECK(migrated);
    CHECK_EQ(mig.routes.cur, ENERGY_ROUTES_INIT);  // 10/20
    CHECK_EQ(mig.lazer.cur, ENERGY_LAZER_INIT);    // 8/8
    // gasta uma vez e persiste (migracao unica)
    CHECK(energySpend(mig.routes, 2, T0));  // 10 -> 8
    CHECK(energySpend(mig.lazer, 3, T0));   // 8 -> 5
    uint8_t b[sizeof(EnergyState)];
    CHECK_EQ(energySaveBlob(mig, b, sizeof(b)), sizeof(b));
    CHECK(id.begin(ENERGY_NVS_NS, false));
    CHECK_EQ(id.putBytes(ENERGY_NVS_KEY, b, sizeof(b)), sizeof(b));
    id.end();
  }
  // boot seguinte: carrega 8/20 e 5/8 sem re-migrar; pet, fazenda, trilha, rotas 10-B e time intactos
  {
    Preferences tp, id;
    CHECK(id.begin(ENERGY_NVS_NS, true));
    uint8_t b[sizeof(EnergyState)] = {};
    CHECK_EQ(id.getBytes(ENERGY_NVS_KEY, b, sizeof(b)), sizeof(b));
    EnergyState after;
    bool migrated = true;
    CHECK(energyLoadBlob(after, b, sizeof(b), &migrated));
    CHECK(!migrated);
    CHECK_EQ(after.routes.cur, (uint8_t)8);
    CHECK_EQ(after.lazer.cur, (uint8_t)5);
    IdleState stChk = {};
    RouteProg rpChk = {};
    int16_t rtChk[2] = {};
    CHECK_EQ(id.getBytes("st", &stChk, sizeof(stChk)), sizeof(stChk));
    CHECK_EQ(id.getBytes("rp", &rpChk, sizeof(rpChk)), sizeof(rpChk));
    CHECK_EQ(id.getBytes("rt", rtChk, sizeof(rtChk)), sizeof(rtChk));
    CHECK_EQ(memcmp(&stChk, &idleOrig, sizeof(idleOrig)), 0);
    CHECK_EQ(memcmp(&rpChk, &rpOrig, sizeof(rpOrig)), 0);
    CHECK_EQ(rtChk[0], (int16_t)25);
    CHECK_EQ(rtChk[1], (int16_t)6);
    id.end();

    CHECK(tp.begin("tamapoke", true));
    CHECK_EQ(tp.getInt("pts", 0), 500);
    uint8_t fregChk[TEAM_REG_BYTES] = {};
    CHECK_EQ(tp.getBytes("freg", fregChk, sizeof(fregChk)), sizeof(fregChk));
    CHECK_EQ(memcmp(fregChk, farmRegOrig, sizeof(farmRegOrig)), 0);
    tp.end();
  }
}

TEST(energy, confirmacao_dupla_todas_atividades_lazer_e_falha_save_em_rotas) {
  // 1) Lazer: confirmacao dupla/toque duplicado em Quiz (1), Cook (2), Dojo (2) e Safari (3)
  EnergyPool lz = energyPoolInit(ENERGY_LAZER_CAP, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, 0);
  uint32_t seq = 0;
  LazerSession sess = {};
  int saves = 0;
  auto saveOk = [&]() { ++saves; return true; };
  const uint8_t acts[4] = { FUN_QUIZ, FUN_COOK, FUN_DOJO, FUN_SAFARI };
  const uint8_t expectedBal[4] = { 7, 5, 3, 0 };
  for (int i = 0; i < 4; ++i) {
    lazerSessionBegin(sess, seq);
    CHECK_EQ((int)lazerSessionCharge(sess, lz, acts[i], T0, saveOk), (int)LZ_COMMIT_OK);
    CHECK_EQ(lz.cur, expectedBal[i]);
    CHECK_EQ(saves, i + 1);
    // dois toques duplicados na mesma sessao: nao cobra nem grava de novo
    CHECK_EQ((int)lazerSessionCharge(sess, lz, acts[i], T0, saveOk), (int)LZ_COMMIT_DUP);
    CHECK_EQ((int)lazerSessionCharge(sess, lz, acts[i], T0, saveOk), (int)LZ_COMMIT_DUP);
    CHECK_EQ(lz.cur, expectedBal[i]);
    CHECK_EQ(saves, i + 1);
  }

  // 2) Rotas: falha de gravacao (energySave retorna false) desfaz debito e nao avanca trilha nem rota 10-B
  EnergyPool routes = energyPoolInit(10, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
  IdleState gIdleSim;
  idleDefaults(gIdleSim);
  RouteProg rpSim = {};
  IdlePet p = equipe(30);
  BattleState bs;
  BattleLog bl;

  auto runRouteWithSave = [&](bool saveResult, uint8_t routeId) -> bool {
    IdleState s = gIdleSim;
    const EnergyPool enSnap = routes;
    const RouteProg rpSnap = rpSim;
    const IdleFight f = idleFightRun(s, p, routes, 0, T0, 42, bs, bl, true, routeId, &rpSim);
    if (!f.fought) return false;
    if (!saveResult) {
      routes = enSnap;
      rpSim = rpSnap;
      return false;
    }
    gIdleSim = s;
    return true;
  };

  // falha de save na rota legada -> nao debita nem avanca no
  CHECK(!runRouteWithSave(false, 0xFF));
  CHECK_EQ(routes.cur, (uint8_t)10);
  CHECK_EQ(routes.stamp, T0);
  CHECK_EQ(trailNode(gIdleSim, 0), (uint8_t)0);

  // falha de save em rota nova 10-B (id 16) -> nao debita nem avanca RouteProg
  CHECK(!runRouteWithSave(false, 16));
  CHECK_EQ(routes.cur, (uint8_t)10);
  CHECK_EQ(rpSim.trail[0], (uint8_t)0);

  // gravacao ok -> debita 2 uma unica vez e avanca normalmente
  CHECK(runRouteWithSave(true, 0xFF));
  CHECK_EQ(routes.cur, (uint8_t)8);
}

TEST(energy, lazer_59_59_vs_60_00_rollback_parcial_e_auto_sem_relogio) {
  // 1) 59:59 vs 60:00 no Lazer: de 0/8 para 2/8 libera Dojo/Cook (2), Safari (3) exige mais 1h (7200s)
  EnergyPool lz = energyPoolInit(0, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0);
  CHECK_EQ(energyTick(lz, T0 + 3599u), (uint8_t)0);
  CHECK_EQ(lz.cur, (uint8_t)0);
  CHECK(!energyCanSpend(lz, funEnergyCost(FUN_QUIZ)));
  CHECK(!energyCanSpend(lz, funEnergyCost(FUN_COOK)));
  CHECK(!energyCanSpend(lz, funEnergyCost(FUN_SAFARI)));
  CHECK_EQ(energyWaitSecs(lz, funEnergyCost(FUN_COOK), T0 + 3599u), 1u);
  CHECK_EQ(energyWaitSecs(lz, funEnergyCost(FUN_SAFARI), T0 + 3599u), 3601u);

  CHECK_EQ(energyTick(lz, T0 + 3600u), (uint8_t)2);
  CHECK_EQ(lz.cur, (uint8_t)2);
  CHECK_EQ(lz.stamp, T0 + 3600u);
  CHECK(energyCanSpend(lz, funEnergyCost(FUN_COOK)));
  CHECK(!energyCanSpend(lz, funEnergyCost(FUN_SAFARI)));

  // 2) falha de save em saldo parcial preserva saldo E stamp anterior (sem zerar fracao)
  lz = energyPoolInit(5, ENERGY_LAZER_CAP, ENERGY_LAZER_REGEN, T0 - 900u);
  uint32_t seq = 0;
  LazerSession sess = {};
  lazerSessionBegin(sess, seq);
  auto saveFail = [&]() { return false; };
  CHECK_EQ((int)lazerSessionCharge(sess, lz, FUN_COOK, T0, saveFail), (int)LZ_COMMIT_SAVE_ERR);
  CHECK_EQ(lz.cur, (uint8_t)5);
  CHECK_EQ(lz.stamp, T0 - 900u);
  CHECK_EQ(sess.committed, 0u);

  // 3) idleAdvance com now == 0 (sem relogio valido) nao luta nem concede pontos/recarga
  IdleState s;
  idleDefaults(s);
  idleEnable(s, 0, T0);
  IdlePet p = equipe(30);
  EnergyPool routes = energyPoolInit(0, ENERGY_ROUTES_CAP, ENERGY_ROUTES_REGEN, T0);
  uint32_t pts = 0;
  CHECK_EQ(idleAdvance(s, p, routes, 0, &pts, true), (uint16_t)0);
  CHECK_EQ(routes.cur, (uint8_t)0);
  CHECK_EQ(pts, 0u);
  CHECK_EQ(s.repFights, (uint8_t)0);
}

TEST(energy, boot_apos_mais_de_30_dias_enche_ate_o_teto_e_reancora_relogio_que_voltou) {
  EnergyPool p = energyRoutesDefault();
  p.cur = 0;
  p.stamp = 20000u * 86400u;
  const uint32_t depois = p.stamp + ENERGY_JUMP_MAX_S + 3600u;
  CHECK_EQ(energyTick(p, depois), 0);  // em marcha o salto suspeito nao recarrega...
  energyBoot(p, depois);               // ...mas no boot com RTC valido enche ate o teto (sem lutas)
  CHECK_EQ(p.cur, ENERGY_ROUTES_CAP);
  CHECK_EQ(p.stamp, 0u);
  EnergyPool q = energyLazerDefault();
  q.cur = 2;
  q.stamp = 20000u * 86400u + 5000u;
  energyBoot(q, 20000u * 86400u);  // o relogio voltou: reancora sem dar nem tirar pontos
  CHECK_EQ(q.cur, 2);
  CHECK_EQ(q.stamp, 20000u * 86400u);
  EnergyPool cheia = energyLazerDefault();
  energyBoot(cheia, 0);  // sem hora valida: nada
  CHECK_EQ(cheia.cur, ENERGY_LAZER_CAP);
}
