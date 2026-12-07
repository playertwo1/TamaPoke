// Fase 7.10: objetos que se llevan (HELD_*). Motor (battle.h), mochila (pet.cpp) y fichas guardadas.
#include "framework.h"
#include "shim/Arduino.h"
#include "../battle.h"
#include "battle_moves_en.h"
#include "../pet.h"
#include <string.h>

static BMoveId idxDe(const char* nombre) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], nombre)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + nombre);
  return BATTLE_MOVE_STD;
}

// un bicho "plano": tipo normal, stats altos para que el redondeo no esconda el 20 %
static BattleMon mon(uint8_t held = HELD_NONE) {
  BattleMon m = {};
  m.lv = 50;
  m.hp = m.maxHp = 1000;
  for (uint16_t& stat : m.st) stat = 300;
  m.type1 = TY_NORMAL;
  m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  m.held = held;
  return m;
}

static BattleState duelo(uint8_t heldA = HELD_NONE, uint8_t heldD = HELD_NONE) {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = 7;
  battleSlot(s, 0) = mon(heldA);
  for (uint16_t& stat : battleSlot(s, 0).st) stat = 3000;  // el atacante pega fuerte: con danos de ~300 el 20 % se mide sin que el redondeo estorbe
  battleSlot(s, 3) = mon(heldD);
  return s;
}

// dano del golpe `move` de slot 0 a slot 3, por el mismo camino que el golpe real y la estimacion de la IA
static int dano(BattleState& s, BMoveId move) {
  BattleMon a = battleSlot(s, 0);
  a.move = move;
  const BattleMon& d = battleSlot(s, 3);
  int n, dd;
  battleFx(s, a, d, n, dd);
  return battleDamage(a, d, false, 100, n, dd);
}

static bool logsIguales(const BattleLog& a, const BattleLog& b) {
  return a.n == b.n && a.overflow == b.overflow && !memcmp(a.ev, b.ev, a.n * sizeof(BattleEvent));
}

// ---------------------------------------------------------------- el catalogo
TEST(held, el_catalogo_son_9_ids_y_la_faja_de_poder_sigue_siendo_1) {
  CHECK_EQ((int)HELD_NONE, 0);
  CHECK_EQ((int)HELD_POWER, 1);  // los guardados de antes lo llevan como 1
  CHECK_EQ((int)HELD_UMBRELLA, 10);  // 9.C: los de campo van detras (sin tienda: premios de la Copa)
  CHECK_EQ((int)HELD_COUNT, 16);
  CHECK_EQ(SHOP3_COUNT, 12);  // 9 objetos que se llevan + 3 bayas de resistencia (7.11)
  for (int h = 1; h < HELD_COUNT; ++h) {
    const uint8_t item = heldBagItem(h);
    CHECK_EQ((int)heldOfItem(item), h);
    if (h >= HELD_UMBRELLA) { CHECK_EQ((int)ITEM_PRICE[item], 0); continue; }  // los de campo no se venden
    CHECK_EQ((int)SHOP3_LIST[h - 1], (int)item);
    CHECK_MSG(ITEM_PRICE[item] > 0, std::to_string(h));
  }
  CHECK_EQ((int)heldBagItem(0), 0xFF);
  CHECK_EQ((int)heldOfItem(ITEM_CANDY), 0);
  CHECK_EQ((int)heldOfItem(ITEM_X_ATTACK), 0);
  CHECK_EQ((int)ITEM_COUNT, (int)ITEM_HELD_CAPE_STORM + 1);
  CHECK_EQ((int)ITEM_HELD_UMBRELLA, (int)ITEM_BERRY_RESIST_GRASS + 1);
  CHECK_EQ((int)heldSane(9), 9);
  CHECK_EQ((int)heldSane(15), 15);
  CHECK_EQ((int)heldSane(16), 0);
  CHECK_EQ((int)heldSane(255), 0);
}

TEST(held, el_bicho_de_lucha_no_cambia_de_tamano_ni_el_log) {
  CHECK_EQ((int)sizeof(BattleMon), 64);  // 44 hasta la 8.11; +2 de recarga (8.12); +6 de golpes (10.D1); +12 F10-I.2
  CHECK_EQ((int)sizeof(BattleEvent), 4);
}

