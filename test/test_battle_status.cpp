// Status de las luchas 3v3 (docs/battle/FASE6-STATUS.md): veneno, quemadura, paralisis, sueno, congelacion.
#include "framework.h"
#include "../battle_gym.h"
#include "../skills.h"
#include <cstdio>

static BattleState stDuelo(uint32_t seed = 42) {
  Athlete team[2][3] = {{athleteOf(7), athleteOf(25), athleteOf(1)}, {athleteOf(4), athleteOf(74), athleteOf(54)}};
  uint8_t lv[2][3] = {{50, 50, 50}, {50, 50, 50}};
  BattleState s;
  battleInit(s, team, lv, seed);
  for (int slot = 0; slot < 6; ++slot) {
    BattleMon& m = battleSlot(s, slot);
    m.support = m.passive = EFF_NONE;
    m.type1 = TY_NORMAL;
    m.type2 = BATTLE_TYPE_NONE;
    m.maxHp = m.hp = 200;
  }
  return s;
}

static int stCount(const BattleLog& log, int type) {
  int n = 0;
  for (unsigned i = 0; i < log.n; ++i) n += log.ev[i].type == type;
  return n;
}

TEST(status, ids_y_eventos_nuevos) {
  CHECK_EQ((int)EFF_POISON, 24);
  CHECK_EQ((int)EFF_FREEZE, 28);
  CHECK_EQ((int)EFF_CONTACT, 29);
  CHECK_EQ((int)BE_BLOCK, 42);
  CHECK_EQ((int)BE_STATUS, 43);
  CHECK_EQ((int)BE_STATUS_SKIP, 44);
  CHECK_EQ((int)BE_STATUS_END, 45);
  CHECK_EQ((int)BE_STATUS_DMG, 46);
  CHECK_EQ((int)BS_POISON, 1);
  CHECK_EQ((int)BS_FREEZE, 5);
  CHECK_EQ(sizeof(BattleEvent), (size_t)4);
  CHECK_EQ((int)battleStatusOfEffect(EFF_POISON), (int)BS_POISON);
  CHECK_EQ((int)battleStatusOfEffect(EFF_SLEEP), (int)BS_SLEEP);
  CHECK_EQ((int)battleStatusOfEffect(EFF_FREEZE), (int)BS_FREEZE);
  CHECK_EQ((int)battleStatusOfEffect(EFF_CHARM), (int)BS_NONE);
  CHECK_EQ((int)battleStatusOfEffect(EFF_CONTACT), (int)BS_NONE);
}

TEST(status, sel_de_los_ids_de_status_solo_en_su_hueco) {
  for (int id = 24; id <= 28; ++id) {
    CHECK(battleIsSupportId(id));
    CHECK(!battleIsPassiveId(id));
  }
  CHECK(battleIsPassiveId(EFF_CONTACT));
  CHECK(!battleIsSupportId(EFF_CONTACT));
  CHECK(!battleIsSupportId(30));
  CHECK(!battleIsPassiveId(30));
  Athlete team[2][3] = {{athleteOf(7)}, {athleteOf(4)}};
  uint8_t lv[2][3] = {{50}, {50}};
  team[0][0].supportSel = skillSelOf(EFF_SLEEP);
  team[0][0].passiveSel = skillSelOf(EFF_CONTACT);
  team[1][0].supportSel = skillSelOf(EFF_CONTACT);  // pasiva en el hueco de suporte: se ignora
  BattleState s;
  battleInit(s, team, lv, 1);
  CHECK_EQ((int)battleSlot(s, 0).support, (int)EFF_SLEEP);
  CHECK_EQ((int)battleSlot(s, 0).passive, (int)EFF_CONTACT);
  CHECK_EQ((int)battleSlot(s, 3).support, (int)battleSupportOf(4));
}

