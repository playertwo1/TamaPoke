// Fase 8.9: objetos y bayas visibles en el replay (BE_ITEM): Faixa Focal, Sobras, bayas de resistencia, de cura y antiestado.
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../i18n.h"
#include "../pet.h"
#include "../battle_replay.h"
#include "battle_moves_en.h"
#include <string.h>

static BMoveId idxDe(const char* nombre) {
  for (int i = 0; i < BMOVE_COUNT; ++i)
    if (!strcmp(BMOVE_NAME_EN[i], nombre)) return (BMoveId)i;
  CHECK_MSG(false, std::string("golpe desconocido: ") + nombre);
  return BATTLE_MOVE_STD;
}

static BattleMon mon(uint8_t type, uint8_t held = HELD_NONE, uint8_t item = 0) {
  BattleMon m = {};
  m.lv = 50;
  m.hp = m.maxHp = 1000;
  for (uint16_t& stat : m.st) stat = 300;
  m.type1 = type;
  m.type2 = BATTLE_TYPE_NONE;
  m.support = m.passive = EFF_NONE;
  m.held = held;
  m.item = item;
  return m;
}

// el slot 0 (normal, fuerte) pega al 3 (defensor con `held` e `item`), que es de tipo defType
static BattleState duelo(uint8_t defType, uint8_t held, uint8_t item, BMoveId move, uint32_t seed) {
  BattleState s = {};
  s.winner = BATTLE_ONGOING;
  s.rng = seed;
  battleSlot(s, 0) = mon(TY_NORMAL);
  for (uint16_t& stat : battleSlot(s, 0).st) stat = 3000;
  battleSlot(s, 0).move = move;
  battleSlot(s, 3) = mon(defType, held, item);
  return s;
}

static int itemEvents(const BattleLog& log, int code, int slot = -1) {
  int n = 0;
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == BE_ITEM && (code < 0 || log.ev[i].value == code) && (slot < 0 || (log.ev[i].actor & 15) == slot)) ++n;
  return n;
}

static int firstOf(const BattleLog& log, int type) {
  for (uint16_t i = 0; i < log.n; ++i)
    if (log.ev[i].type == type) return i;
  return -1;
}

// ---- Faixa Focal ----
TEST(item_events, sash_that_saves_is_noted_after_the_hit) {
  BattleState s = duelo(TY_NORMAL, HELD_SASH, 0, BATTLE_MOVE_STD, 5);
  battleSlot(s, 3).maxHp = battleSlot(s, 3).hp = 20;
  BattleLog log = {};
  battleAttackAt(s, log, 0, 3);
  CHECK_EQ((int)battleSlot(s, 3).hp, 1);
  CHECK_EQ(itemEvents(log, BI_SASH), 1);
  const int hit = 0, item = firstOf(log, BE_ITEM);
  CHECK(log.ev[hit].type >= BE_ATTACK && log.ev[hit].type < BE_FAINT);  // el golpe no derriba: la faja lo salvo
  CHECK(item > hit);
  CHECK_EQ(log.ev[item].actor & 15, 3);  // quien la lleva
  CHECK_EQ(log.ev[item].actor >> 4, (int)BATTLE_NO_SLOT);
  CHECK_EQ(log.ev[item].turn, log.ev[hit].turn);
  BattleLog again = {};  // gastada: el segundo golpe no avisa
  battleAttackAt(s, again, 0, 3);
  CHECK_EQ(itemEvents(again, -1), 0);
}

