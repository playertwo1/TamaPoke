#include "framework.h"
#include "../battle.h"

static uint8_t idxDe(const char* nombre) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], nombre)) return i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + nombre);
  return BATTLE_MOVE_STD;
}

static BattleMon mon(uint8_t tipo) {
  BattleMon m = {};
  m.lv = 50;
  m.hp = m.maxHp = 200;
  for (uint16_t& stat : m.st) stat = 100;
  m.type1 = tipo;
  m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  return m;
}

static BattleState duelo() {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = 123;
  battleSlot(s, 0) = mon(TY_NORMAL);
  battleSlot(s, 3) = mon(TY_NORMAL);
  return s;
}

static bool logsIguales(const BattleLog& a, const BattleLog& b) {
  return a.n == b.n && a.overflow == b.overflow && !memcmp(a.ev, b.ev, a.n * sizeof(BattleEvent));
}

TEST(battle_ai, elige_el_par_superefectivo_frente_a_un_golpe_neutro_del_mismo_poder) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.move = idxDe("Shadow Ball");
  a.moves[0] = idxDe("Psychic");
  a.moves[2] = idxDe("Flamethrower");
  battleSlot(s, 4) = mon(TY_GRASS);
  CHECK_EQ(BMOVES[a.moves[0]].power, BMOVES[a.moves[2]].power);
  const BattleAction action = battleChoose(s, 0);
  CHECK_EQ(action.move, a.moves[2]);
  CHECK_EQ(action.target, 4);
  CHECK_EQ(a.move, idxDe("Shadow Ball"));

  battleSlot(s, 3).hp = 1;  // ahora seria facil derribarlo, pero el blanco de la accion sigue vivo
  BattleLog log = {};
  battleSupportAction(s, log, action);
  CHECK_EQ(log.ev[0].actor >> 4, 4);
  CHECK_EQ((int)log.ev[0].type, BE_ATTACK + 8);
  CHECK_EQ(battleSlot(s, 3).hp, 1);
  CHECK_EQ(a.move, idxDe("Shadow Ball"));
}

TEST(battle_ai, un_ko_supera_el_dano_mayor_contra_un_rival_sano) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.moves[0] = idxDe("Flamethrower");
  battleSlot(s, 3) = mon(TY_GRASS);
  battleSlot(s, 4) = mon(TY_WATER);
  battleSlot(s, 4).hp = 5;
  const BattleAction action = battleChoose(s, 0);
  CHECK_EQ(action.target, 4);
  BattleLog log = {};
  battleSupportAction(s, log, action);
  CHECK_EQ(battleSlot(s, 4).hp, 0);
  CHECK_EQ(battleSlot(s, 3).hp, 200);
}

TEST(battle_ai, usa_el_primer_apoyo_que_sirve_y_cura_al_aliado_herido) {
  BattleState s = duelo();
  s.turn = 1;
  BattleMon& a = battleSlot(s, 0);
  a.support = EFF_TAILWIND;
  a.moves[0] = idxDe("Recover");
  a.moves[1] = idxDe("Life Dew");
  a.moves[2] = idxDe("Charm");
  a.moves[3] = idxDe("Tackle");
  battleSlot(s, 1) = mon(TY_WATER);
  battleSlot(s, 1).hp = 60;
  const BattleAction action = battleChoose(s, 0);
  CHECK_EQ(action.move, a.moves[1]);
  CHECK_EQ(action.target, 1);
  CHECK_EQ(action.effect, EFF_LIFE_DEW);
  BattleLog log = {};
  battleSupportAction(s, log, action);
  CHECK_EQ(battleSlot(s, 1).hp, 90);
  CHECK_EQ(battleSlot(s, 3).hp, 200);
  CHECK_EQ(a.cooldown, BATTLE_COOLDOWN);
  CHECK_EQ(battleChoose(s, 0).move, a.moves[3]);
  a.cooldown = 0;
  a.tauntT = 1;
  CHECK_EQ(battleChoose(s, 0).move, a.moves[3]);
}

TEST(battle_ai, charm_baja_el_ataque_del_rival_mas_peligroso) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.moves[0] = idxDe("Tackle");
  a.moves[1] = idxDe("Charm");
  battleSlot(s, 4) = mon(TY_NORMAL);
  battleSlot(s, 4).st[0] = 180;
  const BattleAction action = battleChoose(s, 0);
  CHECK_EQ(action.move, a.moves[1]);
  CHECK_EQ(action.target, 4);
  CHECK_EQ(action.effect, EFF_CHARM);
  BattleLog log = {};
  battleSupportAction(s, log, action);
  CHECK_EQ(battleSlot(s, 4).stage[0], -1);
  CHECK_EQ(battleSlot(s, 3).stage[0], 0);
}