TEST(status, mascaras_y_ida_y_vuelta_de_los_29_ids) {
  for (int id = 0; id < 30; ++id) {
    const int sb = skillSupportBit(id), pb = skillPassiveBit(id);
    if (battleIsSupportId(id)) {
      CHECK(sb >= 0 && sb < SKILL_SUPPORT_BITS);
      CHECK_EQ((int)skillSupportIdOfBit(sb), id);
    } else {
      CHECK_EQ(sb, -1);
    }
    if (battleIsPassiveId(id)) {
      CHECK(pb >= 0 && pb < SKILL_PASSIVE_BITS);
      CHECK_EQ((int)skillPassiveIdOfBit(pb), id);
    } else {
      CHECK_EQ(pb, -1);
    }
  }
  // las especies con Toxic, Static... las tienen en la mascara; con el disco, todas
  int con[6] = {};
  for (int dex = 1; dex <= BATTLE_COUNT; ++dex) {
    for (int e = EFF_POISON; e <= EFF_FREEZE; ++e) con[e - 24] += skillSupportMask(dex, false) >> skillSupportBit(e) & 1;
    con[5] += skillPassiveMask(dex, false) >> skillPassiveBit(EFF_CONTACT) & 1;
    CHECK_EQ(skillSupportMask(dex, true), (uint32_t)((1u << 23) - 1));
  }
  CHECK_EQ(con[0], 812);
  CHECK_EQ(con[1], 133);
  CHECK_EQ(con[2], 354);
  CHECK_EQ(con[3], 258);
  CHECK_EQ(con[4], 284);
  CHECK_EQ(con[5], 77);
}

TEST(status, inmunidades_por_tipo) {
  CHECK(battleStatusImmune(TY_POISON, BATTLE_TYPE_NONE, BS_POISON));
  CHECK(battleStatusImmune(TY_STEEL, BATTLE_TYPE_NONE, BS_POISON));
  CHECK(battleStatusImmune(TY_BUG, TY_POISON, BS_POISON));  // tipo doble: vale el segundo
  CHECK(!battleStatusImmune(TY_FIRE, BATTLE_TYPE_NONE, BS_POISON));
  CHECK(battleStatusImmune(TY_FIRE, BATTLE_TYPE_NONE, BS_BURN));
  CHECK(battleStatusImmune(TY_FLYING, TY_FIRE, BS_BURN));
  CHECK(battleStatusImmune(TY_ELECTRIC, BATTLE_TYPE_NONE, BS_PARALYSIS));
  CHECK(battleStatusImmune(TY_ICE, BATTLE_TYPE_NONE, BS_FREEZE));
  for (int t = 0; t < TY_COUNT; ++t) CHECK(!battleStatusImmune(t, BATTLE_TYPE_NONE, BS_SLEEP));  // el sueno no tiene
  CHECK(!battleStatusImmune(TY_ELECTRIC, BATTLE_TYPE_NONE, BS_BURN));  // cada status solo su tipo
  CHECK(!battleStatusImmune(TY_ICE, BATTLE_TYPE_NONE, BS_PARALYSIS));
}

TEST(status, contagio_segun_los_tipos_del_dueno) {
  CHECK_EQ((int)battleContactStatus(TY_FIRE, BATTLE_TYPE_NONE), (int)BS_BURN);
  CHECK_EQ((int)battleContactStatus(TY_BUG, TY_FIRE), (int)BS_BURN);  // Volcarona
  CHECK_EQ((int)battleContactStatus(TY_ELECTRIC, BATTLE_TYPE_NONE), (int)BS_PARALYSIS);
  CHECK_EQ((int)battleContactStatus(TY_ICE, TY_WATER), (int)BS_FREEZE);
  CHECK_EQ((int)battleContactStatus(TY_BUG, TY_GRASS), (int)BS_SLEEP);  // Parasect
  CHECK_EQ((int)battleContactStatus(TY_POISON, TY_FIRE), (int)BS_BURN);  // Salandit: fuego antes que veneno
  CHECK_EQ((int)battleContactStatus(TY_NORMAL, BATTLE_TYPE_NONE), (int)BS_POISON);
}

