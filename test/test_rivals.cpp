// Fase 7.12a: equipos rivales explicitos de los 117 lideres (battle_rival.h, gyms_plans.h generado por
// tools/gen_gyms.py desde las reglas de tools/gym_plans.py).
#include "framework.h"
#include "../battle_menu.h"
#include "../gyms.h"
#include <ArduinoJson.h>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace {

struct Leader {
  uint8_t region;
  bool league;
  uint8_t index;  // 0..7 gimnasio; 0..4 alto mando y campeon
  const GymPerson* person;
  uint8_t difficulty;
};

std::vector<Leader> allLeaders() {
  std::vector<Leader> v;
  for (uint8_t r = 0; r < 9; ++r) {
    for (uint8_t g = 0; g < 8; ++g) v.push_back({r, false, g, &GYMS[r][g].leader, gymDifficulty(r, g)});
    for (uint8_t m = 0; m < 5; ++m) v.push_back({r, true, m, &LEAGUE[r][m], leagueDifficulty(r, m)});
  }
  return v;
}

int popcount8(uint8_t v) {
  int n = 0;
  for (; v; v >>= 1) n += v & 1;
  return n;
}

bool passiveAllowed(int16_t dex, uint8_t sel) {  // passiveSel: 0 = la de la especie, n = efecto n - 1
  if (!sel) return true;
  const int effect = sel - 1;
  if (!battleIsPassiveId(effect)) return false;
  const int bit = effect >= 9 && effect <= 11 ? effect - 9 : effect >= 20 && effect <= 23 ? effect - 17 : 7;
  return (battlePassiveMask(dex) >> bit & 1) || effect == battlePassive(dex);
}

std::string readFile(const char* name) {
  for (const char* dir : {"../tools/", "tools/", "../../tools/"}) {
    std::ifstream f(std::string(dir) + name, std::ios::binary);
    if (!f) continue;
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
  }
  return "";
}

BattleLog runLeader(const Leader& l, uint32_t seed, int level = 30) {
  Athlete a[3];
  for (int i = 0; i < 3; ++i) {
    a[i] = athleteOf(i == 0 ? 6 : i == 1 ? 9 : 3);
    a[i].trAtk = a[i].trDef = a[i].trSpe = 30;
  }
  const uint16_t lvs[3] = {(uint16_t)level, (uint16_t)level, (uint16_t)level};
  const int16_t dex[3] = {a[0].dex, a[1].dex, a[2].dex};
  const uint8_t bonds[3] = {};
  const uint8_t avg = menuTeamLevel(lvs, dex);
  const uint8_t foeLv = l.league ? menuCupFoeLevel(avg, l.index) : menuGymFoeLevel(avg, l.index);
  Athlete riv[3];
  for (int i = 0; i < 3; ++i)
    riv[i] = l.league ? menuCupRivalAt(l.region, l.index, i, l.person->team[i], foeLv)
                      : menuGymRival(l.region, l.index, i, l.person->team[i], l.difficulty, menuTeamTraining(a), avg, foeLv);
  static BattleState s;
  static BattleLog log;
  log = {};
  battleGymInit(s, a, lvs, bonds, l.person->team, l.difficulty, seed, foeLv, riv, nullptr, BW_NONE, true, true);
  battleRun(s, log);
  return log;
}

}  // namespace

