#include "framework.h"
#include "../battle_replay.h"

TEST(battle_replay, groups_events_and_updates_view) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0x30, BE_ATTACK + 4, 80},
    {1, 0x00, BE_STAGE, 3},
    {1, 0x33, BE_SUPPORT, EFF_HEAL_PULSE},
    {1, 0x33, BE_HEAL, 140},
    {2, 0x33, BE_HEAL, 150},
    {2, 0x33, BE_STAGE, 8 + 1},
    {2, 0x30, BE_FAINT + 8, 0},
    {2, 0x00, BE_SUPPORT, EFF_BARRIER},
    {2, 0x11, BE_SUPPORT, EFF_TAILWIND},
    {2, 0x22, BE_SUPPORT, EFF_REDIRECT},
    {3, 0xf0, BE_TIMER_END, EFF_BARRIER},
    {3, 0xf0, BE_TIMER_END, EFF_TAILWIND},
    {3, 0xf2, BE_TIMER_END, EFF_REDIRECT},
    {3, 0x00, BE_SUPPORT, EFF_TRICK_ROOM},
    {3, 0x11, BE_SUPPORT, EFF_TRICK_ROOM},
    {4, 0x00, BE_SUPPORT, EFF_TRICK_ROOM},
    {5, 0xff, BE_TIMER_END, EFF_TRICK_ROOM},
    {5, 0xff, BE_END, 0},
  }, 19, false};
  const bool present[] = {true, true, true, true, true, false};
  Replay r;
  replayInit(r, log, present);
  CHECK_EQ(r.actions, 16);
  CHECK_EQ(r.view.hp[3], 255);
  CHECK_EQ(r.view.hp[5], 0);
  CHECK_EQ(r.view.followSlot[0], BATTLE_NO_SLOT);
  const uint16_t heads[] = {0, 1, 3, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
  const uint8_t hp[] = {255, 80, 140, 150, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
  uint16_t head = 0;
  for (int i = 0; i < 16; ++i) {
    CHECK(replayNext(r, head));
    CHECK_EQ(head, heads[i]);
    CHECK_EQ(r.view.hp[3], hp[i]);
    CHECK_EQ(r.view.stage[0][0], i >= 1 ? 1 : 0);
    CHECK_EQ(r.view.stage[3][1], i >= 3 ? -1 : 0);
    CHECK_EQ(r.view.reflectT[0], i >= 5 && i < 8 ? 3 : 0);
    CHECK_EQ(r.view.tailwindT[0], i >= 6 && i < 9 ? 4 : 0);
    CHECK_EQ(r.view.followSlot[0], i >= 7 && i < 10 ? 2 : BATTLE_NO_SLOT);
    CHECK_EQ(r.view.trickRoom, i == 11 || i == 13);
    CHECK_EQ(r.done, i + 1);
  }
  CHECK(!replayNext(r, head));
}

TEST(battle_replay, intimidate_clamps_attack_of_living_opponents) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {0, 0xf0, BE_INTIMIDATE, EFF_INTIMIDATE},
    {0, 0xf1, BE_INTIMIDATE, EFF_INTIMIDATE},
    {0, 0xf2, BE_INTIMIDATE, EFF_INTIMIDATE},
    {0, 0xf3, BE_INTIMIDATE, EFF_INTIMIDATE},
  }, 5, false};
  const bool present[] = {true, false, true, true, true, true};
  Replay r;
  replayInit(r, log, present);
  uint16_t head;
  CHECK(replayNext(r, head));
  for (int i = 1; i <= 3; ++i) {
    CHECK(replayNext(r, head));
    for (int slot = 3; slot < 6; ++slot)
      CHECK_EQ(r.view.stage[slot][0], i == 1 ? -1 : -2);
  }
  CHECK(replayNext(r, head));
  CHECK_EQ(r.view.stage[0][0], -1);
  CHECK_EQ(r.view.stage[1][0], 0);
  CHECK_EQ(r.view.stage[2][0], -1);
}

