// Testes de F10-D.3 (logica de Escolher golpe em battle_pick.h) e F10-D.4
// (escolhas que mudam o replay deterministicamente + uso de acc, prio e pp pelo motor).
#include "framework.h"
#include "../battle_pick.h"
#include "battle_moves_en.h"
#include "../battle_replay.h"
#include <string.h>

static BMoveId mpIdx(const char* name) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (strcmp(BMOVE_NAME_EN[i], name) == 0) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconhecido: ") + name);
  return BATTLE_MOVE_STD;
}

static Athlete mpAthlete(uint16_t dex, const BMoveId moves[4]) {
  Athlete a = athleteOf(dex);
  a.geneHp = a.geneAtk = a.geneDef = a.geneSpA = a.geneSpD = a.geneSpe = 100;
  battleEncodeMoves(moves, a.moves);
  return a;
}

static bool logsDif(const BattleLog& a, const BattleLog& b) {
  return a.n != b.n || a.overflow != b.overflow || memcmp(a.ev, b.ev, a.n * sizeof(BattleEvent)) != 0;
}

static int countType(const BattleLog& log, uint8_t type) {
  int n = 0;
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == type) ++n;
  return n;
}

// ---------- F10-D.3: battle_pick.h (lista ordenada, validacao, efeitos) ----------

TEST(movepick, lista_aprendidos_e_bloqueados_ordenados_sem_repetir_outros_slots) {
  // Charmander (dex 4) nv 25 (catalogo 920): aprendidos Tackle(1), Growl(1), Ember(4), Smokescreen(8),
  // Dragon Breath(12), Fire Fang(17), Fire Spin(20), Slash(24); bloqueados: Flamethrower(30), Dragon Rush(42).
  const BMoveId cur[4] = {mpIdx("Ember"), mpIdx("Dragon Breath"), mpIdx("Fire Fang"), mpIdx("Slash")};
  const MovePickList list = battlePickBuild(4, 25, cur, 0, 0);

  // Outros slots (1, 2, 3) nao podem repetir; ficam Tackle(1), Growl(1), Ember(4, slot 0), Smokescreen(8), Fire Spin(20).
  CHECK_EQ(list.learnedCount, 5);
  CHECK(list.count >= 7);

  CHECK_EQ(list.items[0].move, mpIdx("Tackle"));
  CHECK_EQ((int)list.items[0].state, (int)MP_OK);
  CHECK_EQ((int)list.items[0].learnLv, 1);

  CHECK_EQ(list.items[1].move, mpIdx("Growl"));
  CHECK_EQ((int)list.items[1].state, (int)MP_OK);
  CHECK_EQ((int)list.items[1].learnLv, 1);

  CHECK_EQ(list.items[2].move, mpIdx("Ember"));
  CHECK_EQ((int)list.items[2].state, (int)MP_EQUIPPED);
  CHECK_EQ((int)list.items[2].learnLv, 4);

  CHECK_EQ(list.items[3].move, mpIdx("Smokescreen"));
  CHECK_EQ((int)list.items[3].state, (int)MP_OK);
  CHECK_EQ((int)list.items[3].learnLv, 8);

  CHECK_EQ(list.items[4].move, mpIdx("Fire Spin"));
  CHECK_EQ((int)list.items[4].state, (int)MP_OK);
  CHECK_EQ((int)list.items[4].learnLv, 20);

  CHECK_EQ(list.items[5].move, mpIdx("Flamethrower"));
  CHECK_EQ((int)list.items[5].state, (int)MP_LOCKED);
  CHECK_EQ((int)list.items[5].learnLv, 30);

  CHECK_EQ(list.items[6].move, mpIdx("Dragon Rush"));
  CHECK_EQ((int)list.items[6].state, (int)MP_LOCKED);
  CHECK_EQ((int)list.items[6].learnLv, 42);

  for (int i = 0; i < list.count; ++i) {
    CHECK(list.items[i].move != cur[1]);
    CHECK(list.items[i].move != cur[2]);
    CHECK(list.items[i].move != cur[3]);
    if (i > 0 && i < list.learnedCount) CHECK(list.items[i - 1].learnLv <= list.items[i].learnLv);
    if (i > list.learnedCount) CHECK(list.items[i - 1].learnLv <= list.items[i].learnLv);
  }
}