// ---------------------------------------------------------------- faja de poder (como antes)
TEST(held, la_faja_de_poder_sigue_dando_un_diez_por_ciento_y_llega_al_bicho_de_lucha) {
  Athlete a = athleteOf(6);
  a.geneAtk = a.geneDef = a.geneSpe = 100;
  uint16_t sin[5], con[5];
  battleStatsOf(a, 50, sin);
  a.held = HELD_POWER;
  battleStatsOf(a, 50, con);
  CHECK_EQ((int)con[0], (int)sin[0] * 110 / 100);
  CHECK_EQ((int)con[2], (int)sin[2] * 110 / 100);
  CHECK_EQ((int)con[1], (int)sin[1]);
  CHECK_EQ((int)con[3], (int)sin[3]);
  CHECK_EQ((int)con[4], (int)sin[4]);

  Athlete team[2][3] = {{a}, {athleteOf(4)}};
  uint8_t lv[2][3] = {{50}, {50}};
  BattleState s;
  battleInit(s, team, lv, 5);
  CHECK_EQ((int)s.side[0].mon[0].held, (int)HELD_POWER);
  CHECK_EQ((int)s.side[0].mon[0].st[0], (int)con[0]);
  CHECK_EQ((int)s.side[1].mon[0].held, 0);  // los rivales no llevan nada (7.12 monta los suyos)
}

// los demas objetos no tocan los stats: lo suyo esta en el dano y en el turno
TEST(held, solo_la_faja_de_poder_cambia_los_stats) {
  Athlete a = athleteOf(6);
  uint16_t base[5], con[5];
  battleStatsOf(a, 50, base);
  for (uint8_t h = HELD_SASH; h < HELD_COUNT; ++h) {
    a.held = h;
    const uint16_t hp = battleStatsOf(a, 50, con);
    a.held = HELD_NONE;
    CHECK_EQ((int)hp, (int)battleStatsOf(a, 50, base));
    CHECK(!memcmp(base, con, sizeof(base)));
  }
}

// ---------------------------------------------------------------- placas
TEST(held, cada_placa_sube_un_veinte_por_ciento_solo_a_los_golpes_de_su_tipo) {
  struct P { uint8_t held; const char* bueno; const char* otros[3]; };
  const P placas[] = {
    {HELD_PLATE_FIRE, "Ember", {"Water Gun", "Mega Drain", "Thunder Shock"}},
    {HELD_PLATE_WATER, "Water Gun", {"Ember", "Mega Drain", "Thunder Shock"}},
    {HELD_PLATE_GRASS, "Mega Drain", {"Ember", "Water Gun", "Thunder Shock"}},
    {HELD_PLATE_ELECTRIC, "Thunder Shock", {"Ember", "Water Gun", "Mega Drain"}},
  };
  for (const P& p : placas) {
    BattleState sin = duelo(), con = duelo(p.held);
    const BMoveId bueno = idxDe(p.bueno);
    const int base = dano(sin, bueno), subido = dano(con, bueno);
    CHECK_MSG(base > 100, p.bueno);  // con stats altos el redondeo no engana
    CHECK_RANGE(subido, base * 12 / 10 - 1, base * 12 / 10 + 1);
    CHECK_MSG(subido > base, p.bueno);
    for (const char* otro : p.otros) {
      const BMoveId m = idxDe(otro);
      CHECK_EQ(dano(con, m), dano(sin, m));  // otro tipo: igual que sin placa
    }
    // golpe estandar: lleva el tipo del bicho (normal); ninguna placa lo toca
    CHECK_EQ(dano(con, BATTLE_MOVE_STD), dano(sin, BATTLE_MOVE_STD));
  }
}

TEST(held, la_placa_es_del_atacante_no_del_que_recibe) {
  BattleState sin = duelo(), rec = duelo(HELD_NONE, HELD_PLATE_FIRE);
  const BMoveId ember = idxDe("Ember");
  CHECK_EQ(dano(rec, ember), dano(sin, ember));
}

TEST(held, la_placa_de_un_tipo_se_suma_al_stab_y_a_la_eficacia) {
  BattleState sin = duelo(), con = duelo(HELD_PLATE_FIRE);
  battleSlot(sin, 0).type1 = battleSlot(con, 0).type1 = TY_FIRE;  // STAB
  battleSlot(sin, 3).type1 = battleSlot(con, 3).type1 = TY_GRASS;  // x2
  const BMoveId ember = idxDe("Ember");
  const int base = dano(sin, ember), subido = dano(con, ember);
  CHECK_RANGE(subido, base * 12 / 10 - 1, base * 12 / 10 + 1);
}