TEST(battle_ai, los_cuatro_huecos_vacios_conservan_log_y_rng) {
  BattleState base = duelo();
  battleSlot(base, 1) = mon(TY_WATER);
  battleSlot(base, 2) = mon(TY_GRASS);
  battleSlot(base, 4) = mon(TY_FIRE);
  battleSlot(base, 5) = mon(TY_ELECTRIC);
  battleSlot(base, 0).support = EFF_FAKE_OUT;
  battleSlot(base, 1).support = EFF_LIFE_DEW;
  battleSlot(base, 4).support = EFF_SUN;
  battleSlot(base, 5).support = EFF_PARALYZE;
  battleSlot(base, 1).move = idxDe("Hydro Pump");
  BattleState explicito = base;
  for (int slot = 0; slot < 6; ++slot) {
    for (uint8_t& move : battleSlot(explicito, slot).moves) {
      CHECK_EQ(move, BATTLE_MOVE_STD);
      move = BATTLE_MOVE_STD;
    }
  }
  BattleLog original = {}, repetido = {};
  CHECK_EQ(battleRun(base, original), battleRun(explicito, repetido));
  CHECK(logsIguales(original, repetido));
  CHECK_EQ(base.rng, explicito.rng);
}

TEST(battle_ai, la_precision_cambia_el_mejor_par_y_cero_cuenta_como_cien) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.moves[0] = idxDe("Hydro Pump");
  a.moves[1] = idxDe("Flamethrower");
  CHECK_EQ(battleChoose(s, 0).move, a.moves[1]);
  a.moves[0] = idxDe("Rock Tomb");
  a.moves[1] = idxDe("Aerial Ace");
  CHECK_EQ(battleChoose(s, 0).move, a.moves[1]);
}

TEST(battle_ai, un_golpe_de_estado_no_ataca_si_el_apoyo_no_se_dispara) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.moves[0] = idxDe("Life Dew");
  a.moves[1] = idxDe("Tackle");
  CHECK_EQ(battleChoose(s, 0).move, a.moves[1]);
  a.moves[1] = idxDe("Amnesia");
  a.move = idxDe("Shadow Ball");
  const BattleAction action = battleChoose(s, 0);
  CHECK_EQ(action.effect, EFF_NONE);
  CHECK_EQ(action.move, BATTLE_MOVE_STD);
  CHECK_EQ(action.target, 3);
  BattleState control = s;
  battleSlot(control, 0).move = BATTLE_MOVE_STD;
  BattleLog log = {}, expected = {};
  battleSupportAction(s, log, action);
  battleAttack(control, expected, 0);
  CHECK(logsIguales(log, expected));
  CHECK_EQ(a.move, idxDe("Shadow Ball"));
}

TEST(battle_ai, el_desempate_usa_el_indice_del_golpe_y_luego_el_slot) {
  BattleState s = duelo();
  battleSlot(s, 4) = mon(TY_NORMAL);
  BattleMon& a = battleSlot(s, 0);
  a.moves[0] = idxDe("Scratch");
  a.moves[1] = idxDe("Pound");
  const BattleAction action = battleChoose(s, 0);
  CHECK_EQ(action.move, a.moves[1]);
  CHECK_EQ(action.target, 3);
}

TEST(battle_ai, sigue_a_follow_me_incluso_cuando_aparece_despues_de_elegir) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.moves[0] = idxDe("Flamethrower");
  a.moves[1] = idxDe("Ice Beam");
  battleSlot(s, 3) = mon(TY_STEEL);
  battleSlot(s, 3).hp = 90;
  battleSlot(s, 4) = mon(TY_DRAGON);
  battleSlot(s, 4).moves[0] = idxDe("Follow Me");
  const BattleAction antes = battleChoose(s, 0);
  CHECK_EQ(antes.target, 3);
  CHECK_EQ(antes.move, a.moves[0]);
  const BattleAction follow = battleChoose(s, 4);
  CHECK_EQ(follow.effect, EFF_REDIRECT);
  BattleLog log = {};
  battleSupportAction(s, log, follow);
  const BattleAction despues = battleChoose(s, 0);
  CHECK_EQ(despues.target, 4);
  CHECK_EQ(despues.move, a.moves[1]);
  battleSupportAction(s, log, antes);
  CHECK_EQ(log.ev[1].actor >> 4, 4);
  CHECK_EQ((int)log.ev[1].type, BE_ATTACK + 2);
}