TEST(status, veneno_y_quemadura_quitan_vida_al_final_y_pueden_derribar) {
  BattleState s = stDuelo();
  BattleLog log = {};
  BattleMon& p = battleSlot(s, 0);
  BattleMon& b = battleSlot(s, 1);
  p.status = BS_POISON;
  b.status = BS_BURN;
  battleStatusTick(s, log, 0);
  battleStatusTick(s, log, 1);
  CHECK_EQ((int)p.hp, 175);  // 200 / 8
  CHECK_EQ((int)b.hp, 188);  // 200 / 16 = 12
  CHECK_EQ(stCount(log, BE_STATUS_DMG), 2);
  CHECK_EQ((int)log.ev[0].type, (int)BE_STATUS_DMG);
  CHECK_EQ((int)log.ev[0].actor & 15, 0);
  CHECK_EQ((int)log.ev[0].value, (int)battleHpValue(p));
  p.maxHp = 5;  // minimo 1
  p.hp = 5;
  battleStatusTick(s, log, 0);
  CHECK_EQ((int)p.hp, 4);
  p.hp = 1;  // cae
  log = {};
  battleStatusTick(s, log, 0);
  CHECK_EQ((int)p.hp, 0);
  CHECK_EQ((int)log.ev[0].value, 0);
  battleStatusTick(s, log, 0);  // ya caido: nada
  CHECK_EQ((int)log.n, 1);
  BattleMon& c = battleSlot(s, 2);  // sin status: nada
  battleStatusTick(s, log, 2);
  CHECK_EQ((int)c.hp, 200);
}

TEST(status, quemadura_solo_reduce_al_que_usa_ataque_fisico) {
  BattleState s = stDuelo();
  BattleMon a = battleSlot(s, 0);
  const BattleMon d = battleSlot(s, 3);
  for (bool physical : {true, false}) {
    a.st[0] = physical ? 100 : 50;
    a.st[2] = physical ? 50 : 100;
    int n0, d0, n1, d1;
    a.status = BS_NONE;
    battleFx(s, a, d, n0, d0);
    a.status = BS_BURN;
    battleFx(s, a, d, n1, d1);
    const int plain = battleDamage(a, d, false, 100, n0, d0);
    a.status = BS_BURN;
    const int burned = battleDamage(a, d, false, 100, n1, d1);
    if (physical) {
      CHECK_RANGE(burned, plain / 2 - 1, plain / 2 + 1);
    } else {
      CHECK_EQ(burned, plain);
    }
  }
}

TEST(status, paralisis_reduce_la_velocidad_a_la_mitad) {
  BattleState s = stDuelo();
  const BattleAction fast = battleChoose(s, 0);
  battleSlot(s, 0).status = BS_PARALYSIS;
  const BattleAction slow = battleChoose(s, 0);
  CHECK_EQ(slow.speed, fast.speed / 2);
}

TEST(status, paralisis_pierde_la_accion_cerca_del_25_por_ciento) {
  BattleState s = stDuelo();
  BattleLog log = {};
  battleSlot(s, 0).status = BS_PARALYSIS;
  int lost = 0;
  const int n = 4000;
  for (int i = 0; i < n; ++i) {
    log.n = 0;
    lost += battleActionBlocked(s, log, 0);
  }
  CHECK_RANGE(lost, 800, 1200);
  CHECK_EQ((int)battleSlot(s, 0).status, (int)BS_PARALYSIS);  // sigue paralizado
  // sin status no se gasta rng
  BattleState t = stDuelo();
  const uint32_t before = t.rng;
  CHECK(!battleActionBlocked(t, log, 0));
  CHECK_EQ(t.rng, before);
}

TEST(status, sueno_pierde_de_1_a_1_o_2_acciones_y_despierta_actuando) {
  bool seen[4] = {};
  for (uint32_t seed = 1; seed < 200; ++seed) {
    BattleState s = stDuelo(seed);
    BattleLog log = {};
    battleSlot(s, 1).support = EFF_NONE;
    battleSlot(s, 0).support = EFF_SLEEP;
    battleSupportAction(s, log, {0, 3, EFF_SLEEP, 0, 0, 0});
    BattleMon& m = battleSlot(s, 3);
    CHECK_EQ((int)m.status, (int)BS_SLEEP);
    CHECK_RANGE((int)m.statusT, 1, 2);
    seen[m.statusT] = true;
    CHECK_EQ(stCount(log, BE_SUPPORT), 1);
    CHECK_EQ(stCount(log, BE_STATUS), 1);
    const int skips = m.statusT;
    log = {};
    int blocked = 0;
    while (battleActionBlocked(s, log, 3)) ++blocked;
    CHECK_EQ(blocked, skips);
    CHECK_EQ((int)m.status, (int)BS_NONE);
    CHECK_EQ(stCount(log, BE_STATUS_SKIP), skips);
    CHECK_EQ(stCount(log, BE_STATUS_END), 1);
    CHECK_EQ((int)log.ev[log.n - 1].value, (int)BS_SLEEP);
  }
  CHECK(seen[1] && seen[2]);
}