TEST(rivals, los_117_lideres_tienen_datos_validos) {
  const std::vector<Leader> leaders = allLeaders();
  CHECK_EQ((int)leaders.size(), 117);
  int members = 0;
  for (const Leader& l : leaders) {
    for (int slot = 0; slot < 3; ++slot) {
      const RivalMon* plan = rivalPlan(l.region, l.league, l.index, slot);
      CHECK_MSG(plan != nullptr, std::string(l.person->en) + " sin datos");
      if (!plan) continue;
      ++members;
      const int16_t dex = l.person->team[slot];
      const std::string who = std::string(l.person->en) + " #" + std::to_string(dex);
      uint8_t learned[40];
      const int count = battleLearned(dex, 100, learned);
      bool damage = false;
      int n = 0;
      for (int i = 0; i < 4; ++i) {
        const uint8_t saved = plan->moves[i];
        if (!saved) continue;
        ++n;
        CHECK_MSG(saved <= BMOVE_COUNT, who + " golpe fuera de BMOVE_COUNT");
        if (saved > BMOVE_COUNT) continue;
        const uint8_t move = saved - 1;
        CHECK_MSG(battle_moveset_detail::contains(learned, count, move), who + " golpe que la especie no aprende");
        for (int j = 0; j < i; ++j) CHECK_MSG(plan->moves[j] != saved, who + " golpe repetido");
        damage |= battle_moveset_detail::isDamage(move);
        // los de estado, solo con efecto que el motor use: nunca un golpe de estado sin efecto
        if (BMOVES[move].cat == 2) CHECK_MSG(battleIsSupportId(BMOVES[move].eff), who + " estado sin efecto");
      }
      CHECK_MSG(n >= 1 && damage, who + " sin golpe de dano");
      CHECK_MSG(plan->held <= HELD_COUNT - 1, who + " objeto fuera de rango");
      CHECK_MSG(passiveAllowed(dex, plan->passive), who + " pasiva no valida para la especie");
      CHECK_MSG((plan->kit & ~KIT_BERRIES_IN_BATTLE) == 0, who + " baya fuera de KIT_BERRIES_IN_BATTLE");
      CHECK_MSG(popcount8(plan->kit) <= 1, who + " mas de una baya");
    }
  }
  CHECK_EQ(members, 351);
}

TEST(rivals, el_plan_se_aplica_a_cualquier_nivel) {
  for (const Leader& l : allLeaders())
    for (int slot = 0; slot < 3; ++slot) {
      const RivalMon* plan = rivalPlan(l.region, l.league, l.index, slot);
      if (!plan) continue;
      const int16_t dex = l.person->team[slot];
      for (uint16_t level : {1, 5, 12, 30, 60, 100}) {
        Athlete a = athleteOf(dex);
        rivalApplyPlan(a, *plan, level);
        const std::string who = std::string(l.person->en) + " #" + std::to_string(dex) + " Nv" + std::to_string(level);
        uint8_t learned[40], automatic[4];
        const int count = battleLearned(dex, level, learned);
        battleAutoMoves(dex, level, 0, automatic);
        bool damage = false;
        for (int i = 0; i < 4; ++i) {
          if (!a.moves[i]) continue;
          const uint8_t move = a.moves[i] - 1;
          CHECK_MSG(move < BMOVE_COUNT, who + " golpe fuera de rango");
          // solo golpes que sabe a ese nivel; el unico que puede no estarlo es el de reserva del conjunto automatico
          CHECK_MSG(battle_moveset_detail::contains(learned, count, move) || battle_moveset_detail::contains(automatic, 4, move),
                    who + " golpe que no sabe");
          for (int j = 0; j < i; ++j) CHECK_MSG(a.moves[j] != a.moves[i], who + " repetido");
          damage |= battle_moveset_detail::isDamage(move);
        }
        CHECK_MSG(damage, who + " sin golpe de dano");
        CHECK_EQ(a.passiveSel, plan->passive);
        CHECK_EQ(a.held, plan->held);
        CHECK_EQ(a.kit, plan->kit);
      }
      // a nivel 100 la especie sabe (casi) todo lo del plan: queda tal cual
      Athlete top = athleteOf(dex);
      rivalApplyPlan(top, *plan, 100);
      for (int i = 0; i < 4; ++i)
        if (plan->moves[i]) CHECK_EQ(top.moves[i], plan->moves[i]);
    }
}