TEST(movepick, mantem_regra_de_ao_menos_um_golpe_de_dano_e_valida_troca) {
  // Pikachu (dex 25) nv 22: Thunder Shock(1), Quick Attack(1), Thunder Wave(4), Nuzzle(12), Spark(16), Charm(20);
  // bloqueado: Thunderbolt(25).
  const BMoveId soloDmg[4] = {mpIdx("Spark"), mpIdx("Thunder Wave"), mpIdx("Charm"), BATTLE_MOVE_STD};

  // Slot 0 e o unico de dano: golpes de estado (ja em uso ou nao) nao entram no slot 0.
  const MovePickList slot0 = battlePickBuild(25, 22, soloDmg, 0, 0);
  for (int i = 0; i < slot0.learnedCount; ++i) {
    CHECK(battleIsDamageMove(slot0.items[i].move));
  }
  CHECK(!battlePickCanApply(25, 22, soloDmg, 0, mpIdx("Thunder Wave"), 0));
  CHECK(battlePickCanApply(25, 22, soloDmg, 0, mpIdx("Quick Attack"), 0));

  // Slot 3: slot 0 ja garante dano, entao golpes de estado aprendidos (se nao repetidos) podem entrar.
  BMoveId cur2[4] = {mpIdx("Spark"), mpIdx("Quick Attack"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  const MovePickList slot3 = battlePickBuild(25, 22, cur2, 3, 0);
  bool hasWave = false;
  for (int i = 0; i < slot3.learnedCount; ++i)
    if (slot3.items[i].move == mpIdx("Thunder Wave")) hasWave = true;
  CHECK(hasWave);

  // Nao aceita bloqueado nem repetido de outro slot.
  CHECK(!battlePickApply(25, 22, cur2, 3, mpIdx("Thunderbolt"), 0));
  CHECK(!battlePickApply(25, 22, cur2, 3, mpIdx("Spark"), 0));
  CHECK(battlePickApply(25, 22, cur2, 3, mpIdx("Thunder Wave"), 0));
  CHECK_EQ(cur2[3], mpIdx("Thunder Wave"));

  // Round-trip de save/resolve preserva o golpe escolhido no slot.
  BMoveId saved[4], resolved[4];
  battleEncodeMoves(cur2, saved);
  battleResolveMoves(25, 22, saved, 0, resolved);
  CHECK_EQ(resolved[0], mpIdx("Spark"));
  CHECK_EQ(resolved[1], mpIdx("Quick Attack"));
  CHECK_EQ(resolved[2], mpIdx("Thunder Wave"));
  CHECK_EQ(resolved[3], BATTLE_MOVE_STD);
}

TEST(movepick, ovo_herdado_aparece_nos_aprendidos_e_nao_duplica_nos_bloqueados) {
  // Charmander nv 5 com Flamethrower herdado via ovo (extra = idx + 1)
  const BMoveId flamethrower = mpIdx("Flamethrower");
  const BMoveId cur[4] = {mpIdx("Tackle"), mpIdx("Ember"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  const MovePickList list = battlePickBuild(4, 5, cur, 2, 0, BMoveId(flamethrower + 1));
  int hits = 0;
  for (int i = 0; i < list.count; ++i) {
    if (list.items[i].move == flamethrower) {
      ++hits;
      CHECK(i < list.learnedCount);
      CHECK_EQ((int)list.items[i].state, (int)MP_OK);
    }
  }
  CHECK_EQ(hits, 1);
}

TEST(movepick, texto_de_efeito_so_existe_para_efeitos_executados_pelo_motor) {
  // Sem efeito no motor (EFF_NONE e sem BMF_RECHARGE): STR_COUNT
  CHECK_EQ((int)battlePickEffectStr(mpIdx("Flamethrower")), (int)STR_COUNT);
  CHECK_EQ((int)battlePickEffectStr(mpIdx("Amnesia")), (int)STR_COUNT);
  CHECK_EQ((int)battlePickEffectStr(mpIdx("Aromatherapy")), (int)STR_COUNT);

  // Efeitos realmente executados em battle.h tem texto nao vazio em EN e PT
  const char* withFx[] = {
    "Blast Burn", "Fake Out", "Protect", "Thunder Wave", "Will-O-Wisp",
    "Sleep Powder", "Toxic", "Swords Dance", "Charm", "Tailwind",
    "Trick Room", "Electric Terrain", "Grassy Terrain", "Misty Terrain", "Psychic Terrain"
  };
  for (const char* name : withFx) {
    const StrId id = battlePickEffectStr(mpIdx(name));
    CHECK_MSG(id < STR_COUNT, name);
    for (Lang l : {LANG_EN, LANG_PT}) {
      gLang = l;
      CHECK(T(id) && T(id)[0] != 0);
    }
  }
  gLang = LANG_DEFAULT;
}

// ---------- F10-D.4: escolhas que mudam o replay com mesma seed ----------

TEST(movepick, mesma_seed_unico_slot_trocado_preciso_vs_forte_muda_replay_e_vencedor) {
  // Cenario 1 (preciso vs forte):
  // Charizard (6) vs Dragonite (149) com mesma seed.
  // Slot 0 = Dragon Pulse (85 pwr, 100 acc) vs Dragon Rush (100 pwr, 75 acc).
  // Primeiro prova que a IA escolhe o mais preciso quando ambos estao equipados (85*100 > 100*75).
  {
    const BMoveId both[4] = {mpIdx("Dragon Rush"), mpIdx("Dragon Pulse"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const Athlete team[2][3] = {{mpAthlete(6, both)}, {mpAthlete(149, both)}};
    const uint8_t lv[2][3] = {{50, 1, 1}, {50, 1, 1}};
    BattleState s;
    battleInit(s, team, lv, 1);
    CHECK_EQ(battleChoose(s, 0).move, mpIdx("Dragon Pulse"));
  }

  // Agora, mesma seed, trocando APENAS o slot 0 entre Dragon Rush (acc 75) e Dragon Pulse (acc 100):
  // buscamos uma seed onde o erro de Dragon Rush (BE_MISS) vira a luta.
  bool foundFlip = false;
  for (uint32_t seed = 1; seed <= 60; ++seed) {
    const BMoveId mAcc[4] = {mpIdx("Dragon Pulse"), mpIdx("Slash"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const BMoveId mPow[4] = {mpIdx("Dragon Rush"), mpIdx("Slash"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const BMoveId foe[4]  = {mpIdx("Dragon Claw"), BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};

    Athlete tA[2][3] = {{mpAthlete(6, mAcc)}, {mpAthlete(149, foe)}};
    Athlete tB[2][3] = {{mpAthlete(6, mPow)}, {mpAthlete(149, foe)}};
    tA[0][0].geneSpA = tA[0][0].geneAtk = 105;
    tB[0][0].geneSpA = tB[0][0].geneAtk = 105;
    const uint8_t lv[2][3] = {{50, 1, 1}, {48, 1, 1}};

    BattleState sA, sB;
    battleInit(sA, tA, lv, seed);
    battleInit(sB, tB, lv, seed);
    BattleLog logA = {}, logB = {};
    const uint8_t wA = battleRun(sA, logA);
    const uint8_t wB = battleRun(sB, logB);

    if (wA == 0 && wB == 1 && countType(logB, BE_MISS) > 0) {
      CHECK(logsDif(logA, logB));
      foundFlip = true;
      break;
    }
  }
  CHECK(foundFlip);
}

TEST(movepick, mesma_seed_unico_slot_trocado_cobertura_vence_rival_com_fraqueza) {
  // Cenario 2 (cobertura de tipo):
  // Pikachu (25) nv 35 vs Geodude (74, Rock/Ground - imune a Eletrico!) nv 35.
  // Sem cobertura: [Thunderbolt, Quick Attack, -, -] (Quick Attack Normal e 0.5x em Pedra -> perde).
  // Trocando APENAS slot 1 para Brick Break (Fighting, 2x em Rock): vence com a mesma seed!
  const BMoveId noCov[4] = {mpIdx("Thunderbolt"), mpIdx("Quick Attack"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  const BMoveId wCov[4]  = {mpIdx("Thunderbolt"), mpIdx("Brick Break"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
  const BMoveId foeM[4]  = {mpIdx("Rock Throw"), mpIdx("Tackle"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};

  const Athlete tNo[2][3] = {{mpAthlete(25, noCov)}, {mpAthlete(74, foeM)}};
  const Athlete tCo[2][3] = {{mpAthlete(25, wCov)},  {mpAthlete(74, foeM)}};
  const uint8_t lv[2][3] = {{35, 1, 1}, {35, 1, 1}};

  BattleState sNo, sCo;
  battleInit(sNo, tNo, lv, 42);
  battleInit(sCo, tCo, lv, 42);
  BattleLog logNo = {}, logCo = {};
  const uint8_t wNo = battleRun(sNo, logNo);
  const uint8_t wCo = battleRun(sCo, logCo);

  CHECK_EQ((int)wNo, 1);
  CHECK_EQ((int)wCo, 0);
  CHECK(logsDif(logNo, logCo));
  // Com cobertura, Brick Break entra logo na primeira acao como superefetivo (BE_ATTACK + 8).
  CHECK_EQ((int)logCo.ev[1].type, (int)(BE_ATTACK + 8));
  CHECK_EQ((int)logCo.ev[2].type, (int)BE_MOVE);
  CHECK_EQ((int)logCo.ev[2].value, (int)mpIdx("Brick Break"));
}

TEST(movepick, mesma_seed_unico_slot_trocado_golpe_de_status_muda_replay_e_vencedor) {
  // Cenario 3 (golpe de status):
  // Slot 0 = Tackle; Slot 1 = vazio vs Will-O-Wisp (queima atacante fisico: -50% Atq e dano por turno).
  // Mesma seed, unico slot trocado -> IA abre com BE_SUPPORT + BE_STATUS e vira a luta.
  bool foundFlip = false;
  for (uint32_t seed = 1; seed <= 40; ++seed) {
    const BMoveId plain[4]  = {mpIdx("Headbutt"), BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const BMoveId status[4] = {mpIdx("Headbutt"), mpIdx("Will-O-Wisp"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const BMoveId foe[4]    = {mpIdx("Headbutt"), BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};

    Athlete tA[2][3] = {{mpAthlete(133, plain)}, {mpAthlete(133, foe)}};
    Athlete tB[2][3] = {{mpAthlete(133, status)}, {mpAthlete(133, foe)}};
    tA[0][0].geneHp = tB[0][0].geneHp = 95;
    tA[1][0].geneAtk = tB[1][0].geneAtk = 108;  // rival fisico um pouco mais forte
    const uint8_t lv[2][3] = {{40, 1, 1}, {40, 1, 1}};

    BattleState sA, sB;
    battleInit(sA, tA, lv, seed);
    battleInit(sB, tB, lv, seed);
    BattleLog logA = {}, logB = {};
    const uint8_t wA = battleRun(sA, logA);
    const uint8_t wB = battleRun(sB, logB);

    if (wA == 1 && wB == 0 && countType(logB, BE_STATUS) > 0) {
      CHECK(logsDif(logA, logB));
      foundFlip = true;
      break;
    }
  }
  CHECK(foundFlip);
}

TEST(movepick, motor_e_ia_usam_precisao_e_prioridade_mas_nao_usam_pp) {
  // 1) Precisao: IA escolhe Headbutt (70, acc 100) sobre Slam (80, acc 75), e motor erra ~25% com acc 75.
  {
    const BMoveId both[4] = {mpIdx("Slam"), mpIdx("Headbutt"), BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const Athlete team[2][3] = {{mpAthlete(133, both)}, {mpAthlete(133, both)}};
    const uint8_t lv[2][3] = {{40, 1, 1}, {40, 1, 1}};
    BattleState s;
    battleInit(s, team, lv, 7);
    CHECK_EQ(battleChoose(s, 0).move, mpIdx("Headbutt"));

    int missSlam = 0, missHead = 0;
    for (uint32_t seed = 1; seed <= 200; ++seed) {
      BattleState a = {}, b = {};
      battleSlot(a, 0) = battleSlot(s, 0);
      battleSlot(a, 3) = battleSlot(s, 3);
      battleSlot(a, 0).move = mpIdx("Slam");
      a.rng = seed;
      BattleLog la = {};
      battleAttack(a, la, 0);
      missSlam += countType(la, BE_MISS);

      battleSlot(b, 0) = battleSlot(s, 0);
      battleSlot(b, 3) = battleSlot(s, 3);
      battleSlot(b, 0).move = mpIdx("Headbutt");
      b.rng = seed;
      BattleLog lb = {};
      battleAttack(b, lb, 0);
      missHead += countType(lb, BE_MISS);
    }
    CHECK_RANGE(missSlam, 30, 75);  // ~25% de 200
    CHECK_EQ(missHead, 0);
  }

  // 2) Prioridade: mesmo com Speed menor, Quick Attack (+1) age antes de Tackle (0) na mesma seed.
  {
    const BMoveId slowNormal[4] = {mpIdx("Tackle"), BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const BMoveId slowPrio[4]   = {mpIdx("Quick Attack"), BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    const BMoveId fastFoe[4]    = {mpIdx("Tackle"), BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};

    // Snorlax (143, Spe 30) vs Jolteon (135, Spe 130)
    const Athlete t0[2][3] = {{mpAthlete(143, slowNormal)}, {mpAthlete(135, fastFoe)}};
    const Athlete t1[2][3] = {{mpAthlete(143, slowPrio)},   {mpAthlete(135, fastFoe)}};
    const uint8_t lv[2][3] = {{40, 1, 1}, {40, 1, 1}};
    BattleState s0, s1;
    battleInit(s0, t0, lv, 11);
    battleInit(s1, t1, lv, 11);
    BattleLog l0 = {}, l1 = {};
    battleStep(s0, l0);
    battleStep(s1, l1);
    // Sem prioridade: Jolteon (slot 3) age primeiro; com Quick Attack: Snorlax (slot 0) age primeiro.
    CHECK_EQ(int(l0.ev[1].actor & 15), 3);
    CHECK_EQ(int(l1.ev[1].actor & 15), 0);
  }

  // 3) PP (BMove::pp): Hydro Pump tem pp = 5, mas BattleMon nao tem contador de PP e
  // battleRun executa Hydro Pump por mais de 5 turnos sem esgotar ou bloquear o golpe.
  {
    const BMoveId hpMove = mpIdx("Hydro Pump");
    CHECK_EQ((int)BMOVES[hpMove].pp, 5);
    const BMoveId onlyHp[4] = {hpMove, BATTLE_MOVE_STD, BATTLE_MOVE_STD, BATTLE_MOVE_STD};
    Athlete t[2][3] = {{mpAthlete(134, onlyHp)}, {mpAthlete(134, onlyHp)}};
    t[0][0].geneHp = t[1][0].geneHp = 110;
    const uint8_t lv[2][3] = {{50, 1, 1}, {50, 1, 1}};
    BattleState s;
    battleInit(s, t, lv, 5);
    battleSlot(s, 0).hp = battleSlot(s, 0).maxHp = 5000;
    battleSlot(s, 3).hp = battleSlot(s, 3).maxHp = 5000;
    BattleLog log = {};
    for (int turn = 0; turn < 8; ++turn) CHECK(battleStep(s, log));
    int hpUsesBySlot0 = 0;
    for (uint16_t i = 0; i < log.n; ++i)
      if (log.ev[i].type == BE_MOVE && (log.ev[i].actor & 15) == 0 && log.ev[i].value == hpMove)
        ++hpUsesBySlot0;
    CHECK(hpUsesBySlot0 > 5);  // confirma que BMove::pp NAO e consumido/verificado pelo motor
  }
}