TEST(item_events, no_sash_event_without_the_sash_or_the_save) {
  {  // sin faja
    BattleState s = duelo(TY_NORMAL, HELD_NONE, 0, BATTLE_MOVE_STD, 5);
    battleSlot(s, 3).maxHp = battleSlot(s, 3).hp = 20;
    BattleLog log = {};
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 3).hp, 0);
    CHECK_EQ(itemEvents(log, -1), 0);
  }
  {  // con faja pero sin la vida llena: no salva
    BattleState s = duelo(TY_NORMAL, HELD_SASH, 0, BATTLE_MOVE_STD, 5);
    battleSlot(s, 3).maxHp = 20;
    battleSlot(s, 3).hp = 19;
    BattleLog log = {};
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ(itemEvents(log, -1), 0);
  }
  {  // el golpe no derriba: la faja sigue puesta y no hay evento
    BattleState s = duelo(TY_NORMAL, HELD_SASH, 0, BATTLE_MOVE_STD, 5);
    BattleLog log = {};
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ((int)battleSlot(s, 3).held, (int)HELD_SASH);
    CHECK_EQ(itemEvents(log, -1), 0);
  }
  {  // Robustez va primero: salva ella y la faja queda sin gastar ni avisar
    BattleState s = duelo(TY_NORMAL, HELD_SASH, 0, BATTLE_MOVE_STD, 5);
    battleSlot(s, 3).passive = EFF_STURDY;
    battleSlot(s, 3).maxHp = battleSlot(s, 3).hp = 20;
    BattleLog log = {};
    battleAttackAt(s, log, 0, 3);
    CHECK_EQ(itemEvents(log, -1), 0);
  }
}

// ---- Sobras ----
static void turnoQuieto(BattleState& s, BattleLog& log) {  // todos "se achican": solo corre el final de turno
  for (int slot = 0; slot < 6; ++slot) battleSlot(s, slot).flinched = true;
  CHECK(battleStep(s, log));
}

TEST(item_events, leftovers_note_only_an_effective_heal) {
  BattleState s = duelo(TY_NORMAL, HELD_NONE, 0, BATTLE_MOVE_STD, 5);
  battleSlot(s, 0).held = HELD_LEFTOVERS;
  battleSlot(s, 1) = mon(TY_NORMAL, HELD_LEFTOVERS);  // vida llena: nada
  battleSlot(s, 2) = mon(TY_NORMAL, HELD_LEFTOVERS);
  battleSlot(s, 2).hp = 0;                            // caido: nada
  battleSlot(s, 4) = mon(TY_NORMAL, HELD_NONE);       // sin objeto, herido: nada
  battleSlot(s, 4).hp = 500;
  battleSlot(s, 0).hp = 500;
  BattleLog log = {};
  turnoQuieto(s, log);
  CHECK_EQ(itemEvents(log, BI_LEFTOVERS), 1);
  CHECK_EQ(itemEvents(log, BI_LEFTOVERS, 0), 1);
  const int item = firstOf(log, BE_ITEM);
  CHECK(item >= 0);
  CHECK(item + 1 < log.n && log.ev[item + 1].type == BE_HEAL);  // la cura va pegada al aviso
  CHECK_EQ(log.ev[item + 1].actor & 15, 0);
  BattleLog log2 = {};  // lleva 62/turno: en pocos turnos se llena y el aviso se acaba
  for (int i = 0; i < 20; ++i) turnoQuieto(s, log2);
  CHECK_EQ((int)battleSlot(s, 0).hp, 1000);
  CHECK_EQ(itemEvents(log2, BI_LEFTOVERS, 0), 8);  // 500 -> 562 ... -> 1000 en 8 turnos (el 1º ya fue arriba), luego nada
}

// ---- bayas de resistencia ----
TEST(item_events, resist_berry_is_noted_once_when_it_cuts_a_super_effective_hit) {
  struct C { uint8_t bit, code, atkType, defType; const char* move; } casos[] = {
    {KIT_BERRY_RESIST_FIRE, BI_BERRY_FIRE, TY_FIRE, TY_GRASS, "Ember"},
    {KIT_BERRY_RESIST_WATER, BI_BERRY_WATER, TY_WATER, TY_FIRE, "Water Gun"},
    {KIT_BERRY_RESIST_GRASS, BI_BERRY_GRASS, TY_GRASS, TY_WATER, "Absorb"},
  };
  for (const C& c : casos) {
    const uint8_t m = idxDe(c.move);
    int visto = 0;
    for (uint32_t seed = 1; seed <= 40; ++seed) {
      BattleState s = duelo(c.defType, HELD_NONE, c.bit, m, seed);
      BattleLog log = {};
      battleAttackAt(s, log, 0, 3);
      if (log.ev[0].type == BE_MISS) {  // fallo: la baya sigue y no hay aviso
        CHECK_EQ(itemEvents(log, -1), 0);
        continue;
      }
      ++visto;
      CHECK_EQ(itemEvents(log, c.code), 1);
      CHECK_EQ((int)(battleSlot(s, 3).item & c.bit), 0);
      const int item = firstOf(log, BE_ITEM);
      CHECK(item > 0);
      CHECK_EQ(log.ev[item].actor & 15, 3);
      BattleLog again = {};  // gastada: el segundo golpe no avisa
      battleAttackAt(s, again, 0, 3);
      CHECK_EQ(itemEvents(again, -1), 0);
    }
    CHECK(visto > 20);
  }
}