TEST(rivals, sin_datos_queda_el_conjunto_automatico) {
  // fuera de la tabla (region 9, o gimnasio 8, o puesto 3): sin plan; menuGymRival = menuGymLeader (los golpes los pone
  // battleGymInit, como antes)
  CHECK(rivalPlan(9, false, 0, 0) == nullptr);
  CHECK(rivalPlan(0, false, 8, 0) == nullptr);
  CHECK(rivalPlan(0, true, 5, 0) == nullptr);
  CHECK(rivalPlan(0, false, 0, 3) == nullptr);
  const Athlete a = menuGymRival(9, 0, 0, 95, 5, 30, 30, 30);
  const Athlete b = menuGymLeader(95, 5, 30, 30);
  CHECK(memcmp(&a, &b, sizeof(Athlete)) == 0);
  // un rival sin golpes recibe el automatico (Rotas y trilha), uno con golpes los conserva
  const Athlete player[3] = {athleteOf(1), athleteOf(4), athleteOf(7)};
  const uint16_t lv[3] = {30, 30, 30};
  const uint8_t bonds[3] = {};
  const int16_t foes[3] = {74, 185, 95};
  Athlete plain[3] = {leaderAthlete(74, 0), leaderAthlete(185, 0), leaderAthlete(95, 0)};
  BattleState s;
  battleGymInit(s, player, lv, bonds, foes, 0, 7, 30, plain, nullptr, BW_NONE, true, true);
  for (int i = 0; i < 3; ++i) {
    uint8_t expected[4], saved[4] = {};
    Athlete ref = plain[i];
    athleteApplyMoves(ref, 30, saved);
    for (int k = 0; k < 4; ++k) expected[k] = ref.moves[k] ? ref.moves[k] - 1 : BATTLE_MOVE_STD;
    for (int k = 0; k < 4; ++k) CHECK_EQ(battleSlot(s, 3 + i).moves[k], expected[k]);
  }
  Athlete own[3] = {leaderAthlete(74, 0), leaderAthlete(185, 0), leaderAthlete(95, 0)};
  for (Athlete& o : own) {
    o.moves[0] = 1 + 8;  // Tackle
    o.moves[1] = 0;
  }
  battleGymInit(s, player, lv, bonds, foes, 0, 7, 30, own, nullptr, BW_NONE, true, true);
  for (int i = 0; i < 3; ++i) {
    CHECK_EQ(battleSlot(s, 3 + i).moves[0], 8);
    CHECK_EQ(battleSlot(s, 3 + i).moves[1], BATTLE_MOVE_STD);
  }
}

TEST(rivals, battleGymInit_lleva_el_plan_al_motor) {
  for (const Leader& l : allLeaders()) {
    Athlete a[3];
    for (int i = 0; i < 3; ++i) a[i] = athleteOf(i == 0 ? 6 : i == 1 ? 9 : 3);
    const uint16_t lvs[3] = {50, 50, 50};
    const uint8_t bonds[3] = {};
    const int16_t dex[3] = {6, 9, 3};
    const uint8_t avg = menuTeamLevel(lvs, dex);
    const uint8_t foeLv = l.league ? menuCupFoeLevel(avg, l.index) : menuGymFoeLevel(avg, l.index);
    Athlete riv[3];
    for (int i = 0; i < 3; ++i)
      riv[i] = l.league ? menuCupRivalAt(l.region, l.index, i, l.person->team[i], foeLv)
                        : menuGymRival(l.region, l.index, i, l.person->team[i], l.difficulty, 30, avg, foeLv);
    BattleState s;
    battleGymInit(s, a, lvs, bonds, l.person->team, l.difficulty, 5, foeLv, riv, nullptr, BW_NONE, true, true);
    for (int i = 0; i < 3; ++i) {
      const BattleMon& m = battleSlot(s, 3 + i);
      const RivalMon* plan = rivalPlan(l.region, l.league, l.index, i);
      CHECK_EQ(m.dex, l.person->team[i]);
      CHECK_EQ(m.held, plan->held);
      CHECK_EQ(m.item, plan->kit);
      for (int k = 0; k < 4; ++k) CHECK_EQ(m.moves[k], riv[i].moves[k] ? riv[i].moves[k] - 1 : BATTLE_MOVE_STD);
      if (plan->passive) CHECK_EQ(m.passive, plan->passive - 1);
    }
  }
}

