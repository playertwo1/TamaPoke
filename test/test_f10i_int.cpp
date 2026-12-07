// F10-I.2 + F10-I.4: testes de integracao ponta a ponta dos 920 golpes em battle.h
#include "framework.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../battle_moveset.h"
#include <cstring>

namespace {
BMoveId findMove(const char* name) {
  for (int i = 0; i < BMOVE_COUNT; ++i) {
    if (!strcmp(BMOVE_NAME_EN[i], name)) return (BMoveId)i;
  }
  CHECK_MSG(false, std::string("golpe nao encontrado: ") + name);
  return BATTLE_MOVE_STD;
}

BattleMon makeMon(uint16_t dex = 6, uint8_t lv = 50, uint16_t hp = 400, uint8_t t1 = TY_NORMAL, uint8_t t2 = BATTLE_TYPE_NONE) {
  BattleMon m = {};
  m.dex = (int16_t)dex;
  m.lv = lv;
  m.hp = m.maxHp = hp;
  for (uint16_t& st : m.st) st = 120;
  m.type1 = t1;
  m.type2 = t2;
  m.support = m.passive = EFF_NONE;
  return m;
}

BattleState makeDuel(uint32_t seed = 42) {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = seed;
  battleSlot(s, 0) = makeMon();
  battleSlot(s, 3) = makeMon();
  return s;
}
}  // namespace

TEST(f10i_int, catalog_920_and_sizes) {
  CHECK_EQ(BMOVE_COUNT, 920);
  CHECK_EQ(BMOVE_AUTO_COUNT, 162);
  CHECK_EQ(BMOVE_LEGACY, 162);
  CHECK_EQ(sizeof(BMove), 8u);
  CHECK_EQ(sizeof(BattleMon), 64u);
  CHECK_EQ(sizeof(BattleSide), 200u);
  CHECK_EQ(sizeof(BattleState), 424u);

  // Indices 0..311 preservados
  CHECK_EQ(strcmp(BMOVE_NAME_EN[8], "Tackle"), 0);
  CHECK_EQ(strcmp(BMOVE_NAME_EN[73], "Knock Off"), 0);
  CHECK_EQ(strcmp(BMOVE_NAME_EN[307], "Rapid Spin"), 0);
  CHECK(BMOVES[8].eff == EFF_NONE);
  CHECK(BMOVES[73].eff == EFF_NONE);
  CHECK(BMOVES[307].eff == EFF_NONE);

  // Todos os BLEARN validos dentro de BMOVE_COUNT
  for (int i = 0; i < BLEARN_START[BMOVE_SPECIES]; ++i) {
    CHECK(BLEARN[i].move < BMOVE_COUNT);
  }
}

TEST(f10i_int, var_damage_integration) {
  // Seismic Toss: dano igual ao nivel (50)
  {
    BattleState s = makeDuel(101);
    BattleLog log = {};
    battleSlot(s, 0).moves[0] = findMove("Seismic Toss");
    battleSlot(s, 0).move = battleSlot(s, 0).moves[0];
    battleSlot(s, 3).type1 = TY_WATER;
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 3).hp, 350);
  }

  // False Swipe: deixa alvo com >= 1 HP
  {
    BattleState s = makeDuel(102);
    BattleLog log = {};
    battleSlot(s, 0).lv = 100;
    battleSlot(s, 0).st[0] = 300;
    battleSlot(s, 0).moves[0] = findMove("False Swipe");
    battleSlot(s, 0).move = battleSlot(s, 0).moves[0];
    battleSlot(s, 3).hp = 10;
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 3).hp, 1);
  }

  // Super Fang: corta metade do HP atual
  {
    BattleState s = makeDuel(103);
    BattleLog log = {};
    battleSlot(s, 0).moves[0] = findMove("Super Fang");
    battleSlot(s, 0).move = battleSlot(s, 0).moves[0];
    battleSlot(s, 3).type1 = TY_WATER;
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 3).hp, 200);
  }

  // Grass Knot: executa via battleStep usando tabela de peso
  {
    BattleState s = makeDuel(104);
    BattleLog log = {};
    battleSlot(s, 0).moves[0] = findMove("Grass Knot");
    battleSlot(s, 3).dex = 143;  // Snorlax (460 kg -> poder 120)
    battleSlot(s, 3).type1 = TY_WATER;
    battleSlot(s, 3).moves[0] = findMove("Tackle");
    CHECK(battleStep(s, log));
    CHECK(battleSlot(s, 3).hp < 400);
  }
}

