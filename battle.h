#pragma once
#include "battle_data.h"
#include "sport.h"

struct BattleMon {
  int16_t dex;
  uint8_t lv;
  uint16_t hp, maxHp, st[5];  // Atq, Def, Atq Esp, Def Esp, Vel.
  uint8_t type1, type2, support, passive;
  int8_t stage[5];
  uint8_t cooldown, coaching[2];
  uint8_t supportPct = 100, helpPct = 100;
  bool helped, flinched;
};

struct BattleSide {
  BattleMon mon[3];
  uint8_t reflectT, tailwindT, followIdx, followT;
};

struct BattleState {
  BattleSide side[2];
  uint8_t turn, trickRoomT, winner;
  uint32_t rng;
};

// Las variantes de ataque y KO codifican eficacia en cuartos: 0, 1, 2, 4, 8, 16.
enum BattleEventType : uint8_t {
  BE_START, BE_INTIMIDATE, BE_ATTACK = 2, BE_FAINT = 19, BE_HEAL = 36,
  BE_SUPPORT, BE_STAGE, BE_TIMER_END, BE_END
};
struct BattleEvent { uint8_t turn, actor, type, value; };
constexpr int BATTLE_LOG_MAX = 511;
constexpr uint8_t BATTLE_NO_SLOT = 15, BATTLE_ONGOING = 2;
struct BattleLog { BattleEvent ev[BATTLE_LOG_MAX]; uint16_t n; bool overflow; };
static_assert(sizeof(BattleEvent) == 4 && sizeof(BattleLog) <= 2048, "Tamano del log");

static inline void battleEmit(BattleState& s, BattleLog& log, int actor, int target,
                              int type, int value) {
  if (log.n >= BATTLE_LOG_MAX) {
    log.overflow = true;
    return;
  }
  log.ev[log.n++] = {s.turn, uint8_t(actor | (target << 4)), uint8_t(type), uint8_t(value)};
}

static inline uint32_t battleRandom(uint32_t& rng) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng;
}

static inline int battleClamp(int value, int low, int high) {
  return value < low ? low : (value > high ? high : value);
}

static inline BattleMon& battleSlot(BattleState& s, int slot) {
  return s.side[slot / 3].mon[slot % 3];
}

static inline void battleSetBoost(BattleState& s, int slot, bool on) {
  battleSlot(s, slot).supportPct = on ? 110 : 100;
}

// Efecto de apoyo de la especie: el suyo o, si no tiene, el del tipo principal.
static inline uint8_t battleSupportOf(uint16_t dex) {
  if (dex < 1 || dex > BATTLE_COUNT) return EFF_NONE;
  const uint8_t s = battleSupport(dex);
  return s == EFF_NONE ? battleDefaultSupport(battleType1(dex)) : s;
}

// Vida maxima (valor devuelto) y Atq, Def, AtqEsp, DefEsp, Vel de un atleta al nivel lv (1..100):
// la cuenta de SPEC.md, la misma de la luchas y de la pantalla de estado. dex valido.
static inline uint16_t battleStatsOf(const Athlete& a, int lv, uint16_t st[5]) {
  lv = battleClamp(lv, 1, 100);
  const int genes[] = {a.geneAtk, a.geneDef, a.geneAtk, a.geneDef, a.geneSpe};
  const int training[] = {a.trAtk, a.trDef, a.trAtk, a.trDef, a.trSpe};
  for (int stat = 0; stat < 5; ++stat) {
    int base = 2 * battleBase(a.dex, BATTLE_ATK + stat) * battleClamp(genes[stat], 90, 110) / 100;
    int trained = (base * lv / 100 + 5) * (200 + battleClamp(training[stat], 0, 100)) / 200;
    st[stat] = a.mega ? trained * 115 / 100 : trained;
  }
  return (2 * battleBase(a.dex, BATTLE_HP) * battleClamp(a.geneDef, 90, 110) / 100) * lv / 100 + lv + 10;
}