TEST(rivals, determinismo_misma_semilla_mismo_log) {
  for (const Leader& l : allLeaders()) {
    const BattleLog x = runLeader(l, 1234), y = runLeader(l, 1234);
    CHECK_EQ(x.n, y.n);
    CHECK_EQ(x.overflow, y.overflow);
    CHECK(memcmp(x.ev, y.ev, sizeof(BattleEvent) * x.n) == 0);
    CHECK(x.n > 0);
  }
}

TEST(rivals, el_juego_carga_lo_que_genera_el_generador) {
  const std::string text = readFile("gyms_plans.json");
  CHECK_MSG(!text.empty(), "no encuentro tools/gyms_plans.json (corre python tools/gen_gyms.py; los tests corren en test/)");
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, text);
  CHECK_MSG(!err, "gyms_plans.json no es JSON valido");
  if (err) return;
  JsonArray leaders = doc["leaders"].as<JsonArray>();
  const std::vector<Leader> mine = allLeaders();
  CHECK_EQ((int)leaders.size(), 117);
  static const char* const REGIONS[9] = {"kanto", "johto", "hoenn", "sinnoh", "unova", "kalos", "alola", "galar", "paldea"};
  for (size_t n = 0; n < leaders.size() && n < mine.size(); ++n) {
    JsonObject j = leaders[n];
    const Leader& l = mine[n];
    const int slotIndex = l.league ? RIVAL_PLAN_LEAGUE + l.index : l.index;
    CHECK_STREQ(j["region"].as<const char*>(), REGIONS[l.region]);
    CHECK_EQ((int)j["index"].as<int>(), slotIndex);
    CHECK_STREQ(j["leader"].as<const char*>(), l.person->en);
    CHECK(strlen(j["plan"].as<const char*>()) > 8);
    JsonArray team = j["team"].as<JsonArray>();
    CHECK_EQ((int)team.size(), 3);
    for (int i = 0; i < 3 && i < (int)team.size(); ++i) {
      const RivalMon& game = RIVAL_PLANS[l.region][slotIndex][i];
      JsonObject t = team[i];
      CHECK_EQ((int)t["dex"].as<int>(), (int)l.person->team[i]);
      for (int k = 0; k < 4; ++k) CHECK_EQ((int)t["moves"][k].as<int>(), (int)game.moves[k]);
      CHECK_EQ((int)t["passive"].as<int>(), (int)game.passive);
      CHECK_EQ((int)t["held"].as<int>(), (int)game.held);
      CHECK_EQ((int)t["kit"].as<int>(), (int)game.kit);
    }
  }
}

TEST(rivals, constantes_que_el_generador_copia_del_motor) {
  // tools/gym_plans.py duplica estos numeros: si el motor los cambia, el test avisa
  CHECK_EQ((int)HELD_COUNT, 10);
  CHECK_EQ((int)HELD_SASH, 2);
  CHECK_EQ((int)HELD_LEFTOVERS, 3);
  CHECK_EQ((int)HELD_PLATE_FIRE, 4);
  CHECK_EQ((int)HELD_GUARD_SPEC, 9);
  CHECK_EQ((int)KIT_BERRIES_IN_BATTLE, 1 | 2 | 8 | 16 | 32);
  CHECK_EQ((int)TY_ELECTRIC, 4);
  CHECK_EQ((int)BATTLE_MOVE_STD, 255);
  CHECK_EQ((int)RIVAL_PLAN_SLOTS, 13);
  CHECK_EQ((int)LEAGUE_SIZE, 5);
  CHECK_EQ((int)GYMS_PER_REGION, 8);
  CHECK_EQ((int)sizeof(RivalMon), 7);
}

TEST(rivals, tamano_de_la_tabla) {
  // 9 regiones x 13 lideres x 3 pokemon x 7 bytes: va en flash (const)
  CHECK_EQ((int)sizeof(RIVAL_PLANS), 9 * 13 * 3 * 7);
  std::printf("\n  RIVAL_PLANS: %d bytes (%d pokemon)\n", (int)sizeof(RIVAL_PLANS), 9 * 13 * 3);
}
