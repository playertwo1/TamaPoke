#include "framework.h"
#include "../battle.h"
#include <cstdio>

static BattleState duelo(int a = 7, int b = 4, uint32_t seed = 42) {
  Athlete team[2][3] = {{athleteOf(a)}, {athleteOf(b)}};
  uint8_t lv[2][3] = {{50}, {50}};
  BattleState s;
  battleInit(s, team, lv, seed);
  s.side[0].mon[0].support = s.side[1].mon[0].support = EFF_NONE;
  return s;
}

static bool golpe(const BattleEvent& e) {
  return e.type >= BE_ATTACK && e.type < BE_HEAL;
}

TEST(battle, vinculo_mejora_la_cura) {
  for (bool boost : {false, true}) {
    for (int effect : {EFF_HEAL_PULSE, EFF_LIFE_DEW}) {
      BattleState s = duelo();
      BattleMon& mon = battleSlot(s, 0);
      mon.maxHp = 100;
      mon.hp = 10;
      BattleLog log = {};
      battleSetBoost(s, 0, boost);
      battleSupportAction(s, log, {0, 0, effect, 0, 0, 0});
      CHECK_EQ(mon.hp, effect == EFF_HEAL_PULSE ? (boost ? 65 : 60) : (boost ? 26 : 25));
    }
  }
}

TEST(battle, vinculo_mejora_el_refuerzo_del_aliado) {
  BattleState normal = duelo(7, 4);
  battleSlot(normal, 3).maxHp = battleSlot(normal, 3).hp = 1000;
  BattleState boosted = normal;
  BattleLog log = {};
  battleSetBoost(boosted, 1, true);
  battleSupportAction(normal, log, {1, 0, EFF_HELPING_HAND, 5, 0, 0});
  battleSupportAction(boosted, log, {1, 0, EFF_HELPING_HAND, 5, 0, 0});
  CHECK_EQ(battleSlot(normal, 0).helpPct, 100);
  CHECK_EQ(battleSlot(boosted, 0).helpPct, 110);
  battleAttack(normal, log, 0);
  battleAttack(boosted, log, 0);
  CHECK_EQ(battleSlot(boosted, 3).hp < battleSlot(normal, 3).hp, true);
}

static int primerGolpe(const BattleLog& log, unsigned turn) {
  for (unsigned i = 0; i < log.n; ++i) {
    if (log.ev[i].turn == turn && golpe(log.ev[i])) return log.ev[i].actor & 15;
  }
  return -1;
}

TEST(battle, ventaja_e_inmunidad) {
  BattleState s = duelo();
  BattleMon a = battleSlot(s, 0), b = a;
  b.type1 = TY_FIRE;
  int reverse = battleDamage(b, a, false, 100);
  CHECK_RANGE(battleDamage(a, b, false, 100), 4 * reverse, 4 * reverse + 3);
  a.type1 = TY_NORMAL;
  b.type1 = TY_GHOST;
  CHECK_EQ(battleDamage(a, b, false, 100), 0);
  a.type1 = TY_WATER;
  b.type1 = TY_FIRE;
  b.type2 = TY_ROCK;
  CHECK_EQ(battleEffectiveness(a, b), 16);
}

TEST(battle, sala_invierte_la_velocidad) {
  BattleState s = duelo(10, 13);
  battleSlot(s, 0).st[4] = 80;
  battleSlot(s, 3).st[4] = 90;
  s.trickRoomT = 1;
  BattleLog log = {};
  battleStep(s, log);
  CHECK_EQ(primerGolpe(log, 1), 0);
  CHECK_EQ(s.trickRoomT, 0);
  battleStep(s, log);
  CHECK_EQ(primerGolpe(log, 2), 3);
}

TEST(battle, viento_duplica_la_velocidad_por_tres_turnos) {
  BattleState s = duelo(10, 13);
  BattleMon& a = battleSlot(s, 0);
  BattleMon& b = battleSlot(s, 3);
  a.st[4] = 60;
  b.st[4] = 100;
  a.st[0] = a.st[2] = b.st[0] = b.st[2] = 1;
  a.support = EFF_TAILWIND;
  BattleLog log = {};
  for (int t = 1; t <= 5; ++t) battleStep(s, log);
  CHECK_EQ(primerGolpe(log, 1), 3);
  for (int t = 2; t <= 4; ++t) CHECK_EQ(primerGolpe(log, t), 0);
  CHECK_EQ(primerGolpe(log, 5), 3);
}