// startHp (opcional, 3 valores): HP inicial del lado 0, para la Copa (el dano pasa de una lucha a la
// siguiente). hp 0 = ya cayo: no actua ni aplica Intimidate. nullptr = todos con la vida llena.
static inline void battleInit(BattleState& s, const Athlete team[2][3],
                              const uint8_t lv[2][3], uint32_t seed,
                              const uint16_t* startHp = nullptr) {
  s = {};
  s.rng = seed ? seed : 0x9e3779b9u;
  s.winner = BATTLE_ONGOING;
  for (int side = 0; side < 2; ++side) {
    for (int i = 0; i < 3; ++i) {
      const Athlete& a = team[side][i];
      BattleMon& m = s.side[side].mon[i];
      m.dex = a.dex;
      m.lv = battleClamp(lv[side][i], 1, 100);
      m.support = m.passive = EFF_NONE;
      if (a.dex < 1 || a.dex > BATTLE_COUNT) continue;
      m.hp = m.maxHp = battleStatsOf(a, m.lv, m.st);
      m.type1 = battleType1(a.dex);
      m.type2 = battleType2(a.dex);
      m.support = battleSupportOf(a.dex);
      m.passive = battlePassive(a.dex);
      // escolha del jugador (ya validada por quien monto el Athlete): suporte 0..9, pasiva 9..11
      if (a.supportSel >= 1 && a.supportSel <= EFF_INTIMIDATE + 1) m.support = a.supportSel - 1;
      if (a.passiveSel >= EFF_INTIMIDATE + 1 && a.passiveSel <= EFF_MOXIE + 1) m.passive = a.passiveSel - 1;
      if (side == 0 && startHp && startHp[i] < m.maxHp) m.hp = startHp[i];
    }
  }
  for (int slot = 0; slot < 6; ++slot) {
    if (battleSlot(s, slot).passive != EFF_INTIMIDATE || !battleSlot(s, slot).hp) continue;
    for (BattleMon& enemy : s.side[1 - slot / 3].mon) {
      if (enemy.hp && enemy.stage[0] > -2) --enemy.stage[0];
    }
  }
}

// Comida de la cocina (docs/battle/LAZER.md): sube pct % unos atributos del lado 0 (los tres). kind: 1 Atq y AtqEsp,
// 2 Def y DefEsp, 3 Vel, 4 los cinco; 0 o fuera de rango no hace nada. La vida y el log no se tocan. Llamar tras
// battleInit y antes de battleRun.
static inline void battleApplyMeal(BattleState& s, uint8_t kind, uint8_t pct) {
  if (kind < 1 || kind > 4 || !pct) return;
  static const uint8_t MASK[5] = {0, 0b00101, 0b01010, 0b10000, 0b11111};  // bit i = st[i]
  for (BattleMon& m : s.side[0].mon) {
    if (m.maxHp == 0) continue;
    for (int i = 0; i < 5; ++i)
      if (MASK[kind] >> i & 1) m.st[i] = (uint16_t)battleClamp(m.st[i] * (100 + pct) / 100, 0, 65535);
  }
}

static inline int battleStage(const BattleMon& m, int stat) {
  int stage = m.stage[stat];
  if (stat < 2) stage += (m.coaching[0] != 0) + (m.coaching[1] != 0);
  return battleClamp(stage, -2, 2);
}

static inline int battleEffectiveness(const BattleMon& a, const BattleMon& d) {
  const int quarters[] = {0, 1, 2, 4};
  return quarters[battleTypeEffectiveness(a.type1, d.type1)] *
         quarters[d.type2 == BATTLE_TYPE_NONE ? 2 : battleTypeEffectiveness(a.type1, d.type2)];
}