TEST(battle_replay, final_hp_matches_engine_for_200_battles) {
  for (uint32_t seed = 1; seed <= 200; ++seed) {
    uint32_t rng = seed;
    Athlete team[2][3];
    uint8_t levels[2][3];
    bool present[6];
    for (int slot = 0; slot < 6; ++slot) {
      const int dex = slot == 5 && seed % 5 == 0 ? 0 : 1 + battleRandom(rng) % BATTLE_COUNT;
      team[slot / 3][slot % 3] = athleteOf(dex);
      levels[slot / 3][slot % 3] = 5 + battleRandom(rng) % 96;
      present[slot] = dex != 0;
    }
    BattleState state;
    BattleLog log = {};
    battleInit(state, team, levels, seed);
    battleRun(state, log);
    CHECK(!log.overflow);
    Replay r;
    replayInit(r, log, present);
    uint16_t head;
    while (replayNext(r, head)) {}
    for (int slot = 0; slot < 6; ++slot)
      CHECK_EQ(r.view.hp[slot], battleHpValue(battleSlot(state, slot)));
    CHECK_EQ(r.done, replayCountActions(log));
    CHECK_EQ(r.pos, log.n);
  }
}

TEST(battle_replay, action_duration_is_bounded) {
  CHECK_EQ(replayActionMs(0), 1200);
  CHECK_EQ(replayActionMs(10), 1200);
  CHECK_EQ(replayActionMs(40), 600);
  CHECK_EQ(replayActionMs(1000), 120);
}

TEST(battle_replay, weather_events_set_and_restore_climate) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {0, 0xff, BE_WEATHER, BW_SNOW},       // clima del mundo
    {1, 0x00, BE_SUPPORT, EFF_RAIN},
    {1, 0x00, BE_WEATHER, BW_RAIN},       // temporal de la lucha
    {2, 0x30, BE_ATTACK, 0},
    {2, 0x30, BE_BLOCK, EFF_PROTECT},
    {6, 0xf0, BE_TIMER_END, EFF_RAIN},    // acaba: vuelve al del mundo
    {6, 0xff, BE_END, 0},
  }, 8, false};
  const bool present[] = {true, true, true, true, true, true};
  Replay r;
  replayInit(r, log, present);
  uint16_t head = 0;
  CHECK_EQ(r.view.wx, BW_NONE);
  int seen = 0;
  while (replayNext(r, head)) {
    if (head == 1) {
      CHECK_EQ(r.view.wx, BW_SNOW);
      CHECK_EQ(r.view.wxT, 0);  // clima del mundo: efecto permanente
    }
    ++seen;
  }
  CHECK(seen > 0);
  CHECK_EQ(r.view.wxBase, BW_SNOW);
  CHECK_EQ(r.view.wx, BW_SNOW);
}

TEST(battle_replay, status_events_group_with_their_cause_and_set_the_view) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0x30, BE_SUPPORT, EFF_SLEEP},
    {1, 0x30, BE_STATUS, BS_SLEEP},       // 0 durmio al 3: va en la ficha de la accion del suporte
    {2, 0xf3, BE_STATUS_SKIP, BS_SLEEP},  // accion propia
    {2, 0x30, BE_ATTACK + 4, 100},
    {2, 0xf0, BE_STATUS_DMG, 90},         // veneno al 0: accion propia, baja el HP
    {2, 0xf0, BE_STATUS_DMG, 0},          // y lo derriba
    {3, 0xf3, BE_STATUS_END, BS_SLEEP},
    {3, 0xff, BE_END, 1},
  }, 9, false};
  const bool present[] = {true, true, true, true, true, true};
  Replay r;
  replayInit(r, log, present);
  CHECK_EQ(r.actions, 8);  // start, suporte+status, skip, ataque, dmg, dmg, end del status, fin
  uint16_t head = 0;
  CHECK(replayNext(r, head));  // start
  CHECK(replayNext(r, head));  // suporte + status
  CHECK_EQ(head, 1);
  CHECK_EQ(r.pos, 3);
  CHECK_EQ(r.view.status[0], BS_NONE);
  CHECK_EQ(r.view.status[3], BS_SLEEP);  // target = nibble alto de 0x30
  CHECK(replayNext(r, head));  // skip
  CHECK_EQ(head, 3);
  CHECK(replayNext(r, head));  // ataque
  CHECK(replayNext(r, head));  // dmg 90
  CHECK_EQ(r.view.hp[0], 90);
  CHECK(replayNext(r, head));  // dmg 0
  CHECK_EQ(r.view.hp[0], 0);
  CHECK(replayNext(r, head));  // end del status
  CHECK_EQ(r.view.status[3], BS_NONE);
}