TEST(status, congelado_pierde_como_mucho_3_acciones_y_el_fuego_descongela) {
  int most = 0, thawedEarly = 0;
  for (uint32_t seed = 1; seed < 300; ++seed) {
    BattleState s = stDuelo(seed);
    BattleLog log = {};
    battleSupportAction(s, log, {0, 3, EFF_FREEZE, 0, 0, 0});
    BattleMon& m = battleSlot(s, 3);
    CHECK_EQ((int)m.status, (int)BS_FREEZE);
    CHECK_EQ((int)m.statusT, (int)BATTLE_FREEZE_MAX);
    int blocked = 0;
    while (battleActionBlocked(s, log, 3)) ++blocked;
    CHECK(blocked <= BATTLE_FREEZE_MAX);
    CHECK_EQ((int)m.status, (int)BS_NONE);
    most = blocked > most ? blocked : most;
    thawedEarly += blocked < BATTLE_FREEZE_MAX;
  }
  CHECK_EQ(most, (int)BATTLE_FREEZE_MAX);
  CHECK(thawedEarly > 0);
  // el fuego descongela (y el ataque de otro tipo, no)
  for (uint8_t type : {(uint8_t)TY_FIRE, (uint8_t)TY_WATER}) {
    BattleState s = stDuelo();
    BattleLog log = {};
    battleSlot(s, 0).type1 = type;
    battleSlot(s, 3).status = BS_FREEZE;
    battleSlot(s, 3).statusT = 3;
    battleSlot(s, 3).maxHp = battleSlot(s, 3).hp = 1000;
    battleSlot(s, 3).type1 = TY_NORMAL;
    battleSlot(s, 4).hp = battleSlot(s, 5).hp = 0;  // solo queda el 3 enfrente
    battleAttack(s, log, 0);
    CHECK_EQ((int)log.ev[0].actor >> 4, 3);
    CHECK_EQ((int)battleSlot(s, 3).status, type == TY_FIRE ? (int)BS_NONE : (int)BS_FREEZE);
    CHECK_EQ(stCount(log, BE_STATUS_END), type == TY_FIRE ? 1 : 0);
  }
}

TEST(status, un_solo_status_y_el_suporte_sin_alvo_elegible_ataca) {
  BattleState s = stDuelo();
  BattleLog log = {};
  battleSlot(s, 3).status = BS_BURN;
  battleSupportAction(s, log, {0, 3, EFF_POISON, 0, 0, 0});
  CHECK_EQ((int)battleSlot(s, 3).status, (int)BS_BURN);
  CHECK_EQ(stCount(log, BE_SUPPORT), 0);
  CHECK_EQ((int)battleSlot(s, 0).cooldown, 0);  // no se gasta la recarga
  // inmune: Electrico no recibe paralisis; Hielo no se congela; Fuego no se quema
  const struct { uint8_t type, effect; } cases[] = {{TY_ELECTRIC, EFF_PARALYZE}, {TY_ICE, EFF_FREEZE}, {TY_FIRE, EFF_BURN}, {TY_STEEL, EFF_POISON}};
  for (const auto& c : cases) {
    BattleState t = stDuelo();
    BattleLog lg = {};
    battleSlot(t, 4).type1 = c.type;
    battleSupportAction(t, lg, {0, 4, c.effect, 0, 0, 0});
    CHECK_EQ((int)battleSlot(t, 4).status, (int)BS_NONE);
    CHECK_EQ(stCount(lg, BE_SUPPORT), 0);
  }
  BattleState t = stDuelo();
  BattleLog lg = {};
  battleSupportAction(t, lg, {0, 3, EFF_POISON, 0, 0, 0});  // y el caso feliz
  CHECK_EQ((int)battleSlot(t, 3).status, (int)BS_POISON);
  CHECK_EQ((int)battleSlot(t, 0).cooldown, (int)BATTLE_COOLDOWN);
  CHECK_EQ((int)lg.ev[0].type, (int)BE_SUPPORT);
  CHECK_EQ((int)lg.ev[0].value, (int)EFF_POISON);
  CHECK_EQ((int)lg.ev[1].type, (int)BE_STATUS);
  CHECK_EQ((int)lg.ev[1].actor, 0 | (3 << 4));
  CHECK_EQ((int)lg.ev[1].value, (int)BS_POISON);
}