static inline int battleDamage(const BattleMon& a, const BattleMon& d, bool barrier, int roll) {
  int effectiveness = battleEffectiveness(a, d);
  if (!effectiveness) return 0;
  int attack = a.st[0] >= a.st[2] ? 0 : 2;
  int defense = attack + 1;
  const int stageDen[] = {9, 3, 1, 2, 4};
  const int stageNum[] = {4, 2, 1, 3, 9};
  int as = battleStage(a, attack) + 2, ds = battleStage(d, defense) + 2;
  uint32_t numerator = (2 * a.lv / 5 + 2) * 60 * a.st[attack] * stageNum[as] * stageDen[ds];
  uint32_t denominator = 50 * d.st[defense] * stageDen[as] * stageNum[ds];
  uint32_t base = numerator / denominator + 2;
  // Mantiene el mismo redondeo cuando el apoyo no tiene bonificacion.
  int help = a.helped ? 3 * a.helpPct / 2 : 100;
  int damage = uint64_t(base) * 3 * effectiveness * help * roll / (80000 * (barrier ? 2 : 1));
  return damage ? damage : 1;
}

static inline int battleHpValue(const BattleMon& m) {
  if (!m.hp) return 0;
  if (m.hp == m.maxHp) return 255;
  return battleClamp(255 * m.hp / m.maxHp, 1, 254);
}

struct BattleAction {
  int actor, target, effect, priority, speed;
  uint32_t tie;
};

static inline int battleAttackTarget(BattleState& s, int actor) {
  const BattleMon& a = battleSlot(s, actor);
  int enemySide = 1 - actor / 3;
  const BattleSide& enemies = s.side[enemySide];
  if (enemies.followT && enemies.mon[enemies.followIdx].hp)
    return enemySide * 3 + enemies.followIdx;
  int best = -1, bestDamage = -1;
  bool bestKo = false;
  for (int i = 0; i < 3; ++i) {
    const BattleMon& d = enemies.mon[i];
    if (!d.hp) continue;
    int damage = battleDamage(a, d, enemies.reflectT != 0, 85);
    bool ko = damage >= d.hp;
    if ((ko && !bestKo) || (ko == bestKo && damage > bestDamage)) {
      best = enemySide * 3 + i;
      bestDamage = damage;
      bestKo = ko;
    }
  }
  return best;
}

static inline BattleAction battleChoose(BattleState& s, int actor) {
  int side = actor / 3, own = side * 3, enemy = (1 - side) * 3;
  const BattleSide& allies = s.side[side];
  const BattleMon& a = battleSlot(s, actor);
  BattleAction action = {actor, -1, EFF_NONE, 0,
                         a.st[4] * (allies.tailwindT ? 2 : 1), battleRandom(s.rng)};
  if (a.cooldown) return action;
  int weakest = -1, lowest = 1001, strongest = -1;
  for (int i = own; i < own + 3; ++i) {
    const BattleMon& m = battleSlot(s, i);
    if (!m.hp) continue;
    int ratio = 1000 * m.hp / m.maxHp;
    if (ratio < lowest) {
      weakest = i;
      lowest = ratio;
    }
    if (i != actor && (strongest < 0 || m.st[0] > battleSlot(s, strongest).st[0]))
      strongest = i;
  }

  switch (a.support) {
    case EFF_HEAL_PULSE:
    case EFF_LIFE_DEW:
      if (lowest < 400) action.target = weakest;
      break;
    case EFF_FAKE_OUT:
    case EFF_INTIMIDATE:
      if (s.turn == 1) {
        int best = -1;
        for (int i = enemy; i < enemy + 3; ++i) {
          const BattleMon& m = battleSlot(s, i);
          if (!m.hp || (a.support == EFF_INTIMIDATE && m.stage[0] == -2)) continue;
          int power = a.support == EFF_FAKE_OUT && m.st[2] > m.st[0] ? m.st[2] : m.st[0];
          if (power > best) {
            best = power;
            action.target = i;
          }
        }
      }
      break;
    case EFF_BARRIER:
    case EFF_TAILWIND:
    case EFF_TRICK_ROOM:
      if (s.turn == 1) action.target = actor;
      break;
    case EFF_HELPING_HAND:
    case EFF_COACHING:
      if (strongest >= 0) {
        const BattleMon& m = battleSlot(s, strongest);
        if (!m.helped && !m.coaching[0] && !m.coaching[1])
          action.target = strongest;
      }
      break;
    case EFF_REDIRECT:
      if (lowest < 500 && weakest != actor) action.target = actor;
      break;
  }
  if (action.target >= 0) {
    action.effect = a.support;
    if (a.support == EFF_HELPING_HAND) action.priority = 5;
    if (a.support == EFF_FAKE_OUT) action.priority = 3;
  }
  return action;
}