// ---------------------------------------------------------------- chalecos
TEST(held, cada_chaleco_baja_un_veinte_por_ciento_solo_su_categoria) {
  const BMoveId fisico = idxDe("Tackle"), especial = idxDe("Water Gun");
  CHECK_EQ((int)BMOVES[fisico].cat, 0);
  CHECK_EQ((int)BMOVES[especial].cat, 1);
  for (uint8_t chaleco : {HELD_GUARD_PHYS, HELD_GUARD_SPEC}) {
    BattleState sin = duelo(), con = duelo(HELD_NONE, chaleco);
    const bool esFisico = chaleco == HELD_GUARD_PHYS;
    const BMoveId suyo = esFisico ? fisico : especial, otro = esFisico ? especial : fisico;
    const int base = dano(sin, suyo), bajado = dano(con, suyo);
    CHECK(base > 100);
    CHECK_RANGE(bajado, base * 8 / 10 - 1, base * 8 / 10 + 1);
    CHECK(bajado < base);
    CHECK_EQ(dano(con, otro), dano(sin, otro));  // la otra categoria: igual
  }
}

TEST(held, el_golpe_estandar_cuenta_fisico_o_especial_segun_el_stat_mayor) {
  BattleState sin = duelo(), fis = duelo(HELD_NONE, HELD_GUARD_PHYS), esp = duelo(HELD_NONE, HELD_GUARD_SPEC);
  // st[0] >= st[2]: fisico
  const int base = dano(sin, BATTLE_MOVE_STD);
  CHECK_RANGE(dano(fis, BATTLE_MOVE_STD), base * 8 / 10 - 1, base * 8 / 10 + 1);
  CHECK_EQ(dano(esp, BATTLE_MOVE_STD), base);
  // st[2] > st[0]: especial
  for (BattleState* s : {&sin, &fis, &esp}) battleSlot(*s, 0).st[2] = 4000;
  const int baseEsp = dano(sin, BATTLE_MOVE_STD);
  CHECK_EQ(dano(fis, BATTLE_MOVE_STD), baseEsp);
  CHECK_RANGE(dano(esp, BATTLE_MOVE_STD), baseEsp * 8 / 10 - 1, baseEsp * 8 / 10 + 1);
}

TEST(held, el_chaleco_es_de_quien_recibe_no_de_quien_pega) {
  BattleState sin = duelo(), pega = duelo(HELD_GUARD_PHYS, HELD_NONE);
  CHECK_EQ(dano(pega, idxDe("Tackle")), dano(sin, idxDe("Tackle")));
}

TEST(held, placa_y_chaleco_se_multiplican_y_el_golpe_real_los_ve) {
  BattleState s = duelo(HELD_PLATE_WATER, HELD_GUARD_SPEC);
  BattleState base = duelo();
  const uint8_t agua = idxDe("Water Gun");
  const int d0 = dano(base, agua), d1 = dano(s, agua);
  CHECK_RANGE(d1, d0 * 12 / 10 * 8 / 10 - 2, d0 * 12 / 10 * 8 / 10 + 2);
  // el golpe de verdad (battleAttackAt) quita lo mismo que la cuenta de arriba para la misma tirada
  BattleMon& a = battleSlot(s, 0);
  a.move = agua;
  BattleLog log = {};
  battleAttackAt(s, log, 0, 3);
  const int quitado = 1000 - battleSlot(s, 3).hp;
  CHECK(quitado > 0);
  CHECK_RANGE(quitado, d1 * 85 / 100 - 8, d1 * 116 / 100 + 8);  // la tirada va de 85 a 100 (y un critico, x1.5)
}

// ---------------------------------------------------------------- faja focal
TEST(held, la_faja_focal_deja_con_1_ps_con_la_vida_llena_y_solo_una_vez) {
  BattleState s = duelo(HELD_NONE, HELD_SASH);
  BattleMon& d = battleSlot(s, 3);
  d.maxHp = d.hp = 20;  // cualquier golpe lo derriba
  BattleLog log = {};
  battleAttackAt(s, log, 0, 3);
  CHECK_EQ((int)d.hp, 1);
  CHECK_EQ((int)d.held, (int)HELD_NONE);  // se gasto
  CHECK(log.n >= 1);
  const BattleEvent& e = log.ev[0];
  CHECK_MSG(e.type < BE_FAINT, "el replay ve un golpe que no derriba");
  CHECK_EQ((int)e.value, battleHpValue(d));  // la vida que queda (1) viaja en el mismo evento de siempre
  CHECK_EQ((int)e.value, 255 * 1 / 20 < 1 ? 1 : 255 * 1 / 20);
  // el segundo golpe ya lo derriba
  BattleLog log2 = {};
  battleAttackAt(s, log2, 0, 3);
  CHECK_EQ((int)d.hp, 0);
  CHECK(log2.ev[0].type >= BE_FAINT && log2.ev[0].type < BE_HEAL);
}