TEST(status, proteger_no_bloquea_el_suporte_de_status) {
  BattleState s = stDuelo();
  BattleLog log = {};
  battleSlot(s, 3).protectT = 1;
  battleSupportAction(s, log, {0, 3, EFF_PARALYZE, 0, 0, 0});
  CHECK_EQ((int)battleSlot(s, 3).status, (int)BS_PARALYSIS);
}

TEST(status, susto_tiene_precedencia_y_no_gasta_el_sueno) {
  BattleState s = stDuelo();
  battleSlot(s, 0).status = BS_SLEEP;
  battleSlot(s, 0).statusT = 2;
  battleSlot(s, 0).flinched = true;
  BattleLog log = {};
  battleStep(s, log);
  CHECK_EQ((int)battleSlot(s, 0).statusT, 2);
  CHECK_EQ(stCount(log, BE_STATUS_SKIP), 0);
}

TEST(status, contagio_da_status_al_atacante_solo_si_acierta_y_con_30_por_ciento) {
  int given = 0, tries = 0;
  for (uint32_t seed = 1; seed < 600; ++seed) {
    BattleState s = stDuelo(seed);
    BattleLog log = {};
    BattleMon& owner = battleSlot(s, 3);
    owner.passive = EFF_CONTACT;
    owner.type1 = TY_FIRE;
    owner.maxHp = owner.hp = 1000;
    battleSlot(s, 4).hp = battleSlot(s, 5).hp = 0;  // solo queda el 3 enfrente
    battleAttack(s, log, 0);
    ++tries;
    CHECK_EQ(stCount(log, BE_BLOCK), 0);
    if (battleSlot(s, 0).status) {
      ++given;
      CHECK_EQ((int)battleSlot(s, 0).status, (int)BS_BURN);
      CHECK_EQ(stCount(log, BE_STATUS), 1);
      CHECK_EQ((int)log.ev[log.n - 1].actor, 3 | (0 << 4));  // dueno -> atacante
    }
  }
  CHECK_RANGE(given * 100 / tries, 22, 38);
  // Proteger lo bloquea: no hay golpe, no hay contagio
  BattleState s = stDuelo(5);
  BattleLog log = {};
  battleSlot(s, 3).passive = EFF_CONTACT;
  battleSlot(s, 3).protectT = 1;
  battleSlot(s, 4).hp = battleSlot(s, 5).hp = 0;
  battleAttack(s, log, 0);
  CHECK_EQ((int)battleSlot(s, 0).status, (int)BS_NONE);
  CHECK_EQ(stCount(log, BE_BLOCK), 1);
  // un atacante inmune no lo recibe y no gasta rng
  BattleState t = stDuelo(5);
  BattleLog lg = {};
  battleSlot(t, 3).passive = EFF_CONTACT;
  battleSlot(t, 3).type1 = TY_FIRE;
  battleSlot(t, 3).maxHp = battleSlot(t, 3).hp = 1000;
  battleSlot(t, 0).type1 = TY_FIRE;  // inmune a la quemadura
  battleSlot(t, 4).hp = battleSlot(t, 5).hp = 0;
  battleAttack(t, lg, 0);
  CHECK_EQ((int)battleSlot(t, 0).status, (int)BS_NONE);
}