TEST(item_events, no_berry_event_when_the_berry_does_not_act) {
  const uint8_t ember = idxDe("Ember"), tackle = idxDe("Tackle");
  for (uint32_t seed = 1; seed <= 20; ++seed) {
    BattleLog a = {}, b = {}, c = {}, d = {};
    BattleState neutro = duelo(TY_NORMAL, HELD_NONE, KIT_BERRY_RESIST_FIRE, ember, seed);   // no es superefectivo
    BattleState otra = duelo(TY_GRASS, HELD_NONE, KIT_BERRY_RESIST_WATER, ember, seed);     // baya de otro tipo
    BattleState normal = duelo(TY_GRASS, HELD_NONE, KIT_BERRY_RESIST_FIRE, tackle, seed);   // golpe de otro tipo
    BattleState sin = duelo(TY_GRASS, HELD_NONE, 0, ember, seed);                           // sin baya
    battleAttackAt(neutro, a, 0, 3);
    battleAttackAt(otra, b, 0, 3);
    battleAttackAt(normal, c, 0, 3);
    battleAttackAt(sin, d, 0, 3);
    CHECK_EQ(itemEvents(a, -1) + itemEvents(b, -1) + itemEvents(c, -1) + itemEvents(d, -1), 0);
  }
}

// ---- bayas de cura y antiestado ----
TEST(item_events, cure_berry_is_noted_when_it_blocks_a_status) {
  BattleState s = duelo(TY_NORMAL, HELD_NONE, KIT_BERRY_CURE, BATTLE_MOVE_STD, 7);
  BattleLog log = {};
  battleInflict(s, log, 0, 3, BS_POISON);
  CHECK_EQ((int)battleSlot(s, 3).status, (int)BS_NONE);
  CHECK_EQ(itemEvents(log, BI_BERRY_CURE, 3), 1);
  CHECK_EQ(firstOf(log, BE_STATUS), -1);
  battleInflict(s, log, 0, 3, BS_POISON);  // gastada: el estado entra y no hay segundo aviso
  CHECK_EQ((int)battleSlot(s, 3).status, (int)BS_POISON);
  CHECK_EQ(itemEvents(log, BI_BERRY_CURE), 1);
  BattleState t = duelo(TY_NORMAL, HELD_NONE, 0, BATTLE_MOVE_STD, 7);  // sin baya: sin aviso
  BattleLog none = {};
  battleInflict(t, none, 0, 3, BS_POISON);
  CHECK_EQ(itemEvents(none, -1), 0);
}