TEST(f10i_int, turn_charge_autoko_trap_integration) {
  // Solar Beam: carrega no turno 1 em clima normal, dispara imediato em BW_SUN
  {
    BattleState s = makeDuel(201);
    BattleLog log = {};
    const BMoveId solar = findMove("Solar Beam");
    battleSlot(s, 0).moves[0] = solar;
    battleSlot(s, 0).st[4] = 200;
    battleSlot(s, 3).type1 = TY_WATER;
    battleSlot(s, 3).moves[0] = findMove("Tackle");
    battleStep(s, log);
    CHECK_EQ((int)battleSlot(s, 3).hp, 400);  // Turno 1: carregando
    CHECK_EQ(battleSlot(s, 0).chargeMove, solar);
    battleStep(s, log);
    CHECK(battleSlot(s, 3).hp < 400);        // Turno 2: disparou
    CHECK_EQ(battleSlot(s, 0).chargeMove, BATTLE_MOVE_STD);
  }
  {
    BattleState s = makeDuel(202);
    BattleLog log = {};
    s.wx = s.wxBase = BW_SUN;
    battleSlot(s, 0).moves[0] = findMove("Solar Beam");
    battleSlot(s, 0).st[4] = 200;
    battleSlot(s, 3).type1 = TY_WATER;
    battleSlot(s, 3).moves[0] = findMove("Tackle");
    battleStep(s, log);
    CHECK(battleSlot(s, 3).hp < 400);  // Disparo imediato no Sol
  }

  // Explosion: Auto-KO zera HP do usuario
  {
    BattleState s = makeDuel(203);
    BattleLog log = {};
    battleSlot(s, 0).moves[0] = findMove("Explosion");
    battleSlot(s, 0).move = battleSlot(s, 0).moves[0];
    battleSlot(s, 3).type1 = TY_WATER;
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 0).hp, 0);
  }

  // Fire Spin: aplica trap e causa dano residual em battleStep
  {
    BattleState s = makeDuel(1);
    BattleLog log = {};
    battleSlot(s, 0).moves[0] = findMove("Fire Spin");
    battleSlot(s, 0).st[4] = 200;
    battleSlot(s, 3).type1 = TY_WATER;
    battleSlot(s, 3).moves[0] = findMove("Tackle");
    battleStep(s, log);
    CHECK(bmtTrapTurns(battleSlot(s, 3).trap) > 0);
  }
}

TEST(f10i_int, ctrl_hazards_sub_leech_protect_perish_confuse) {
  // Stealth Rock + Defog
  {
    BattleState s = makeDuel(301);
    BattleLog log = {};
    BattleAction sr = {0, 3, BMOVES[findMove("Stealth Rock")].eff, 0, 100, 1, findMove("Stealth Rock")};
    battleSupportAction(s, log, sr);
    CHECK(bmcUnpackHazards(s.side[1].hazards).stealthRock);
    BattleAction df = {3, 3, BMOVES[findMove("Defog")].eff, 0, 100, 1, findMove("Defog")};
    battleSupportAction(s, log, df);
    CHECK(!bmcUnpackHazards(s.side[1].hazards).stealthRock);
  }

  // Substitute absorve dano
  {
    BattleState s = makeDuel(302);
    BattleLog log = {};
    BattleAction sub = {3, 3, BMOVES[findMove("Substitute")].eff, 0, 100, 1, findMove("Substitute")};
    battleSupportAction(s, log, sub);
    CHECK_EQ((int)battleSlot(s, 3).hp, 300);
    CHECK_EQ((int)battleSlot(s, 3).subHp, 100);
    battleSlot(s, 0).move = findMove("Tackle");
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 3).hp, 300);  // HP real intacto
  }

  // Leech Seed drena no fim do turno
  {
    BattleState s = makeDuel(303);
    BattleLog log = {};
    battleSlot(s, 0).hp = 200;
    battleSlot(s, 0).moves[0] = findMove("Leech Seed");
    battleSlot(s, 3).moves[0] = findMove("Tackle");
    battleStep(s, log);
    CHECK(battleSlot(s, 3).leechBy != 0);
    CHECK(battleSlot(s, 0).hp > 200 || battleSlot(s, 3).hp < 400);
  }

  // Spiky Shield bloqueia e pune contato
  {
    BattleState s = makeDuel(304);
    BattleLog log = {};
    BattleAction ss = {3, 3, BMOVES[findMove("Spiky Shield")].eff, 4, 100, 1, findMove("Spiky Shield")};
    battleSupportAction(s, log, ss);
    battleSlot(s, 0).move = findMove("Tackle");
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 3).hp, 400);
    CHECK_EQ((int)battleSlot(s, 0).hp, 350);  // -1/8 de 400 = 50
  }

  // Perish Song derruba apos 3 turnos
  {
    BattleState s = makeDuel(305);
    BattleLog log = {};
    battleSlot(s, 0).moves[0] = findMove("Perish Song");
    battleSlot(s, 3).moves[0] = findMove("Tackle");
    battleStep(s, log);  // Turno 1: aplica perishT=3, tick -> 2
    CHECK(battleSlot(s, 0).hp > 0);
    battleStep(s, log);  // Turno 2: tick -> 1
    CHECK(battleSlot(s, 0).hp > 0);
    battleStep(s, log);  // Turno 3: tick -> 0 (KO)
    CHECK_EQ((int)battleSlot(s, 0).hp, 0);
    CHECK_EQ((int)battleSlot(s, 3).hp, 0);
  }

  // Confuse Ray aplica confusao e roda battleRun sem falha
  {
    BattleState s = makeDuel(306);
    BattleLog log = {};
    battleSlot(s, 0).moves[0] = findMove("Confuse Ray");
    battleSlot(s, 3).moves[0] = findMove("Tackle");
    battleStep(s, log);
    CHECK(battleSlot(s, 3).confuseT > 0);
    battleRun(s, log);
    CHECK(s.winner != BATTLE_ONGOING);
  }
}