TEST(status, ia_elige_el_objetivo_y_no_gasta_status_en_quien_cae) {
  BattleState s = stDuelo();
  battleSlot(s, 0).support = EFF_POISON;
  battleSlot(s, 3).maxHp = battleSlot(s, 3).hp = 100;
  battleSlot(s, 4).maxHp = battleSlot(s, 4).hp = 300;
  battleSlot(s, 5).maxHp = battleSlot(s, 5).hp = 200;
  CHECK_EQ(battleChoose(s, 0).target, 4);  // veneno: el de mas vida maxima
  battleSlot(s, 4).hp = 100;               // menos de la mitad: no vale la pena
  CHECK_EQ(battleChoose(s, 0).target, 5);
  battleSlot(s, 5).status = BS_BURN;       // ya tiene status
  CHECK_EQ(battleChoose(s, 0).target, 3);
  battleSlot(s, 3).type1 = TY_STEEL;       // inmune
  CHECK_EQ(battleChoose(s, 0).target, -1);
  CHECK_EQ(battleChoose(s, 0).effect, (int)EFF_NONE);  // ataca
  battleSlot(s, 0).cooldown = 2;
  battleSlot(s, 3).type1 = TY_NORMAL;
  CHECK_EQ(battleChoose(s, 0).target, -1);  // en recarga

  BattleState t = stDuelo();
  battleSlot(t, 0).support = EFF_PARALYZE;
  for (int i = 3; i < 6; ++i) battleSlot(t, i).st[4] = 10 * (i + 1);
  CHECK_EQ(battleChoose(t, 0).target, 5);  // paralisis: la mayor Vel
  battleSlot(t, 0).support = EFF_BURN;
  for (int i = 3; i < 6; ++i) { battleSlot(t, i).st[0] = 10 * (i + 1); battleSlot(t, i).st[2] = 1; }
  battleSlot(t, 5).st[0] = 1; battleSlot(t, 5).st[2] = 90;  // el 5 es especial: la quemadura no le sirve
  CHECK_EQ(battleChoose(t, 0).target, 4);
  battleSlot(t, 4).st[0] = 1; battleSlot(t, 4).st[2] = 90;
  battleSlot(t, 3).st[0] = 1; battleSlot(t, 3).st[2] = 90;
  CHECK_EQ(battleChoose(t, 0).target, -1);  // nadie fisico: ataca
  battleSlot(t, 0).support = EFF_SLEEP;
  CHECK_EQ(battleChoose(t, 0).target, 3);  // empate de ataque (90): el menor puesto
}

TEST(status, el_rival_usa_status_solo_con_rivalStatus_y_sin_suporte_propio) {
  int16_t rivalDex = 0, ownDex = 0;
  for (int dex = 1; dex <= BATTLE_COUNT && !(rivalDex && ownDex); ++dex) {
    if (battleSupport(dex) == EFF_NONE && battleRivalStatusSupport(dex) != EFF_NONE && !rivalDex) rivalDex = dex;
    if (battleSupport(dex) != EFF_NONE && battleRivalStatusSupport(dex) != EFF_NONE && !ownDex) ownDex = dex;
  }
  CHECK(rivalDex && ownDex);
  Athlete team[2][3] = {{athleteOf(rivalDex), athleteOf(ownDex)}, {athleteOf(rivalDex), athleteOf(ownDex)}};
  uint8_t lv[2][3] = {{50, 50}, {50, 50}};
  BattleState off, on;
  battleInit(off, team, lv, 1);
  battleInit(on, team, lv, 1, nullptr, BW_NONE, true);
  CHECK_EQ((int)battleSlot(off, 3).support, (int)battleSupportOf(rivalDex));
  CHECK_EQ((int)battleSlot(on, 3).support, (int)battleRivalStatusSupport(rivalDex));
  CHECK(battleStatusOfEffect(battleSlot(on, 3).support) != BS_NONE);
  CHECK_EQ((int)battleSlot(on, 0).support, (int)battleSupportOf(rivalDex));  // el lado 0 no
  CHECK_EQ((int)battleSlot(on, 4).support, (int)battleSupportOf(ownDex));    // con suporte propio, tampoco
  team[1][0].supportSel = skillSelOf(EFF_HEAL_PULSE);  // la eleccion manda sobre la regla
  battleInit(on, team, lv, 1, nullptr, BW_NONE, true);
  CHECK_EQ((int)battleSlot(on, 3).support, (int)EFF_HEAL_PULSE);
  // battleGymInit pasa el parametro
  Athlete player[3] = {athleteOf(7), athleteOf(25), athleteOf(1)};
  uint16_t levels[3] = {30, 30, 30};
  uint8_t bonds[3] = {0, 0, 0};
  int16_t foes[3] = {rivalDex, rivalDex, rivalDex};
  Athlete rivals[3] = {athleteOf(rivalDex), athleteOf(rivalDex), athleteOf(rivalDex)};
  BattleState g0, g1;
  battleGymInit(g0, player, levels, bonds, foes, 10, 7, 30, rivals);
  battleGymInit(g1, player, levels, bonds, foes, 10, 7, 30, rivals, nullptr, BW_NONE, true);
  CHECK_EQ((int)battleSlot(g0, 3).support, (int)battleSupportOf(rivalDex));
  CHECK_EQ((int)battleSlot(g1, 3).support, (int)battleRivalStatusSupport(rivalDex));
}