TEST(held, la_faja_focal_no_salva_si_no_tenia_la_vida_llena) {
  BattleState s = duelo(HELD_NONE, HELD_SASH);
  BattleMon& d = battleSlot(s, 3);
  d.maxHp = 20;
  d.hp = 19;
  BattleLog log = {};
  battleAttackAt(s, log, 0, 3);
  CHECK_EQ((int)d.hp, 0);
  CHECK_EQ((int)d.held, (int)HELD_SASH);  // no se uso
}

TEST(held, la_faja_focal_no_se_gasta_con_un_golpe_que_no_derriba) {
  BattleState s = duelo(HELD_NONE, HELD_SASH);
  BattleLog log = {};
  battleAttackAt(s, log, 0, 3);  // 1000 PS: lo aguanta
  CHECK(battleSlot(s, 3).hp > 0 && battleSlot(s, 3).hp < 1000);
  CHECK_EQ((int)battleSlot(s, 3).held, (int)HELD_SASH);
}

TEST(held, otros_objetos_no_dan_la_faja) {
  for (uint8_t h : {(uint8_t)HELD_POWER, (uint8_t)HELD_LEFTOVERS, (uint8_t)HELD_GUARD_PHYS, (uint8_t)HELD_PLATE_FIRE}) {
    BattleState s = duelo(HELD_NONE, h);
    BattleMon& d = battleSlot(s, 3);
    d.maxHp = d.hp = 20;
    BattleLog log = {};
    battleAttackAt(s, log, 0, 3);
    CHECK_MSG(d.hp == 0, std::to_string(h));
  }
}

TEST(held, la_pasiva_aguante_va_primero_y_deja_la_faja_sin_gastar) {
  BattleState s = duelo(HELD_NONE, HELD_SASH);
  BattleMon& d = battleSlot(s, 3);
  d.passive = EFF_STURDY;
  d.maxHp = d.hp = 20;
  BattleLog log = {};
  battleAttackAt(s, log, 0, 3);
  CHECK_EQ((int)d.hp, 1);
  CHECK_EQ((int)d.held, (int)HELD_SASH);  // la pasiva ya lo salvo
}

// ---------------------------------------------------------------- sobras
// todos "se achican" (flinched): nadie pega en el turno, solo corre el final de turno
static void turnoQuieto(BattleState& s, BattleLog& log) {
  for (int slot = 0; slot < 6; ++slot) battleSlot(s, slot).flinched = true;
  CHECK(battleStep(s, log));
}

static int curas(const BattleLog& log, int slot) {
  int n = 0;
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_HEAL && (log.ev[i].actor & 15) == slot) ++n;
  return n;
}

TEST(held, las_sobras_curan_un_dieciseisavo_al_final_del_turno) {
  BattleState s = duelo(HELD_LEFTOVERS);
  battleSlot(s, 3) = mon();  // el rival, sin nada
  battleSlot(s, 0).hp = 500;
  battleSlot(s, 3).hp = 500;
  BattleLog log = {};
  turnoQuieto(s, log);
  CHECK_EQ((int)battleSlot(s, 0).hp, 500 + 1000 / 16);  // 62
  CHECK_EQ((int)battleSlot(s, 3).hp, 500);              // sin objeto, nada
  CHECK_EQ(curas(log, 0), 1);
  CHECK_EQ(curas(log, 3), 0);
  // el evento lleva la vida nueva: el replay la muestra coherente
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_HEAL) CHECK_EQ((int)log.ev[i].value, battleHpValue(battleSlot(s, 0)));
  turnoQuieto(s, log);
  CHECK_EQ((int)battleSlot(s, 0).hp, 500 + 2 * (1000 / 16));
}