TEST(battle_replay, panel_timers_show_status_weather_terrain_and_crystal_duration) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0x30, BE_STATUS, BS_SLEEP},
    {1, 0x00, BE_WEATHER, BW_RAIN},
    {1, 0x00, BE_TERRAIN, BT_ELECTRIC},
    {2, 0xf3, BE_STATUS_SKIP, BS_SLEEP},
    {3, 0x00, BE_ATTACK, 1},
    {4, 0x00, BE_ATTACK, 1},
    {5, 0x00, BE_ATTACK, 1},
    {6, 0x00, BE_ATTACK, 1},
    {6, 0xff, BE_TIMER_END, EFF_RAIN},
    {6, 0xff, BE_TIMER_END, EFF_ELECTRIC_TERRAIN},
  }, 11, false};
  const bool present[] = {true, true, true, true, true, true};
  BattleState state = {};
  state.side[0].mon[0].held = HELD_CRYSTAL;
  Replay r;
  replayInit(r, log, present, nullptr, &state);
  uint16_t head;
  CHECK(replayNext(r, head));
  CHECK(replayNext(r, head));
  CHECK_EQ(r.view.statusT[3], 2);
  CHECK_EQ(r.view.wxT, BATTLE_WX_TURNS);
  CHECK_EQ(r.view.terrainTotal, BATTLE_TERRAIN_CRYSTAL_TURNS);
  CHECK_EQ(r.view.terrainT, BATTLE_TERRAIN_CRYSTAL_TURNS);
  CHECK(replayNext(r, head));
  CHECK_EQ(r.view.statusT[3], 1);
  CHECK(replayNext(r, head));
  CHECK_EQ(r.view.wxT, BATTLE_WX_TURNS - 2);
  CHECK_EQ(r.view.terrainT, BATTLE_TERRAIN_CRYSTAL_TURNS - 2);
  while (replayNext(r, head)) {}
  CHECK_EQ(r.view.wxT, 0);
  CHECK_EQ(r.view.terrainT, 0);
  CHECK_EQ(r.view.wxBase, BW_NONE);
  replayApply(r.view, {7, 0xf3, BE_TERRAIN, BT_GRASSY});
  CHECK_EQ(r.view.terrainTotal, BATTLE_TERRAIN_TURNS);
  CHECK_EQ(r.view.terrainT, BATTLE_TERRAIN_TURNS);
}

TEST(battle_replay, final_hp_and_status_match_engine_with_status_fights) {
  const uint8_t effects[] = {EFF_POISON, EFF_BURN, EFF_PARALYZE, EFF_SLEEP, EFF_FREEZE};
  for (uint32_t seed = 1; seed <= 150; ++seed) {
    uint32_t rng = seed * 7;
    Athlete team[2][3];
    uint8_t levels[2][3];
    bool present[6];
    for (int slot = 0; slot < 6; ++slot) {
      team[slot / 3][slot % 3] = athleteOf(1 + battleRandom(rng) % BATTLE_COUNT);
      team[slot / 3][slot % 3].supportSel = effects[battleRandom(rng) % 5] + 1;
      if (battleRandom(rng) % 3 == 0) team[slot / 3][slot % 3].passiveSel = EFF_CONTACT + 1;
      levels[slot / 3][slot % 3] = 5 + battleRandom(rng) % 96;
      present[slot] = true;
    }
    BattleState state;
    BattleLog log = {};
    battleInit(state, team, levels, seed);
    battleRun(state, log);
    Replay r;
    replayInit(r, log, present);
    uint16_t head;
    while (replayNext(r, head)) {}
    for (int slot = 0; slot < 6; ++slot) {
      CHECK_EQ(r.view.hp[slot], battleHpValue(battleSlot(state, slot)));
      CHECK_EQ(r.view.status[slot], battleSlot(state, slot).status);
    }
    CHECK_EQ(r.pos, log.n);
  }
}

// ---- 8.7: el replay conoce el golpe de cada accion (BE_MOVE) ----