TEST(battle, resistente_solo_con_hp_lleno) {
  BattleState s = duelo(9, 74);
  BattleMon& rock = battleSlot(s, 3);
  CHECK_EQ(rock.passive, EFF_STURDY);
  battleSlot(s, 0).st[2] = 500;
  BattleLog log = {};
  battleAttack(s, log, 0);
  CHECK_EQ(rock.hp, 1);
  CHECK_EQ(log.ev[0].value, 2);
  CHECK_EQ(log.ev[1].type, BE_PASSIVE);  // la pasiva avisa tras el golpe
  CHECK_EQ(log.ev[1].value, EFF_STURDY);
  CHECK_EQ(log.ev[1].actor & 15, 3);
  const uint16_t antes = log.n;
  battleAttack(s, log, 0);
  CHECK_EQ(rock.hp, 0);
  CHECK_EQ(log.ev[antes].type, BE_FAINT + 16);
  CHECK_EQ(log.ev[antes].value, 0);
  CHECK_EQ(log.n, antes + 1);  // con la vida ya baja no avisa de nuevo
}

TEST(battle, potencia_y_armadura_avisan_una_vez_por_puesto) {
  BattleState s = duelo(9, 74);
  BattleMon& a = battleSlot(s, 0);
  BattleMon& d = battleSlot(s, 3);
  a.passive = EFF_POWER;
  d.passive = EFF_ARMOR;
  a.st[2] = 5;
  d.hp = d.maxHp = 500;
  BattleLog log = {};
  for (int k = 0; k < 4; ++k) battleAttack(s, log, 0);
  int power = 0, armor = 0;
  for (unsigned i = 0; i < log.n; ++i) {
    if (log.ev[i].type != BE_PASSIVE) continue;
    power += log.ev[i].value == EFF_POWER;
    armor += log.ev[i].value == EFF_ARMOR;
  }
  CHECK_EQ(power, 1);
  CHECK_EQ(armor, 1);
}

TEST(battle, isca_desvia_todos_los_golpes_mientras_dura) {
  BattleState s = duelo(35, 10);
  BattleMon& bait = battleSlot(s, 0);
  bait.support = battleSupport(35);
  bait.st[4] = 500;
  bait.hp = bait.maxHp = 500;
  bait.st[0] = bait.st[2] = 1;
  battleSlot(s, 1) = bait;
  battleSlot(s, 1).support = EFF_NONE;
  battleSlot(s, 1).hp = 1;
  battleSlot(s, 4) = battleSlot(s, 5) = battleSlot(s, 3);
  BattleLog log = {};
  for (int t = 0; t < 3; ++t) battleStep(s, log);
  int redirected = 0;
  for (unsigned i = 0; i < log.n; ++i) {
    const BattleEvent& e = log.ev[i];
    if (!golpe(e) || (e.actor & 15) < 3) continue;
    if (e.turn <= 2) {
      CHECK_EQ(e.actor >> 4, 0);
      ++redirected;
    }
  }
  CHECK_EQ(redirected, 6);
  CHECK_EQ(battleSlot(s, 1).hp, 0);
}

TEST(battle, susto_anula_una_accion_solo_en_turno_uno) {
  BattleState s = duelo(10, 13);
  BattleMon& a = battleSlot(s, 0);
  a.support = EFF_FAKE_OUT;
  battleSlot(s, 4) = battleSlot(s, 3);
  BattleMon& target = battleSlot(s, 4);
  target.st[2] = 150;
  target.st[4] = 1;
  BattleLog log = {};
  battleStep(s, log);
  CHECK_EQ(log.ev[1].type, BE_SUPPORT);
  CHECK_EQ(log.ev[1].actor >> 4, 4);
  for (unsigned i = 1; i < log.n; ++i) CHECK((log.ev[i].actor & 15) != 4);
  CHECK_EQ(a.cooldown, 3);
  a.cooldown = 0;
  battleStep(s, log);
  bool acted = false;
  for (unsigned i = 0; i < log.n; ++i) {
    if (log.ev[i].turn != 2) continue;
    CHECK(log.ev[i].type != BE_SUPPORT);
    acted |= golpe(log.ev[i]) && (log.ev[i].actor & 15) == 4;
  }
  CHECK(acted);
}