static inline void battleLogStage(BattleState& s, BattleLog& log, int actor, int target, int stat) {
  battleEmit(s, log, actor, target, BE_STAGE, stat * 8 + battleStage(battleSlot(s, target), stat) + 2);
}

static inline void battleHeal(BattleState& s, BattleLog& log, int actor, int target, int percent) {
  BattleMon& m = battleSlot(s, target);
  int hp = battleClamp(m.hp + m.maxHp * percent / 100, 0, m.maxHp);
  if (hp == m.hp) return;
  m.hp = hp;
  battleEmit(s, log, actor, target, BE_HEAL, battleHpValue(m));
}

static inline void battleAttack(BattleState& s, BattleLog& log, int actor) {
  int target = battleAttackTarget(s, actor);
  if (target < 0) return;
  BattleMon& a = battleSlot(s, actor);
  BattleMon& d = battleSlot(s, target);
  int roll = 85 + battleRandom(s.rng) % 16;
  int damage = battleDamage(a, d, s.side[target / 3].reflectT != 0, roll);
  a.helped = false;
  if (damage >= d.hp && d.passive == EFF_STURDY && d.hp == d.maxHp) damage = d.hp - 1;
  d.hp = damage >= d.hp ? 0 : d.hp - damage;
  int effectiveness = battleEffectiveness(a, d);
  battleEmit(s, log, actor, target, (d.hp ? BE_ATTACK : BE_FAINT) + effectiveness, battleHpValue(d));
  if (!d.hp && a.passive == EFF_MOXIE && a.stage[0] < 2) {
    ++a.stage[0];
    battleLogStage(s, log, actor, actor, 0);
  }
}

static inline void battleSupportAction(BattleState& s, BattleLog& log, const BattleAction& action) {
  int actor = action.actor, target = action.target, effect = action.effect;
  BattleMon& a = battleSlot(s, actor);
  BattleSide& allies = s.side[actor / 3];
  if (effect == EFF_NONE || !battleSlot(s, target).hp) {
    battleAttack(s, log, actor);
    return;
  }
  BattleMon& m = battleSlot(s, target);
  if ((effect == EFF_HELPING_HAND && m.helped) ||
      (effect == EFF_INTIMIDATE && m.stage[0] == -2)) {
    battleAttack(s, log, actor);
    return;
  }

  a.cooldown = 4;
  battleEmit(s, log, actor, target, BE_SUPPORT, effect);
  switch (effect) {
    case EFF_HELPING_HAND: m.helped = true; m.helpPct = a.supportPct; break;
    case EFF_COACHING:
      for (int i = 0; i < 3; ++i) {
        int slot = actor / 3 * 3 + i;
        BattleMon& ally = allies.mon[i];
        if (slot == actor || !ally.hp) continue;
        uint8_t& timer = ally.coaching[ally.coaching[0] ? 1 : 0];
        timer = 3;
        battleLogStage(s, log, actor, slot, 0);
        battleLogStage(s, log, actor, slot, 1);
      }
      break;
    case EFF_HEAL_PULSE: battleHeal(s, log, actor, target, 50 * a.supportPct / 100); break;
    case EFF_LIFE_DEW:
      for (int i = 0; i < 3; ++i) {
        if (allies.mon[i].hp) battleHeal(s, log, actor, actor / 3 * 3 + i, 15 * a.supportPct / 100);
      }
      break;
    case EFF_REDIRECT: allies.followIdx = actor % 3; allies.followT = 2; break;
    case EFF_BARRIER: allies.reflectT = 3; break;
    case EFF_TAILWIND: allies.tailwindT = 4; break;
    case EFF_TRICK_ROOM: s.trickRoomT = s.trickRoomT ? 0 : 5; break;
    case EFF_FAKE_OUT: m.flinched = true; break;
    case EFF_INTIMIDATE:
      --m.stage[0];
      battleLogStage(s, log, actor, target, 0);
      break;
  }
}