TEST(battle_replay, move_event_joins_the_action_of_its_hit) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0x30, BE_ATTACK + 4, 80},
    {1, 0x30, BE_MOVE, 12},
    {1, 0x30, BE_CRIT, 0},
    {1, 0x03, BE_MISS, 0},
    {1, 0x03, BE_MOVE, 3},
    {2, 0x30, BE_BLOCK, EFF_PROTECT},
    {2, 0x30, BE_MOVE, 5},
    {2, 0xff, BE_END, 0},
  }, 9, false};
  const bool present[] = {true, true, true, true, true, true};
  Replay r;
  replayInit(r, log, present);
  CHECK_EQ(r.actions, 5);  // start, golpe+move+crit, fallo+move, bloqueo+move, fin
  const uint16_t heads[] = {0, 1, 4, 6, 8};
  uint16_t head = 0;
  for (int i = 0; i < 5; ++i) {
    CHECK(replayNext(r, head));
    CHECK_EQ(head, heads[i]);
  }
  CHECK_EQ(r.view.hp[3], 80);  // BE_MOVE no toca la vista
  CHECK(!replayNext(r, head));
}

static void moveTestFight(uint32_t seed, BattleState& s, BattleLog& log, bool prefill) {
  uint32_t rng = seed;
  Athlete team[2][3];
  uint8_t levels[2][3];
  for (int slot = 0; slot < 6; ++slot) {
    team[slot / 3][slot % 3] = athleteOf(1 + battleRandom(rng) % BATTLE_COUNT);
    levels[slot / 3][slot % 3] = 30 + battleRandom(rng) % 40;
  }
  battleInit(s, team, levels, seed);
  for (int slot = 0; slot < 6; ++slot)  // los golpes se eligen por separado: no gastan la rng de la lucha
    for (int k = 0; k < 4; ++k) battleSlot(s, slot).moves[k] = (seed * 7 + slot * 13 + k * 31) % BMOVE_COUNT;
  log.n = prefill ? BATTLE_LOG_MAX : 0;  // lleno: cada battleEmit desborda y no escribe
  log.overflow = false;
  battleRun(s, log);
}

TEST(battle_replay, every_hit_names_a_move_the_actor_knows) {
  int named = 0, hits = 0;
  for (uint32_t seed = 1; seed <= 300; ++seed) {
    BattleState s;
    BattleLog log = {};
    moveTestFight(seed, s, log, false);
    CHECK(!log.overflow);
    for (int i = 0; i < log.n; ++i) {
      const BattleEvent& e = log.ev[i];
      const bool head = (e.type >= BE_ATTACK && e.type < BE_HEAL) || e.type == BE_MISS || e.type == BE_BLOCK;
      if (head) {
        ++hits;
        if (i + 1 < log.n && log.ev[i + 1].type == BE_MOVE) {
          const BattleEvent& m = log.ev[i + 1];
          CHECK_EQ(m.actor, e.actor);  // mismo actor y blanco
          CHECK_EQ(m.turn, e.turn);
          bool known = false;
          for (BMoveId mv : battleSlot(s, e.actor & 15).moves) known |= mv == m.value;
          CHECK(known);
          CHECK(m.value < BMOVE_COUNT);
          ++named;
        }
      }
      if (e.type == BE_MOVE) {  // nunca suelto: siempre tras el golpe de su accion
        CHECK(i > 0);
        const uint8_t before = log.ev[i - 1].type;
        CHECK((before >= BE_ATTACK && before < BE_HEAL) || before == BE_MISS || before == BE_BLOCK);
      }
    }
    Replay r;
    bool present[6] = {true, true, true, true, true, true};
    replayInit(r, log, present);
    uint16_t head;
    while (replayNext(r, head)) {}
    CHECK_EQ(r.pos, log.n);
    for (int slot = 0; slot < 6; ++slot) CHECK_EQ(r.view.hp[slot], battleHpValue(battleSlot(s, slot)));
  }
  CHECK(named > 0);
  CHECK(named * 10 > hits * 5);  // la mayoria de los golpes llevan nombre
}

TEST(battle_replay, move_events_do_not_change_the_fight) {
  // Con el log lleno (nada se escribe) la lucha acaba igual: el log no gasta rng ni decide nada.
  for (uint32_t seed = 1; seed <= 300; ++seed) {
    BattleState a, b;
    BattleLog la = {}, lb = {};
    moveTestFight(seed, a, la, false);
    moveTestFight(seed, b, lb, true);
    CHECK(lb.overflow);
    CHECK_EQ(a.winner, b.winner);
    CHECK_EQ(a.turn, b.turn);
    CHECK_EQ(a.rng, b.rng);
    CHECK(memcmp(&a, &b, sizeof a) == 0);
  }
}