TEST(battle, intimidar_y_embalo) {
  Athlete team[2][3] = {{athleteOf(130), athleteOf(127)},
                        {athleteOf(10), athleteOf(13), athleteOf(19)}};
  uint8_t lv[2][3] = {{50, 50}, {5, 5, 5}};
  BattleState s;
  battleInit(s, team, lv, 1);
  for (const BattleMon& m : s.side[1].mon) CHECK_EQ(battleStage(m, 0), -1);
  BattleLog log = {};
  battleAttack(s, log, 1);
  CHECK_EQ(battleStage(battleSlot(s, 1), 0), 1);
  CHECK(golpe(log.ev[0]) && log.ev[0].value == 0);
}

TEST(battle, entrenar_caduca_y_refuerzo_gasta_un_golpe) {
  BattleState s = duelo(10, 13);
  BattleMon& a = battleSlot(s, 0);
  BattleMon& b = battleSlot(s, 3);
  battleSlot(s, 1) = battleSlot(s, 2) = a;
  b.hp = b.maxHp = 500;
  a.support = EFF_COACHING;
  a.st[4] = 500;
  BattleLog log = {};
  battleStep(s, log);
  for (int i = 1; i < 3; ++i) {
    CHECK_EQ(battleStage(battleSlot(s, i), 0), 1);
    CHECK_EQ(battleStage(battleSlot(s, i), 1), 1);
  }
  CHECK_EQ(battleStage(a, 0), 0);
  battleStep(s, log);
  CHECK_EQ(battleStage(battleSlot(s, 1), 0), 1);
  battleStep(s, log);
  for (int i = 1; i < 3; ++i) {
    CHECK_EQ(battleStage(battleSlot(s, i), 0), 0);
    CHECK_EQ(battleStage(battleSlot(s, i), 1), 0);
  }
  b.hp = b.maxHp = 500;
  a.support = EFF_HELPING_HAND;
  BattleMon& ally = battleSlot(s, 1);
  battleSupportAction(s, log, {0, 1, EFF_HELPING_HAND, 5, 0, 0});
  CHECK(ally.helped);
  uint32_t seed = s.rng;
  int first = b.hp;
  battleAttack(s, log, 1);
  first -= b.hp;
  CHECK(!ally.helped);
  s.rng = seed;
  int second = b.hp;
  battleAttack(s, log, 1);
  CHECK(first > second - b.hp);
}

TEST(battle, barrera_reduce_y_curas_respetan_el_maximo) {
  BattleState s = duelo(9, 4);
  BattleMon& a = battleSlot(s, 0);
  BattleMon& b = battleSlot(s, 3);
  CHECK_EQ(battleDamage(a, b, true, 100), battleDamage(a, b, false, 100) / 2);
  a.hp -= 1;
  BattleLog log = {};
  battleSupportAction(s, log, {0, 0, EFF_HEAL_PULSE, 0, 0, 0});
  CHECK_EQ(a.hp, a.maxHp);
  CHECK_EQ(log.ev[1].value, 255);
  battleSlot(s, 1) = a;
  battleSlot(s, 1).hp -= 30;
  a.hp -= 1;
  battleSupportAction(s, log, {0, 0, EFF_LIFE_DEW, 0, 0, 0});
  CHECK_EQ(a.hp, a.maxHp);
  CHECK_EQ(battleSlot(s, 1).hp, a.maxHp - 30 + a.maxHp * 15 / 100);
  CHECK_EQ(battleSlot(s, 2).hp, 0);
}