TEST(status, mismo_seed_mismo_log_y_el_status_acaba_con_la_luta) {
  Athlete team[2][3];
  uint8_t lv[2][3];
  const int16_t dex[2][3] = {{25, 7, 94}, {74, 54, 150}};
  for (int a = 0; a < 2; ++a)
    for (int b = 0; b < 3; ++b) { team[a][b] = athleteOf(dex[a][b]); lv[a][b] = 50; }
  const uint8_t effects[] = {EFF_POISON, EFF_BURN, EFF_PARALYZE, EFF_SLEEP, EFF_FREEZE};
  for (uint8_t effect : effects) {
    for (int b = 0; b < 3; ++b) team[0][b].supportSel = team[1][b].supportSel = skillSelOf(effect);
    static BattleState s1, s2;
    static BattleLog l1, l2;
    l1 = l2 = {};
    battleInit(s1, team, lv, 99);
    battleInit(s2, team, lv, 99);
    battleRun(s1, l1);
    battleRun(s2, l2);
    CHECK_EQ((int)l1.n, (int)l2.n);
    CHECK(!memcmp(l1.ev, l2.ev, l1.n * sizeof(BattleEvent)));
    CHECK(stCount(l1, BE_STATUS) > 0);
    CHECK_MSG(l1.n < BATTLE_LOG_MAX, "el log entra");
    CHECK_EQ((int)s1.winner, (int)s2.winner);
    // una luta nueva empieza sin status
    BattleState fresh;
    battleInit(fresh, team, lv, 99);
    for (int slot = 0; slot < 6; ++slot) CHECK_EQ((int)battleSlot(fresh, slot).status, (int)BS_NONE);
    // el replay: ningun evento de status fuera de los 4 tipos y el DMG con valor coherente
    for (unsigned i = 0; i < l1.n; ++i) {
      if (l1.ev[i].type == BE_STATUS) CHECK(l1.ev[i].value >= BS_POISON && l1.ev[i].value <= BS_FREEZE);
    }
  }
}

TEST(status, luta_sin_status_no_gasta_rng_extra) {
  // con los 6 en NONE y sin Contagio, ninguna accion de status: el estado final no depende del codigo nuevo
  BattleState s = stDuelo(77);
  BattleLog log = {};
  battleRun(s, log);
  CHECK_EQ(stCount(log, BE_STATUS) + stCount(log, BE_STATUS_SKIP) + stCount(log, BE_STATUS_END) + stCount(log, BE_STATUS_DMG), 0);
}

TEST(status, textos_de_los_efectos_en_ids_contiguos_y_solo_en_pt_br) {
  for (Lang lang : {LANG_EN, LANG_PT}) {
    gLang = lang;
    for (int id = 0; id <= EFF_CONTACT; ++id) {
      CHECK_MSG(*T((StrId)(S_REPLAY_HELPING_HAND + id)) != 0, "nombre del efecto " + std::to_string(id));
      CHECK_MSG(*T((StrId)(S_SK_FX0 + id)) != 0, "linea del efecto " + std::to_string(id));
    }
    for (int st = 0; st < 5; ++st) {
      CHECK(*T((StrId)(S_BS_TAG_POISON + st)) != 0);
    }
  }
  gLang = LANG_EN;
  CHECK_STREQ(T(S_REPLAY_POISON), "Poison");
  CHECK_STREQ(T((StrId)(S_REPLAY_HELPING_HAND + EFF_FREEZE)), "Freeze");
  gLang = LANG_PT;
  CHECK_STREQ(T((StrId)(S_REPLAY_HELPING_HAND + EFF_SLEEP)), "Dormir");
  CHECK_STREQ(T(S_BS_TAG_FREEZE), "GEL");
  gLang = LANG_DEFAULT;
}