static inline void battleTick(BattleState& s, BattleLog& log, uint8_t& timer, int slot, int effect) {
  if (timer && !--timer) battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_TIMER_END, effect);
}

static inline bool battleFinish(BattleState& s, BattleLog& log) {
  int alive[2] = {}, score[2] = {};
  for (int side = 0; side < 2; ++side) {
    for (const BattleMon& m : s.side[side].mon) {
      if (!m.hp) continue;
      ++alive[side];
      score[side] += 1000 * m.hp / m.maxHp;
    }
  }
  if (alive[0] && alive[1] && s.turn < 30) return false;
  s.winner = alive[0] && (!alive[1] || score[0] > score[1]) ? 0 : 1;
  battleEmit(s, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_END, s.winner);
  return true;
}

static inline bool battleBefore(const BattleAction& a, const BattleAction& b, bool trickRoom) {
  if (a.priority != b.priority) return a.priority > b.priority;
  if (a.speed != b.speed) return trickRoom ? a.speed < b.speed : a.speed > b.speed;
  return a.tie > b.tie;
}

static inline bool battleStep(BattleState& s, BattleLog& log) {
  if (s.winner != BATTLE_ONGOING) return false;
  if (!s.turn) {
    battleEmit(s, log, BATTLE_NO_SLOT, BATTLE_NO_SLOT, BE_START, 0);
    for (int slot = 0; slot < 6; ++slot) {
      if (battleSlot(s, slot).passive == EFF_INTIMIDATE && battleSlot(s, slot).hp)
        battleEmit(s, log, slot, BATTLE_NO_SLOT, BE_INTIMIDATE, EFF_INTIMIDATE);
    }
    if (battleFinish(s, log)) return false;
  }

  ++s.turn;
  BattleAction order[6];
  int count = 0;
  for (int slot = 0; slot < 6; ++slot) {
    if (!battleSlot(s, slot).hp) continue;
    BattleAction next = battleChoose(s, slot);
    int pos = count++;
    while (pos && battleBefore(next, order[pos - 1], s.trickRoomT != 0)) {
      order[pos] = order[pos - 1];
      --pos;
    }
    order[pos] = next;
  }
  for (int i = 0; i < count; ++i) {
    const BattleMon& m = battleSlot(s, order[i].actor);
    if (m.hp && !m.flinched) battleSupportAction(s, log, order[i]);
  }

  for (int side = 0; side < 2; ++side) {
    BattleSide& team = s.side[side];
    battleTick(s, log, team.reflectT, side * 3, EFF_BARRIER);
    battleTick(s, log, team.tailwindT, side * 3, EFF_TAILWIND);
    battleTick(s, log, team.followT, side * 3 + team.followIdx, EFF_REDIRECT);
    for (int i = 0; i < 3; ++i) {
      BattleMon& m = team.mon[i];
      if (m.cooldown) --m.cooldown;
      m.helped = m.flinched = false;
      bool expired = false;
      for (uint8_t& timer : m.coaching) {
        if (timer && !--timer) expired = true;
      }
      if (expired) {
        int slot = side * 3 + i;
        battleLogStage(s, log, slot, slot, 0);
        battleLogStage(s, log, slot, slot, 1);
      }
    }
  }
  battleTick(s, log, s.trickRoomT, BATTLE_NO_SLOT, EFF_TRICK_ROOM);
  battleFinish(s, log);
  return true;
}

static inline uint8_t battleRun(BattleState& s, BattleLog& log) {
  while (battleStep(s, log)) {}
  return s.winner;
}