TEST(battle_ai, cambia_el_blanco_caido_y_reemplaza_el_apoyo_invalidado_por_dano) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.moves[0] = idxDe("Charm");
  a.moves[1] = idxDe("Flamethrower");
  battleSlot(s, 3).st[0] = 180;
  battleSlot(s, 4) = mon(TY_GRASS);
  const BattleAction apoyo = battleChoose(s, 0);
  CHECK_EQ(apoyo.target, 3);
  CHECK_EQ(apoyo.effect, EFF_CHARM);
  a.cooldown = 1;
  battleSlot(s, 3).hp = 1;
  const BattleAction ataque = battleChoose(s, 0);
  CHECK_EQ(ataque.target, 3);
  CHECK_EQ(ataque.move, a.moves[1]);
  battleSlot(s, 3).hp = 0;
  BattleLog log = {};
  battleSupportAction(s, log, ataque);
  CHECK_EQ(log.ev[0].actor >> 4, 4);
  CHECK_EQ((int)log.ev[0].type, BE_ATTACK + 8);
  battleSlot(s, 4).hp = 200;
  log = {};
  battleSupportAction(s, log, apoyo);
  CHECK_EQ(log.ev[0].actor >> 4, 4);
  CHECK_EQ((int)log.ev[0].type, BE_ATTACK + 8);
}

TEST(battle_ai, la_prioridad_del_golpe_adelanta_la_accion_y_fake_out_reutiliza_el_apoyo) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.st[4] = 1;
  a.moves[0] = idxDe("Quick Attack");
  BattleLog log = {};
  CHECK(battleStep(s, log));
  CHECK_EQ(log.ev[1].actor & 15, 0);

  s = duelo();
  s.turn = 1;
  a.moves[0] = idxDe("Fake Out");
  const BattleAction flinch = battleChoose(s, 0);
  CHECK_EQ(flinch.move, a.moves[0]);
  CHECK_EQ(flinch.effect, EFF_FAKE_OUT);
  CHECK_EQ(flinch.priority, 3);
  log = {};
  battleSupportAction(s, log, flinch);
  CHECK(battleSlot(s, 3).flinched);
  s.turn = 2;
  const BattleAction ataque = battleChoose(s, 0);
  CHECK_EQ(ataque.move, a.moves[0]);
  CHECK_EQ(ataque.effect, EFF_NONE);
  CHECK_EQ(ataque.priority, 3);

  s.turn = 1;
  a.cooldown = 0;
  a.moves[0] = idxDe("Trick Room");
  const BattleAction trickRoom = battleChoose(s, 0);
  CHECK_EQ(trickRoom.effect, EFF_TRICK_ROOM);
  CHECK_EQ(trickRoom.priority, -7);
}

TEST(battle_ai, termina_un_tres_contra_tres_con_golpes_mixtos_sin_desbordar_el_log) {
  const uint8_t tipos[] = {TY_FIRE, TY_WATER, TY_NORMAL, TY_GRASS, TY_ICE, TY_GROUND};
  const char* golpes[6][4] = {
    {"Flamethrower", "Protect", "Air Slash", "Sunny Day"},
    {"Hydro Pump", "Life Dew", "Rain Dance", "Water Gun"},
    {"Quick Attack", "Fake Out", "Shadow Ball", "Helping Hand"},
    {"Leaf Blade", "Charm", "Poison Powder", "Earth Power"},
    {"Ice Beam", "Detect", "Hail", "Ice Shard"},
    {"Earthquake", "Trick Room", "Rock Tomb", "Recover"},
  };
  for (uint32_t seed = 1; seed <= 32; ++seed) {
    BattleState s = duelo();
    s.rng = seed;
    for (int slot = 0; slot < 6; ++slot) {
      BattleMon& m = battleSlot(s, slot);
      m = mon(tipos[slot]);
      for (int i = 0; i < 4; ++i) m.moves[i] = idxDe(golpes[slot][i]);
    }
    BattleLog log = {};
    CHECK(battleRun(s, log) < BATTLE_ONGOING);
    CHECK(!log.overflow);
    CHECK(log.n > 0);
    if (log.n) CHECK_EQ(log.ev[log.n - 1].type, BE_END);
  }
}