TEST(held, las_sobras_curan_como_minimo_1_y_no_pasan_del_maximo) {
  BattleState s = duelo(HELD_LEFTOVERS);
  battleSlot(s, 0).maxHp = 10;  // 10/16 = 0 -> 1
  battleSlot(s, 0).hp = 5;
  BattleLog log = {};
  turnoQuieto(s, log);
  CHECK_EQ((int)battleSlot(s, 0).hp, 6);

  BattleState t = duelo(HELD_LEFTOVERS);
  battleSlot(t, 0).hp = 1000 - 3;  // le faltan 3 y la cura es 62: no pasa de 1000
  BattleLog log2 = {};
  turnoQuieto(t, log2);
  CHECK_EQ((int)battleSlot(t, 0).hp, 1000);
  CHECK_EQ(curas(log2, 0), 1);
}

TEST(held, las_sobras_no_curan_con_la_vida_llena_ni_a_uno_caido) {
  BattleState s = duelo(HELD_LEFTOVERS);
  battleSlot(s, 1) = mon(HELD_LEFTOVERS);
  battleSlot(s, 1).hp = 0;  // caido
  BattleLog log = {};
  turnoQuieto(s, log);
  CHECK_EQ((int)battleSlot(s, 0).hp, 1000);
  CHECK_EQ(curas(log, 0), 0);  // llena: sin evento
  CHECK_EQ((int)battleSlot(s, 1).hp, 0);
  CHECK_EQ(curas(log, 1), 0);
}

// ---------------------------------------------------------------- valores raros
TEST(held, un_valor_de_objeto_fuera_de_rango_cuenta_como_ninguno_en_el_motor) {
  for (uint8_t raro : {(uint8_t)HELD_COUNT, (uint8_t)(HELD_COUNT + 1), (uint8_t)128, (uint8_t)255}) {
    Athlete team[2][3] = {{athleteOf(6)}, {athleteOf(4)}};
    uint8_t lv[2][3] = {{50}, {50}};
    team[0][0].held = raro;
    BattleState s;
    battleInit(s, team, lv, 9);
    CHECK_EQ((int)s.side[0].mon[0].held, 0);
    // y el combate sale igual que sin objeto
    team[0][0].held = 0;
    BattleState t;
    battleInit(t, team, lv, 9);
    BattleLog a = {}, b = {};
    battleRun(s, a);
    battleRun(t, b);
    CHECK(logsIguales(a, b));
  }
}

TEST(held, un_valor_fuera_de_rango_en_la_nvs_o_en_la_ficha_se_carga_como_ninguno) {
  for (uint8_t raro : {(uint8_t)HELD_COUNT, (uint8_t)99, (uint8_t)255}) {
    mockNvsReset();
    Pet p;
    p.begin();
    p.chooseStarter(25);
    p.eggTap(); p.eggTap(); p.eggTap();
    p.heldItem = raro;
    p.markDirty();
    p.flushSave();
    Pet q;
    q.begin();
    CHECK_MSG(q.heldItem == 0, std::to_string(raro));

    PetRec r;
    p.exportRec(r);
    r.heldItem = raro;
    Pet z;
    z.begin();
    z.importRec(r);
    CHECK_EQ((int)z.heldItem, 0);
  }
}

TEST(held, los_objetos_validos_se_guardan_y_vuelven_de_la_nvs_y_de_la_ficha) {
  for (uint8_t h = 0; h < HELD_COUNT; ++h) {
    mockNvsReset();
    Pet p;
    p.begin();
    p.chooseStarter(25);
    p.eggTap(); p.eggTap(); p.eggTap();
    p.heldItem = h;
    p.markDirty();
    p.flushSave();
    Pet q;
    q.begin();
    CHECK_EQ((int)q.heldItem, (int)h);
    PetRec r;
    q.exportRec(r);
    CHECK_EQ((int)r.heldItem, (int)h);
    const PetRec w = petRecForWrite(r);
    PetRec leida;
    CHECK(petRecFromBytes(reinterpret_cast<const uint8_t*>(&w), sizeof(w), leida));
    Pet z;
    z.begin();
    z.importRec(leida);
    CHECK_EQ((int)z.heldItem, (int)h);
  }
}