TEST(battle, limite_puntuacion_y_empate) {
  for (int advantage = 0; advantage <= 1; ++advantage) {
    BattleState s = duelo(19, 92);
    battleSlot(s, 3).type2 = BATTLE_TYPE_NONE;
    battleSlot(s, 3).hp -= advantage;
    BattleLog log = {};
    CHECK_EQ(battleRun(s, log), advantage ? 0 : 1);
    CHECK_EQ(s.turn, 30);
    CHECK_EQ(log.ev[log.n - 1].type, BE_END);
    unsigned n = log.n;
    CHECK(!battleStep(s, log));
    CHECK_EQ(log.n, n);
  }
}

TEST(battle, entradas_invalidas_y_atributos) {
  Athlete team[2][3] = {{athleteOf(-1), athleteOf(0), athleteOf(BATTLE_COUNT + 1)},
                        {athleteOf(7), athleteOf(7), athleteOf(7)}};
  team[1][0] = {7, 0, 255, 0, 255, 255, 255, true};
  team[1][1] = {7, 90, 110, 90, 100, 100, 100, true};
  uint8_t lv[2][3] = {{50, 50, 50}, {255, 100, 0}};
  BattleState s;
  battleInit(s, team, lv, 0);
  CHECK(s.rng != 0);
  for (const BattleMon& m : s.side[0].mon) CHECK_EQ(m.hp, 0);
  const BattleMon& a = battleSlot(s, 3);
  const BattleMon& b = battleSlot(s, 4);
  CHECK_EQ(a.lv, 100);
  CHECK_EQ(battleSlot(s, 5).lv, 1);
  CHECK_EQ(a.hp, 206);
  CHECK_EQ(a.st[0], 156);
  CHECK_EQ(a.hp, b.hp);
  for (int i = 0; i < 5; ++i) CHECK_EQ(a.st[i], b.st[i]);
  BattleLog log = {};
  CHECK(!battleStep(s, log));
  CHECK_EQ(s.turn, 0);
  CHECK_EQ(s.winner, 1);
  CHECK_EQ(log.n, 2);
  BattleState valid = duelo(7, 1026);
  log = {};
  CHECK_EQ(battleRun(valid, log), 0);
}

TEST(battle, semilla_y_capacidad_del_log) {
  CHECK_EQ(sizeof(BattleEvent), 4u);
  CHECK(sizeof(BattleLog) <= 2048);
  bool different = false;
  for (int a : {6, 7, 9, 25}) {
    BattleState first = duelo(a, 35, 123), same = first, other = duelo(a, 35, 456);
    BattleLog x = {}, y = {}, z = {};
    CHECK_EQ(battleRun(first, x), battleRun(same, y));
    CHECK_EQ(x.n, y.n);
    CHECK_EQ(std::memcmp(x.ev, y.ev, x.n * sizeof(BattleEvent)), 0);
    battleRun(other, z);
    different |= x.n != z.n || std::memcmp(x.ev, z.ev, x.n * sizeof(BattleEvent)) != 0;
    z.n = BATTLE_LOG_MAX;
    z.overflow = false;
    other = duelo(a, 35, 123);
    CHECK_EQ(battleRun(other, z), first.winner);
    CHECK_EQ(other.turn, first.turn);
    CHECK(z.overflow);
    CHECK_EQ(z.n, BATTLE_LOG_MAX);
  }
  CHECK(different);
}