TEST(item_events, heal_berry_is_noted_before_its_heal) {
  int visto = 0;
  for (uint32_t seed = 1; seed <= 60; ++seed) {
    // se sube la fuerza del atacante hasta que un golpe deje al defensor bajo la mitad sin derribarlo
    for (uint16_t power = 300; power <= 3000; power += 100) {
      BattleState s = duelo(TY_NORMAL, HELD_NONE, KIT_BERRY_HEAL, BATTLE_MOVE_STD, seed);
      battleSlot(s, 3).hp = 520;  // un golpe pequeno ya lo baja de la mitad
      for (uint16_t& st : battleSlot(s, 0).st) st = power;
      BattleLog log = {};
      battleAttackAt(s, log, 0, 3);
      if (battleSlot(s, 3).item & KIT_BERRY_HEAL) {  // no se gasto: sin aviso
        CHECK_EQ(itemEvents(log, -1), 0);
        continue;
      }
      ++visto;
      CHECK_EQ(itemEvents(log, BI_BERRY_HEAL, 3), 1);
      const int item = firstOf(log, BE_ITEM);
      CHECK(item > 0 && item + 1 < log.n && log.ev[item + 1].type == BE_HEAL);
      CHECK_EQ((int)log.ev[item + 1].value, battleHpValue(battleSlot(s, 3)));
      break;
    }
  }
  CHECK(visto > 20);
}

// ---- replay: agrupacion y coherencia ----
TEST(item_events, item_event_joins_the_action_and_never_leads_one) {
  const BattleLog log = {{
    {0, 0xff, BE_START, 0},
    {1, 0x30, BE_ATTACK + 8, 40},
    {1, 0xf3, BE_ITEM, BI_BERRY_FIRE},
    {1, 0xf0, BE_ITEM, BI_LEFTOVERS},
    {1, 0x00, BE_HEAL, 60},
    {2, 0x30, BE_ATTACK + 4, 30},
    {2, 0xf3, BE_ITEM, BI_SASH},
    {2, 0xff, BE_END, 0},
  }, 8, false};
  const bool present[] = {true, true, true, true, true, true};
  Replay r;
  replayInit(r, log, present);
  CHECK_EQ(r.actions, 4);  // start, golpe+items+cura, golpe+faja, fin: los avisos no cuentan como accion
  const uint16_t heads[] = {0, 1, 5, 7};
  uint16_t head = 0;
  for (int i = 0; i < 4; ++i) {
    CHECK(replayNext(r, head));
    CHECK_EQ(head, heads[i]);
    CHECK(log.ev[head].type != BE_ITEM);
  }
  CHECK_EQ(r.view.hp[0], 60);  // el aviso no toca la vista: la vida la pone la cura
  CHECK_EQ(r.view.hp[3], 30);
  CHECK(!replayNext(r, head));
}

// luchas completas con objetos y bayas repartidos segun la semilla
static void itemFight(uint32_t seed, BattleState& s, BattleLog& log, int fill) {
  uint32_t rng = seed;
  Athlete team[2][3];
  uint8_t levels[2][3];
  for (int slot = 0; slot < 6; ++slot) {
    Athlete a = athleteOf(1 + battleRandom(rng) % BATTLE_COUNT);
    const uint32_t pick = battleRandom(rng);
    a.held = pick % 3 == 0 ? HELD_SASH : pick % 3 == 1 ? HELD_LEFTOVERS : HELD_NONE;
    static const uint8_t kits[] = {KIT_BERRY_HEAL, KIT_BERRY_CURE, KIT_BERRY_RESIST_FIRE | KIT_BERRY_RESIST_WATER,
                                   KIT_BERRY_RESIST_GRASS | KIT_BERRY_HEAL, 0};
    a.kit = kits[pick / 3 % 5];
    team[slot / 3][slot % 3] = a;
    levels[slot / 3][slot % 3] = 30 + battleRandom(rng) % 40;
  }
  battleInit(s, team, levels, seed);
  log.n = fill ? BATTLE_LOG_MAX : 0;  // lleno: cada battleEmit desborda y no escribe
  log.overflow = false;
  battleRun(s, log);
}

TEST(item_events, item_events_do_not_change_the_fight) {
  int con = 0;
  for (uint32_t seed = 1; seed <= 300; ++seed) {
    BattleState a, b;
    BattleLog la = {}, lb = {};
    itemFight(seed, a, la, 0);
    itemFight(seed, b, lb, 1);
    CHECK(lb.overflow);
    CHECK(!la.overflow);
    CHECK_EQ(a.winner, b.winner);
    CHECK_EQ(a.turn, b.turn);
    CHECK_EQ(a.rng, b.rng);
    CHECK(memcmp(&a, &b, sizeof a) == 0);
    con += itemEvents(la, -1) > 0;
  }
  CHECK(con > 150);  // la mayoria de las luchas de prueba tienen algun aviso
}