// una ficha v8 y v9 con la faja de poder (heldItem = 1) carga igual que antes
TEST(held, las_fichas_v8_y_v9_con_la_faja_de_poder_cargan_igual) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(25);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.heldItem = HELD_POWER;
  PetRec src;
  p.exportRec(src);
  CHECK_EQ((int)src.heldItem, 1);
  const auto* bytes = reinterpret_cast<const uint8_t*>(&src);
  for (size_t n : {(size_t)PET_REC_V8_SIZE, sizeof(PetRec)}) {
    src.ver = n == PET_REC_V8_SIZE ? 8 : PET_REC_VER;
    PetRec leida;
    CHECK(petRecFromBytes(bytes, n, leida));
    CHECK_EQ((int)leida.heldItem, 1);
    Pet z;
    z.begin();
    z.importRec(leida);
    CHECK_EQ((int)z.heldItem, (int)HELD_POWER);
  }
  // antes de la v8 no habia objeto: queda en ninguno aunque el byte tuviera basura
  src.ver = 7;
  PetRec v7;
  CHECK(petRecFromBytes(bytes, PET_REC_V7_SIZE, v7));
  Pet z7;
  z7.begin();
  z7.importRec(v7);
  CHECK_EQ((int)z7.heldItem, 0);
}

// ---------------------------------------------------------------- mochila
TEST(held, ponerse_y_quitarse_un_objeto_mueve_la_mochila_y_solo_lleva_uno) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(25);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.bag[ITEM_HELD_SASH] = 1;
  p.bag[ITEM_HELD_PLATE_FIRE] = 2;
  CHECK(p.toggleHeld(ITEM_HELD_SASH));
  CHECK_EQ((int)p.heldItem, (int)HELD_SASH);
  CHECK_EQ((int)p.bag[ITEM_HELD_SASH], 0);
  // otro: el de antes vuelve a la mochila
  CHECK(p.toggleHeld(ITEM_HELD_PLATE_FIRE));
  CHECK_EQ((int)p.heldItem, (int)HELD_PLATE_FIRE);
  CHECK_EQ((int)p.bag[ITEM_HELD_SASH], 1);
  CHECK_EQ((int)p.bag[ITEM_HELD_PLATE_FIRE], 1);
  // el mismo otra vez: se lo quita
  CHECK(p.toggleHeld(ITEM_HELD_PLATE_FIRE));
  CHECK_EQ((int)p.heldItem, (int)HELD_NONE);
  CHECK_EQ((int)p.bag[ITEM_HELD_PLATE_FIRE], 2);
  // sin ninguno en la mochila, o algo que no se lleva: no pasa nada
  CHECK(!p.toggleHeld(ITEM_HELD_GUARD_SPEC));
  CHECK(!p.toggleHeld(ITEM_CANDY));
  CHECK(!p.toggleHeld(ITEM_X_ATTACK));
  CHECK_EQ((int)p.heldItem, (int)HELD_NONE);
  // la faja de poder de siempre
  p.bag[ITEM_HELD_POWER] = 1;
  CHECK(p.toggleHeld(ITEM_HELD_POWER));
  CHECK_EQ((int)p.heldItem, (int)HELD_POWER);
  CHECK_EQ((int)p.bag[ITEM_HELD_POWER], 0);
}

TEST(held, los_objetos_se_compran_y_vuelven_a_la_mochila_al_acabar_el_ciclo) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.chooseStarter(25);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.points = 10000;
  for (int h = 1; h < HELD_UMBRELLA; ++h) {  // los de campo no se compran
    const int32_t antes = p.points;
    CHECK(p.buy(heldBagItem(h)));
    CHECK_EQ((int)(antes - p.points), (int)ITEM_PRICE[heldBagItem(h)]);
  }
  CHECK(p.toggleHeld(ITEM_HELD_LEFTOVERS));
  CHECK_EQ((int)p.bag[ITEM_HELD_LEFTOVERS], 0);
  p.release();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  CHECK_EQ((int)p.heldItem, 0);
  CHECK_EQ((int)p.bag[ITEM_HELD_LEFTOVERS], 1);  // volvio a la mochila
}

// ---------------------------------------------------------------- la IA
TEST(held, la_estimacion_de_dano_de_la_ia_ve_placas_y_chalecos) {
  BattleState s = duelo();
  BattleMon& a = battleSlot(s, 0);
  a.move = idxDe("Ember");
  const int sin = battleEstimateDamage(s, a, 3);
  a.held = HELD_PLATE_FIRE;
  const int placa = battleEstimateDamage(s, a, 3);
  CHECK_RANGE(placa, sin * 12 / 10 - 1, sin * 12 / 10 + 1);
  a.held = HELD_PLATE_WATER;
  CHECK_EQ(battleEstimateDamage(s, a, 3), sin);
  a.held = HELD_NONE;
  battleSlot(s, 3).held = HELD_GUARD_SPEC;  // Ember es especial
  const int chaleco = battleEstimateDamage(s, a, 3);
  CHECK_RANGE(chaleco, sin * 8 / 10 - 1, sin * 8 / 10 + 1);
  battleSlot(s, 3).held = HELD_GUARD_PHYS;
  CHECK_EQ(battleEstimateDamage(s, a, 3), sin);
}