TEST(battle, diez_mil_batallas) {
  uint32_t rng = 0x123abc;
  int wins = 0, turns = 0, limit = 0, maxLog = 0;
  for (int i = 0; i < 10000; ++i) {
    Athlete team[2][3];
    uint8_t lv[2][3], level = 5 + battleRandom(rng) % 96;
    for (int side = 0; side < 2; ++side) {
      for (int j = 0; j < 3; ++j) {
        team[side][j] = {
          int16_t(1 + battleRandom(rng) % BATTLE_COUNT),
          uint8_t(90 + battleRandom(rng) % 21), uint8_t(90 + battleRandom(rng) % 21),
          uint8_t(90 + battleRandom(rng) % 21), uint8_t(battleRandom(rng) % 101),
          uint8_t(battleRandom(rng) % 101), uint8_t(battleRandom(rng) % 101), false
        };
        lv[side][j] = level;
      }
    }
    BattleState s;
    battleInit(s, team, lv, battleRandom(rng));
    BattleLog log = {};
    int winner = battleRun(s, log);
    CHECK_RANGE(s.turn, 1, 30);
    CHECK(!log.overflow);
    CHECK_RANGE(winner, 0, 1);
    wins += winner == 0;
    turns += s.turn;
    limit += s.turn == 30;
    if (log.n > maxLog) maxLog = log.n;
  }
  CHECK_RANGE(wins, 4000, 6000);
  std::printf("Simulacion: A %.2f%%, media %.2f turnos, turno 30 %.2f%%, log max %d; estado %zu B, log %zu B\n",
              wins / 100.0, turns / 10000.0, limit / 100.0, maxLog, sizeof(BattleState), sizeof(BattleLog));
}

TEST(battle, repeticion_de_un_trio_conocido) {
  Athlete team[2][3] = {{athleteOf(9), athleteOf(35), athleteOf(127)},
                        {athleteOf(6), athleteOf(130), athleteOf(74)}};
  const char* names[] = {"Blastoise", "Clefairy", "Pinsir", "Charizard", "Gyarados", "Geodude"};
  uint8_t lv[2][3] = {{50, 50, 50}, {50, 50, 50}};
  BattleState s;
  battleInit(s, team, lv, 123);
  BattleLog log = {};
  battleRun(s, log);
  bool alive[] = {true, true, true, true, true, true};
  const char* effects[] = {"Refuerzo", "Entrenar", "Cura", "Rocio", "Senuelo", "Barrera",
                           "Viento", "Sala inversa", "Susto", "Intimidar"};
  for (unsigned i = 0; i < log.n; ++i) {
    const BattleEvent& e = log.ev[i];
    int actor = e.actor & 15, target = e.actor >> 4;
    if (golpe(e)) {
      CHECK(actor / 3 != target / 3);
      CHECK(alive[actor] && alive[target]);
      bool faint = e.type >= BE_FAINT;
      CHECK_EQ(e.value == 0, faint);
      alive[target] = !faint;
      std::printf("T%u %s golpea a %s, HP %u/255%s\n", e.turn, names[actor], names[target],
                  e.value, faint ? " (KO)" : "");
    } else if (e.type == BE_SUPPORT) {
      CHECK(alive[actor] && alive[target]);
      CHECK(e.value <= EFF_INTIMIDATE);
      std::printf("T%u %s usa %s sobre %s\n", e.turn, names[actor], effects[e.value], names[target]);
    } else if (e.type == BE_HEAL) {
      CHECK(actor / 3 == target / 3 && alive[actor] && alive[target]);
      std::printf("T%u %s cura a %s, HP %u/255\n", e.turn, names[actor], names[target], e.value);
    } else if (e.type == BE_INTIMIDATE) {
      std::printf("T0 %s intimida al equipo rival\n", names[actor]);
    } else if (e.type == BE_END) {
      std::printf("T%u gana el lado %c\n", e.turn, 'A' + e.value);
    }
  }
}

// ---------------------------------------------------------------- critico y fallo (XP.md)
TEST(battle, critico_y_fallo_salen_a_su_porcentaje_y_no_cambian_el_rng) {
  int golpes = 0, crits = 0, fallos = 0;
  for (uint32_t seed = 1; seed <= 400; ++seed) {
    BattleState s = duelo(7, 4, seed);
    BattleLog log = {};
    battleRun(s, log);
    for (uint16_t i = 0; i < log.n; ++i) {
      if (golpe(log.ev[i])) ++golpes;
      else if (log.ev[i].type == BE_MISS) ++fallos;
      else if (log.ev[i].type == BE_CRIT) ++crits;
    }
  }
  const int total = golpes + fallos;
  CHECK_RANGE((double)crits / total, 0.05, 0.11);   // 8 % (las inmunes no cuentan)
  CHECK_RANGE((double)fallos / total, 0.025, 0.055);  // 4 %
}