TEST(item_events, full_fights_replay_with_items_without_extra_actions) {
  for (uint32_t seed = 1; seed <= 300; ++seed) {
    BattleState s;
    BattleLog log = {};
    itemFight(seed, s, log, 0);
    BattleLog plain = {};  // el mismo log sin los BE_ITEM: las acciones y la vista final deben ser las mismas
    for (uint16_t i = 0; i < log.n; ++i)
      if (log.ev[i].type != BE_ITEM) plain.ev[plain.n++] = log.ev[i];
    const bool present[] = {true, true, true, true, true, true};
    Replay r, p;
    replayInit(r, log, present);
    replayInit(p, plain, present);
    CHECK_EQ(r.actions, p.actions);
    uint16_t head, ph;
    while (replayNext(r, head)) {
      CHECK(log.ev[head].type != BE_ITEM);
      CHECK(replayNext(p, ph));
    }
    CHECK_EQ(r.pos, log.n);
    for (int slot = 0; slot < 6; ++slot) {
      CHECK_EQ(r.view.hp[slot], p.view.hp[slot]);
      CHECK_EQ(r.view.hp[slot], battleHpValue(battleSlot(s, slot)));
    }
    // cada BE_ITEM es de un puesto de la lucha, con codigo conocido, y cada uno de Sobras va seguido de su cura
    for (uint16_t i = 0; i < log.n; ++i) {
      if (log.ev[i].type != BE_ITEM) continue;
      CHECK((log.ev[i].actor & 15) < 6);
      CHECK(log.ev[i].value >= BI_SASH && log.ev[i].value <= BI_BERRY_CURE);
      if (log.ev[i].value == BI_LEFTOVERS || log.ev[i].value == BI_BERRY_HEAL)
        CHECK(i + 1 < log.n && log.ev[i + 1].type == BE_HEAL && (log.ev[i + 1].actor & 15) == (log.ev[i].actor & 15));
    }
  }
}

TEST(item_events, log_with_every_item_still_fits) {
  int maxLog = 0, maxPlain = 0;
  for (uint32_t seed = 1; seed <= 600; ++seed) {
    BattleState s;
    BattleLog log = {};
    itemFight(seed, s, log, 0);
    CHECK(!log.overflow);
    int items = 0;
    for (uint16_t i = 0; i < log.n; ++i) items += log.ev[i].type == BE_ITEM;
    if (log.n > maxLog) maxLog = log.n;
    if (log.n - items > maxPlain) maxPlain = log.n - items;
  }
  CHECK(maxLog < BATTLE_LOG_MAX);
  CHECK(maxLog - maxPlain < 100);  // los avisos son una fraccion del log
}

TEST(item_events, replay_strings_exist_in_both_languages) {
  const StrId ids[] = {S_REPLAY_ITEM_SASH, S_REPLAY_ITEM_LEFTOVERS, S_REPLAY_ITEM_RESIST, S_REPLAY_ITEM_HEAL, S_REPLAY_ITEM_CURE};
  for (Lang l : {LANG_EN, LANG_PT}) {
    setLang(l);
    for (StrId id : ids) {
      const char* t = T(id);
      CHECK(*t != 0);
      CHECK(strstr(t, "{1}") && strstr(t, "{2}"));
      for (const char* c = t; *c; ++c) CHECK((uint8_t)*c < 0x80);  // ASCII sin acento
    }
  }
  setLang(LANG_EN);
  CHECK_STREQ(T(S_REPLAY_ITEM_SASH), "{1} hung on with its {2}!");
  setLang(LANG_PT);
  CHECK_STREQ(T(S_REPLAY_ITEM_SASH), "{1} se segurou com a {2}!");
  CHECK_STREQ(T(S_REPLAY_ITEM_LEFTOVERS), "{1} recuperou HP com as {2}");
  setLang(LANG_EN);
}