TEST(held, la_ia_elige_el_blanco_sin_chaleco_y_el_golpe_de_su_placa) {
  // dos rivales iguales: sin chaleco golpea al primero; con el chaleco que le toca en el primero, al segundo
  BattleState s = duelo();
  battleSlot(s, 4) = mon();
  battleSlot(s, 0).move = idxDe("Ember");
  CHECK_EQ(battleAttackTarget(s, 0), 3);
  battleSlot(s, 3).held = HELD_GUARD_SPEC;
  CHECK_EQ(battleAttackTarget(s, 0), 4);

  // dos golpes del mismo poder: sin placa elige el de indice menor (Ember); con la placa de agua, Water Gun
  BattleState t = duelo();
  battleSlot(t, 0).moves[0] = idxDe("Ember");
  battleSlot(t, 0).moves[1] = idxDe("Water Gun");
  BattleAction accion = {};
  accion.actor = 0;
  battleChooseAttack(t, accion);
  CHECK_EQ((int)accion.move, (int)idxDe("Ember"));
  battleSlot(t, 0).held = HELD_PLATE_WATER;
  battleChooseAttack(t, accion);
  CHECK_EQ((int)accion.move, (int)idxDe("Water Gun"));
}

// ---------------------------------------------------------------- lucha entera
TEST(held, con_la_misma_semilla_la_lucha_con_cualquier_objeto_da_el_mismo_log) {
  for (uint8_t h = 0; h < HELD_COUNT; ++h) {
    for (uint32_t seed : {1u, 2u, 77u}) {
      Athlete team[2][3] = {{athleteOf(6), athleteOf(25), athleteOf(9)}, {athleteOf(4), athleteOf(7), athleteOf(1)}};
      uint8_t lv[2][3] = {{40, 40, 40}, {40, 40, 40}};
      for (Athlete& a : team[0]) a.held = h;
      BattleState s1, s2;
      battleInit(s1, team, lv, seed);
      battleInit(s2, team, lv, seed);
      BattleLog l1 = {}, l2 = {};
      const uint8_t w1 = battleRun(s1, l1), w2 = battleRun(s2, l2);
      CHECK_EQ((int)w1, (int)w2);
      CHECK(logsIguales(l1, l2));
      CHECK(!l1.overflow);
      CHECK(l1.n > 2);
    }
  }
}

// la lucha sin objetos de siempre no cambia de camino: el campo nuevo vale 0 en todos los puestos
TEST(held, sin_objetos_todos_los_puestos_valen_cero) {
  Athlete team[2][3] = {{athleteOf(6), athleteOf(25), athleteOf(9)}, {athleteOf(4), athleteOf(7), athleteOf(1)}};
  uint8_t lv[2][3] = {{40, 40, 40}, {40, 40, 40}};
  BattleState s;
  battleInit(s, team, lv, 5);
  for (int slot = 0; slot < 6; ++slot) CHECK_EQ((int)battleSlot(s, slot).held, 0);
}

// el reparto de objetos cambia lo que debe: las sobras y la faja ayudan en una lucha entera (media de 40 semillas)
TEST(held, las_sobras_ayudan_en_una_lucha_entera) {
  int vSin = 0, vCon = 0;
  for (uint32_t seed = 1; seed <= 40; ++seed) {
    for (bool con : {false, true}) {
      Athlete team[2][3] = {{athleteOf(6), athleteOf(25), athleteOf(9)}, {athleteOf(6), athleteOf(25), athleteOf(9)}};
      uint8_t lv[2][3] = {{40, 40, 40}, {40, 40, 40}};
      if (con) for (Athlete& a : team[0]) a.held = HELD_LEFTOVERS;
      BattleState s;
      battleInit(s, team, lv, seed);
      BattleLog log = {};
      (con ? vCon : vSin) += battleRun(s, log) == 0;
    }
  }
  CHECK_MSG(vCon > vSin, std::to_string(vSin) + " vs " + std::to_string(vCon));
}