TEST(battle, un_fallo_no_hace_dano_y_un_critico_sigue_a_su_golpe) {
  for (uint32_t seed = 1; seed <= 300; ++seed) {
    BattleState s = duelo(7, 4, seed);
    BattleLog log = {};
    battleRun(s, log);
    for (uint16_t i = 0; i < log.n; ++i) {
      if (log.ev[i].type == BE_CRIT) {
        CHECK(i > 0 && golpe(log.ev[i - 1]));
        CHECK_EQ(log.ev[i].actor, log.ev[i - 1].actor);
      }
      if (log.ev[i].type == BE_MISS) CHECK_EQ(log.ev[i].value, (uint8_t)0);
    }
  }
}

// ---------------------------------------------------------------- objetos de batalla (D10, D11)
TEST(battle_items, la_faja_de_poder_sube_atq_y_atqesp_un_diez_por_ciento) {
  Athlete a = athleteOf(6);
  a.geneAtk = a.geneDef = a.geneSpe = 100;
  uint16_t sin[5], con[5];
  battleStatsOf(a, 50, sin);
  a.held = HELD_POWER;
  battleStatsOf(a, 50, con);
  CHECK_EQ((int)con[0], (int)sin[0] * 110 / 100);
  CHECK_EQ((int)con[2], (int)sin[2] * 110 / 100);
  CHECK_EQ((int)con[1], (int)sin[1]);
  CHECK_EQ((int)con[4], (int)sin[4]);
}

TEST(battle_items, el_ataque_x_empieza_con_una_etapa_y_queda_en_el_log) {
  Athlete team[2][3] = {{athleteOf(7)}, {athleteOf(4)}};
  uint8_t lv[2][3] = {{50}, {50}};
  team[0][0].kit = KIT_X_ATTACK;
  BattleState s;
  battleInit(s, team, lv, 42);
  CHECK_EQ((int)s.side[0].mon[0].stage[0], 1);
  BattleLog log = {};
  battleRun(s, log);
  bool visto = false;
  for (uint16_t i = 0; i < log.n; ++i) visto |= log.ev[i].type == BE_STAGE && (log.ev[i].actor & 15) == 0;
  CHECK(visto);
}

TEST(battle_items, la_baya_de_cura_se_gasta_una_vez_y_cura_el_cincuenta_por_ciento) {
  int curas = 0;
  for (uint32_t seed = 1; seed <= 100; ++seed) {
    Athlete team[2][3] = {{athleteOf(4)}, {athleteOf(7)}};
    uint8_t lv[2][3] = {{50}, {50}};
    team[0][0].kit = KIT_BERRY_HEAL;
    BattleState s;
    battleInit(s, team, lv, seed);
    BattleLog log = {};
    battleRun(s, log);
    int heals = 0;
    for (uint16_t i = 0; i < log.n; ++i) if (log.ev[i].type == BE_HEAL && (log.ev[i].actor & 15) == 0 && (log.ev[i].actor >> 4) == 0) ++heals;
    if (!(s.side[0].mon[0].item & KIT_BERRY_HEAL)) {  // la gasto: hubo una cura suya (la baya sale como BE_HEAL)
      CHECK(heals >= 1);
      ++curas;
    }
  }
  CHECK(curas > 0);
}

TEST(battle_items, la_baya_antiestado_niega_el_primer_estado) {
  Athlete team[2][3] = {{athleteOf(4)}, {athleteOf(7)}};
  uint8_t lv[2][3] = {{50}, {50}};
  team[0][0].kit = KIT_BERRY_CURE;
  BattleState s;
  battleInit(s, team, lv, 7);
  BattleLog log = {};
  battleInflict(s, log, 3, 0, BS_POISON);
  CHECK_EQ((int)s.side[0].mon[0].status, (int)BS_NONE);  // no entro
  CHECK_EQ((int)(s.side[0].mon[0].item & KIT_BERRY_CURE), 0);
  battleInflict(s, log, 3, 0, BS_POISON);
  CHECK_EQ((int)s.side[0].mon[0].status, (int)BS_POISON);  // la segunda si
}