TEST(battle_replay, overflowed_log_still_replays) {
  BattleState s;
  BattleLog log = {};
  moveTestFight(7, s, log, false);
  BattleLog cut = log;  // un log cortado en mitad de una accion: el replay llega al final sin salirse
  cut.n = log.n / 2;
  const bool present[] = {true, true, true, true, true, true};
  Replay r;
  replayInit(r, cut, present);
  uint16_t head;
  while (replayNext(r, head)) CHECK(head < cut.n);
  CHECK_EQ(r.pos, cut.n);
}

TEST(battle_replay, revealed_passive_and_item_stay_hidden_until_event_and_reset) {
  BattleState state = {};
  state.side[1].mon[0].passive = EFF_POWER;
  state.side[1].mon[0].held = HELD_LEFTOVERS;
  state.side[1].mon[1].passive = EFF_INTIMIDATE;
  state.side[1].mon[1].held = HELD_SASH;
  state.side[1].mon[2].passive = EFF_WEATHER_ABILITY;

  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {0, 0xf5, BE_WEATHER, BW_RAIN},        // slot 5: Invocador no turno 0
    {0, 0xf4, BE_INTIMIDATE, EFF_INTIMIDATE}, // slot 4: Intimidar
    {1, 0x03, BE_SUPPORT, EFF_RAIN},       // slot 3 usa suporte de clima (turno 1: NAO e Invocador)
    {1, 0x03, BE_WEATHER, BW_RAIN},
    {1, 0x03, BE_ATTACK + 4, 80},          // slot 3 ataca com Power + Leftovers
    {1, 0xf3, BE_PASSIVE, EFF_POWER},
    {1, 0xf3, BE_ITEM, BI_LEFTOVERS},
    {2, 0x40, BE_ATTACK + 4, 1},           // slot 4 aguenta com Focus Sash
    {2, 0xf4, BE_ITEM, BI_SASH},
    {2, 0xff, BE_END, 0},
  }, 11, false};
  const bool present[] = {true, true, true, true, true, true};

  Replay r;
  replayInit(r, log, present, nullptr, &state);
  // Mesmo com state final passado, nada e revelado antes do evento correspondente.
  for (int s = 0; s < 6; ++s) {
    CHECK_EQ(r.view.revealedPassive[s], 0);
    CHECK_EQ(r.view.revealedItem[s], 0);
  }

  uint16_t head = 0;
  CHECK(replayNext(r, head));  // action 0: BE_START + turn 0 BE_WEATHER (slot 5)
  CHECK_EQ(r.view.revealedPassive[5], EFF_WEATHER_ABILITY);
  CHECK_EQ(r.view.revealedPassive[3], 0);
  CHECK_EQ(r.view.revealedPassive[4], 0);

  CHECK(replayNext(r, head));  // action 1: BE_INTIMIDATE (slot 4)
  CHECK_EQ(r.view.revealedPassive[4], EFF_INTIMIDATE);
  CHECK_EQ(r.view.revealedItem[4], 0);

  CHECK(replayNext(r, head));  // action 2: BE_SUPPORT EFF_RAIN + turn 1 BE_WEATHER (slot 3)
  CHECK_EQ(r.view.revealedPassive[3], 0);  // clima por suporte nao revela Invocador

  CHECK(replayNext(r, head));  // action 3: BE_ATTACK + BE_PASSIVE + BE_ITEM (slot 3)
  CHECK_EQ(r.view.revealedPassive[3], EFF_POWER);
  CHECK_EQ(r.view.revealedItem[3], BI_LEFTOVERS);
  CHECK_EQ(r.view.revealedItem[4], 0);

  CHECK(replayNext(r, head));  // action 4: BE_ATTACK + BE_ITEM BI_SASH (slot 4)
  CHECK_EQ(r.view.revealedItem[4], BI_SASH);
  CHECK_EQ(r.view.revealedItem[5], 0);
  for (int s = 0; s < 3; ++s) {
    CHECK_EQ(r.view.revealedPassive[s], 0);
    CHECK_EQ(r.view.revealedItem[s], 0);
  }

  // Reset em nova luta limpa todas as revelacoes.
  const BattleLog emptyLog = {{{0, 0xff, BE_START, 0}}, 1, false};
  replayInit(r, emptyLog, present, nullptr, &state);
  for (int s = 0; s < 6; ++s) {
    CHECK_EQ(r.view.revealedPassive[s], 0);
    CHECK_EQ(r.view.revealedItem[s], 0);
  }
}
