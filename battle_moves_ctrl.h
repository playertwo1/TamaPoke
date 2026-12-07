#pragma once
// Fatia I.2d (docs/battle/FASE10-I-EFEITOS.md): logica pura e deterministica para
// golpes de estado, campo, hazards, protecao, controle e itens (190 golpes).
// Modulo independente para acoplamento futuro em battle.h / battle_moves.h.
#include <stdint.h>

// Constantes espelhadas de sport.h / battle_status.h / battle_data.h para manter o modulo 100% independente.
enum : uint8_t {
  BMC_TY_NORMAL = 0, BMC_TY_FIRE, BMC_TY_WATER, BMC_TY_GRASS, BMC_TY_ELECTRIC,
  BMC_TY_ICE, BMC_TY_FIGHTING, BMC_TY_POISON, BMC_TY_GROUND, BMC_TY_FLYING,
  BMC_TY_PSYCHIC, BMC_TY_BUG, BMC_TY_ROCK, BMC_TY_GHOST, BMC_TY_DRAGON,
  BMC_TY_DARK, BMC_TY_STEEL, BMC_TY_FAIRY, BMC_TY_NONE = 31
};

enum : uint8_t {
  BMC_BS_NONE = 0, BMC_BS_POISON, BMC_BS_BURN, BMC_BS_PARALYSIS, BMC_BS_SLEEP, BMC_BS_FREEZE
};

// Sub-efeitos da Fatia I.2d
enum BmcEffect : uint8_t {
  BMC_NONE = 0,
  // Hazards e manipulacao de campo
  BMC_STEALTH_ROCK,
  BMC_SPIKES,
  BMC_TOXIC_SPIKES,
  BMC_STICKY_WEB,
  BMC_HAZARD_CLEAR,     // Rapid Spin, Defog, Mortal Spin, Tidy Up
  BMC_COURT_CHANGE,     // Court Change (troca hazards e telas entre lados)
  // Substituto
  BMC_SUBSTITUTE,
  BMC_SHED_TAIL,
  // Dreno residual e cura atrasada
  BMC_LEECH_SEED,
  BMC_WISH,
  BMC_REST,
  BMC_PAIN_SPLIT,
  // Protecao e Endure
  BMC_PROTECT,          // Protect, Detect
  BMC_KINGS_SHIELD,     // King's Shield (-1 Atq em contato)
  BMC_SPIKY_SHIELD,     // Spiky Shield (-1/8 maxHp em contato)
  BMC_BANEFUL_BUNKER,   // Baneful Bunker (veneno em contato)
  BMC_OBSTRUCT,         // Obstruct (-2 Def em contato)
  BMC_SILK_TRAP,        // Silk Trap (-1 Vel em contato)
  BMC_BURNING_BULWARK,  // Burning Bulwark (queimadura em contato)
  BMC_ENDURE,           // Endure (segura em 1 HP)
  // Controle de acoes
  BMC_ENCORE,
  BMC_DISABLE,
  BMC_TAUNT,
  // Manipulacao de estagios
  BMC_HAZE,
  BMC_CLEAR_SMOG,
  BMC_TOPSY_TURVY,
  BMC_HEART_SWAP,
  BMC_PSYCH_UP,
  BMC_BELLY_DRUM,
  BMC_SHELL_SMASH,
  // KO atrasado / vinculo / maldicao
  BMC_PERISH_SONG,
  BMC_DESTINY_BOND,
  BMC_CURSE,
  // Confusao
  BMC_CONFUSE,          // Confuse Ray, Supersonic, Sweet Kiss, Teeter Dance
  BMC_SWAGGER,          // Confusao +2 Atq
  BMC_FLATTER,          // Confusao +1 AtqEsp
  // Itens e telas
  BMC_KNOCK_OFF,
  BMC_TRICK,            // Trick, Switcheroo
  BMC_THIEF,            // Thief, Covet
  BMC_LIGHT_SCREEN,     // Light Screen, Aurora Veil
  BMC_SAFEGUARD,
  BMC_MIST,
  // Adaptacoes deterministicas 3v3 sem troca
  BMC_PHAZE,            // Roar, Whirlwind, Dragon Tail, Circle Throw
  BMC_BATON_PASS,
  BMC_ALLY_SWITCH,
  BMC_TELEPORT,
  BMC_QUASH
};

// RNG deterministico identico a battleRandom() de battle.h
static inline uint32_t bmcRandom(uint32_t& rng) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng;
}

static inline int bmcClamp(int v, int lo, int hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

// ---------------------------------------------------------------------------
// 1. Hazards de lado (BattleSide::hazards = 1 byte)
// Layout: spikes:2 | toxicSpikes:2 | stealthRock:1 | stickyWeb:1 | mist:1 | safeguard:1
// ---------------------------------------------------------------------------
struct BmcSideHazards {
  uint8_t spikes;       // 0..3
  uint8_t toxicSpikes;  // 0..2
  bool stealthRock;
  bool stickyWeb;
  bool mist;
  bool safeguard;
};

static inline uint8_t bmcPackHazards(const BmcSideHazards& h) {
  return (uint8_t)((bmcClamp(h.spikes, 0, 3) & 3) |
                   ((bmcClamp(h.toxicSpikes, 0, 2) & 3) << 2) |
                   ((h.stealthRock ? 1 : 0) << 4) |
                   ((h.stickyWeb ? 1 : 0) << 5) |
                   ((h.mist ? 1 : 0) << 6) |
                   ((h.safeguard ? 1 : 0) << 7));
}

static inline BmcSideHazards bmcUnpackHazards(uint8_t raw) {
  BmcSideHazards h{};
  h.spikes = raw & 3;
  h.toxicSpikes = (raw >> 2) & 3;
  h.stealthRock = (raw >> 4) & 1;
  h.stickyWeb = (raw >> 5) & 1;
  h.mist = (raw >> 6) & 1;
  h.safeguard = (raw >> 7) & 1;
  return h;
}

static inline bool bmcApplyHazard(uint8_t& hazardsRaw, BmcEffect eff) {
  BmcSideHazards h = bmcUnpackHazards(hazardsRaw);
  bool changed = false;
  switch (eff) {
    case BMC_STEALTH_ROCK:
      if (!h.stealthRock) { h.stealthRock = true; changed = true; }
      break;
    case BMC_SPIKES:
      if (h.spikes < 3) { ++h.spikes; changed = true; }
      break;
    case BMC_TOXIC_SPIKES:
      if (h.toxicSpikes < 2) { ++h.toxicSpikes; changed = true; }
      break;
    case BMC_STICKY_WEB:
      if (!h.stickyWeb) { h.stickyWeb = true; changed = true; }
      break;
    case BMC_MIST:
      if (!h.mist) { h.mist = true; changed = true; }
      break;
    case BMC_SAFEGUARD:
      if (!h.safeguard) { h.safeguard = true; changed = true; }
      break;
    default:
      break;
  }
  hazardsRaw = bmcPackHazards(h);
  return changed;
}

// Limpa hazards do lado (Rapid Spin / Defog / Mortal Spin / Tidy Up). Preserva mist/safeguard se keepScreens=true.
static inline bool bmcClearHazards(uint8_t& hazardsRaw, bool keepScreens = true) {
  BmcSideHazards h = bmcUnpackHazards(hazardsRaw);
  const bool had = h.spikes || h.toxicSpikes || h.stealthRock || h.stickyWeb || (!keepScreens && (h.mist || h.safeguard));
  h.spikes = 0;
  h.toxicSpikes = 0;
  h.stealthRock = false;
  h.stickyWeb = false;
  if (!keepScreens) {
    h.mist = false;
    h.safeguard = false;
  }
  hazardsRaw = bmcPackHazards(h);
  return had;
}

// Efeito de Stealth Rock em quartos de eficacia (Rock vs type1/type2):
// rockQuarters = 1 (0.25x), 2 (0.5x), 4 (1x), 8 (2x), 16 (4x).
// Dano = max(1, maxHp * rockQuarters / 32): 1x -> 1/8, 2x -> 1/4, 4x -> 1/2, 0.5x -> 1/16, 0.25x -> 1/32.
static inline uint16_t bmcStealthRockDamage(uint16_t maxHp, uint8_t rockQuarters) {
  if (!maxHp || !rockQuarters) return 0;
  uint32_t dmg = (uint32_t)maxHp * rockQuarters / 32;
  return dmg ? (uint16_t)dmg : (uint16_t)1;
}

// Dano de Spikes (0 se Flying): 1 camada = 1/8, 2 camadas = 1/6, 3 camadas = 1/4.
static inline uint16_t bmcSpikesDamage(uint16_t maxHp, uint8_t layers, uint8_t type1, uint8_t type2) {
  if (!maxHp || !layers || type1 == BMC_TY_FLYING || type2 == BMC_TY_FLYING) return 0;
  const uint8_t div = layers == 1 ? 8 : (layers == 2 ? 6 : 4);
  uint16_t dmg = maxHp / div;
  return dmg ? dmg : 1;
}

// Resultado da ativacao de hazards na entrada de reforco (ou inicio de fase no 3v3).
struct BmcHazardTriggerResult {
  uint16_t damage;
  uint8_t appliedStatus;  // BMC_BS_POISON ou BMC_BS_NONE
  int8_t speDelta;        // -1 por Sticky Web ou 0
  bool absorbedToxic;     // tipo Veneno no chao absorve Toxic Spikes
};

static inline BmcHazardTriggerResult bmcTriggerHazards(uint8_t& hazardsRaw, uint16_t& hp, uint16_t maxHp,
                                                       uint8_t type1, uint8_t type2, uint8_t rockQuarters,
                                                       uint8_t currentStatus, int8_t& speStage,
                                                       int8_t minStage = -6) {
  BmcHazardTriggerResult res{};
  if (!hp || !maxHp) return res;
  BmcSideHazards h = bmcUnpackHazards(hazardsRaw);
  const bool airborne = (type1 == BMC_TY_FLYING || type2 == BMC_TY_FLYING);

  uint32_t totalDmg = 0;
  if (h.stealthRock) totalDmg += bmcStealthRockDamage(maxHp, rockQuarters);
  if (h.spikes) totalDmg += bmcSpikesDamage(maxHp, h.spikes, type1, type2);

  if (totalDmg > 0) {
    uint16_t applied = totalDmg >= hp ? hp : (uint16_t)totalDmg;
    hp -= applied;
    res.damage = applied;
  }
  if (!hp) return res;

  if (h.toxicSpikes && !airborne) {
    if (type1 == BMC_TY_POISON || type2 == BMC_TY_POISON) {
      h.toxicSpikes = 0;
      hazardsRaw = bmcPackHazards(h);
      res.absorbedToxic = true;
    } else if (currentStatus == BMC_BS_NONE && !h.safeguard &&
               type1 != BMC_TY_STEEL && type2 != BMC_TY_STEEL) {
      res.appliedStatus = BMC_BS_POISON;
    }
  }

  if (h.stickyWeb && !airborne && !h.mist && speStage > minStage) {
    --speStage;
    res.speDelta = -1;
  }
  return res;
}

// Court Change: troca hazards e temporizadores de tela/tailwind entre os dois lados.
struct BmcSideField {
  uint8_t hazards;
  uint8_t reflectT;
  uint8_t lightScreenT;
  uint8_t tailwindT;
};

static inline void bmcCourtChange(BmcSideField& a, BmcSideField& b) {
  BmcSideField tmp = a;
  a = b;
  b = tmp;
}

// ---------------------------------------------------------------------------
// 2. Substitute / Shed Tail
// ---------------------------------------------------------------------------
static inline bool bmcCreateSubstitute(uint16_t& hp, uint16_t maxHp, uint16_t& subHp, uint8_t costDiv = 4) {
  if (!maxHp || subHp > 0 || costDiv == 0) return false;
  uint16_t cost = maxHp / costDiv;
  if (cost == 0) cost = 1;
  if (hp <= cost) return false;
  uint16_t dollHp = maxHp / 4;
  if (dollHp == 0) dollHp = 1;
  hp -= cost;
  subHp = dollHp;
  return true;
}

// Absorve dano direto no substituto. Retorna dano remanescente no HP real (0 se totalmente absorvido).
static inline uint16_t bmcAbsorbSubstitute(uint16_t& subHp, uint16_t damage, bool& brokeSub) {
  brokeSub = false;
  if (!subHp || !damage) return damage;
  if (damage >= subHp) {
    subHp = 0;
    brokeSub = true;
    return 0;  // excesso nao vaza para o HP do Pokemon
  }
  subHp -= damage;
  return 0;
}

// ---------------------------------------------------------------------------
// 3. Leech Seed & Wish & Rest & Pain Split
// ---------------------------------------------------------------------------
static inline bool bmcApplyLeechSeed(uint8_t& leechBy, uint8_t casterSlot1Based, uint8_t targetType1, uint8_t targetType2) {
  if (leechBy != 0 || casterSlot1Based == 0) return false;
  if (targetType1 == BMC_TY_GRASS || targetType2 == BMC_TY_GRASS) return false;
  leechBy = casterSlot1Based;
  return true;
}

// Tick de fim de turno de Leech Seed: drena max(1, targetMaxHp / 8) e cura o lancador (ate casterMaxHp).
// Retorna quanto foi drenado.
static inline uint16_t bmcTickLeechSeed(uint8_t leechBy, uint16_t& targetHp, uint16_t targetMaxHp,
                                        uint16_t& casterHp, uint16_t casterMaxHp) {
  if (!leechBy || !targetHp || !casterHp || !targetMaxHp) return 0;
  uint16_t drain = targetMaxHp / 8;
  if (drain == 0) drain = 1;
  if (drain > targetHp) drain = targetHp;
  targetHp -= drain;
  uint32_t healed = (uint32_t)casterHp + drain;
  casterHp = healed > casterMaxHp ? casterMaxHp : (uint16_t)healed;
  return drain;
}

// Wish: agenda cura de maxHp / 2 apos 2 turnos.
static inline bool bmcStartWish(uint8_t& wishT, uint16_t& wishHeal, uint16_t casterMaxHp) {
  if (wishT > 0 || !casterMaxHp) return false;
  wishT = 2;
  uint16_t val = casterMaxHp / 2;
  wishHeal = val ? val : 1;
  return true;
}

// Tick de fim de turno do Wish: decrementa wishT; quando chega a 0, cura o posto ativo vivo.
static inline uint16_t bmcTickWish(uint8_t& wishT, uint16_t& wishHeal, uint16_t& activeHp, uint16_t activeMaxHp) {
  if (wishT == 0) return 0;
  --wishT;
  if (wishT > 0) return 0;
  uint16_t amount = wishHeal;
  wishHeal = 0;
  if (!activeHp || !activeMaxHp || !amount) return 0;
  uint32_t nextHp = (uint32_t)activeHp + amount;
  uint16_t clamped = nextHp > activeMaxHp ? activeMaxHp : (uint16_t)nextHp;
  uint16_t actual = clamped - activeHp;
  activeHp = clamped;
  return actual;
}

static inline bool bmcUseRest(uint16_t& hp, uint16_t maxHp, uint8_t& status, uint8_t& statusT) {
  if (!hp || !maxHp || hp == maxHp) return false;
  hp = maxHp;
  status = BMC_BS_SLEEP;
  statusT = 2;
  return true;
}

static inline void bmcPainSplit(uint16_t& hpA, uint16_t maxA, uint16_t& hpB, uint16_t maxB) {
  if (!hpA || !hpB) return;
  uint16_t avg = (uint16_t)(((uint32_t)hpA + hpB) / 2);
  if (avg == 0) avg = 1;
  hpA = avg > maxA ? maxA : avg;
  hpB = avg > maxB ? maxB : avg;
}

// ---------------------------------------------------------------------------
// 4. Protecao com efeito e Endure
// ---------------------------------------------------------------------------
static inline uint8_t bmcProtectSuccessPct(uint8_t consecutiveUses) {
  if (consecutiveUses == 0) return 100;
  if (consecutiveUses == 1) return 33;
  if (consecutiveUses == 2) return 11;
  return 3;
}

static inline bool bmcTryProtect(uint8_t& consecutiveUses, uint32_t& rng) {
  const uint8_t pct = bmcProtectSuccessPct(consecutiveUses);
  if (pct == 100 || (bmcRandom(rng) % 100) < pct) {
    if (consecutiveUses < 255) ++consecutiveUses;
    return true;
  }
  consecutiveUses = 0;
  return false;
}

struct BmcProtectPunish {
  uint16_t recoilDmg;     // Spiky Shield: 1/8 maxHp do atacante
  int8_t atkDelta;        // King's Shield: -1 Atq
  int8_t defDelta;        // Obstruct: -2 Def
  int8_t speDelta;        // Silk Trap: -1 Vel
  uint8_t statusApplied;  // Baneful Bunker: veneno; Burning Bulwark: queimadura
};

static inline BmcProtectPunish bmcResolveProtectContact(BmcEffect shieldEff, bool isContactMove,
                                                        uint16_t& attackerHp, uint16_t attackerMaxHp,
                                                        int8_t& atkStage, int8_t& defStage, int8_t& speStage,
                                                        uint8_t& attackerStatus, uint8_t attackerType1, uint8_t attackerType2,
                                                        int8_t minStage = -6) {
  BmcProtectPunish p{};
  if (!isContactMove || !attackerHp) return p;

  switch (shieldEff) {
    case BMC_SPIKY_SHIELD: {
      uint16_t dmg = attackerMaxHp / 8;
      if (dmg == 0) dmg = 1;
      if (dmg > attackerHp) dmg = attackerHp;
      attackerHp -= dmg;
      p.recoilDmg = dmg;
      break;
    }
    case BMC_KINGS_SHIELD:
      if (atkStage > minStage) { --atkStage; p.atkDelta = -1; }
      break;
    case BMC_OBSTRUCT: {
      int8_t next = (int8_t)bmcClamp(defStage - 2, minStage, 6);
      p.defDelta = next - defStage;
      defStage = next;
      break;
    }
    case BMC_SILK_TRAP:
      if (speStage > minStage) { --speStage; p.speDelta = -1; }
      break;
    case BMC_BANEFUL_BUNKER:
      if (attackerStatus == BMC_BS_NONE &&
          attackerType1 != BMC_TY_POISON && attackerType2 != BMC_TY_POISON &&
          attackerType1 != BMC_TY_STEEL && attackerType2 != BMC_TY_STEEL) {
        attackerStatus = BMC_BS_POISON;
        p.statusApplied = BMC_BS_POISON;
      }
      break;
    case BMC_BURNING_BULWARK:
      if (attackerStatus == BMC_BS_NONE &&
          attackerType1 != BMC_TY_FIRE && attackerType2 != BMC_TY_FIRE) {
        attackerStatus = BMC_BS_BURN;
        p.statusApplied = BMC_BS_BURN;
      }
      break;
    default:
      break;
  }
  return p;
}

static inline uint16_t bmcApplyEndure(uint16_t hp, uint16_t damage, bool endureActive) {
  if (endureActive && hp > 0 && damage >= hp) return 1;
  return damage >= hp ? 0 : (uint16_t)(hp - damage);
}

// ---------------------------------------------------------------------------
// 5. Controle de acoes: Encore, Disable, Taunt (1 byte cada em BattleMon)
// Layout encore/disable: slotMove:2 | turns:4 | active:1 | rsv:1
// ---------------------------------------------------------------------------
struct BmcMoveLock {
  uint8_t slotMove;  // 0..3
  uint8_t turns;     // 0..15
  bool active;
};

static inline uint8_t bmcPackMoveLock(const BmcMoveLock& l) {
  return (uint8_t)((l.slotMove & 3) | ((l.turns & 15) << 2) | ((l.active ? 1 : 0) << 6));
}

static inline BmcMoveLock bmcUnpackMoveLock(uint8_t raw) {
  BmcMoveLock l{};
  l.slotMove = raw & 3;
  l.turns = (raw >> 2) & 15;
  l.active = (raw >> 6) & 1;
  return l;
}

static inline bool bmcApplyEncore(uint8_t& encoreRaw, uint8_t lastMoveSlot, bool hasLastMove) {
  if (!hasLastMove || lastMoveSlot > 3) return false;
  BmcMoveLock cur = bmcUnpackMoveLock(encoreRaw);
  if (cur.active) return false;
  cur.slotMove = lastMoveSlot;
  cur.turns = 3;
  cur.active = true;
  encoreRaw = bmcPackMoveLock(cur);
  return true;
}

static inline bool bmcApplyDisable(uint8_t& disableRaw, uint8_t lastMoveSlot, bool hasLastMove) {
  if (!hasLastMove || lastMoveSlot > 3) return false;
  BmcMoveLock cur = bmcUnpackMoveLock(disableRaw);
  if (cur.active) return false;
  cur.slotMove = lastMoveSlot;
  cur.turns = 4;
  cur.active = true;
  disableRaw = bmcPackMoveLock(cur);
  return true;
}

static inline bool bmcApplyTaunt(uint8_t& tauntT) {
  if (tauntT > 0) return false;
  tauntT = 3;
  return true;
}

static inline bool bmcIsMoveBlocked(uint8_t encoreRaw, uint8_t disableRaw, uint8_t tauntT,
                                    uint8_t moveSlot, uint8_t moveCat) {
  if (tauntT > 0 && moveCat == 2) return true;
  const BmcMoveLock dis = bmcUnpackMoveLock(disableRaw);
  if (dis.active && dis.slotMove == moveSlot) return true;
  const BmcMoveLock enc = bmcUnpackMoveLock(encoreRaw);
  if (enc.active && enc.slotMove != moveSlot) return true;
  return false;
}

static inline void bmcTickActionControls(uint8_t& encoreRaw, uint8_t& disableRaw, uint8_t& tauntT) {
  if (tauntT > 0) --tauntT;
  BmcMoveLock enc = bmcUnpackMoveLock(encoreRaw);
  if (enc.active) {
    if (enc.turns > 0) --enc.turns;
    if (enc.turns == 0) enc.active = false;
    encoreRaw = bmcPackMoveLock(enc);
  }
  BmcMoveLock dis = bmcUnpackMoveLock(disableRaw);
  if (dis.active) {
    if (dis.turns > 0) --dis.turns;
    if (dis.turns == 0) dis.active = false;
    disableRaw = bmcPackMoveLock(dis);
  }
}

// ---------------------------------------------------------------------------
// 6. Reset e manipulacao de estagios (Haze, Clear Smog, Belly Drum, etc.)
// ---------------------------------------------------------------------------
static inline void bmcResetStages(int8_t stages[5]) {
  for (int i = 0; i < 5; ++i) stages[i] = 0;
}

static inline void bmcTopsyTurvy(int8_t stages[5]) {
  for (int i = 0; i < 5; ++i) stages[i] = (int8_t)(-stages[i]);
}

static inline void bmcHeartSwap(int8_t stagesA[5], int8_t stagesB[5]) {
  for (int i = 0; i < 5; ++i) {
    int8_t t = stagesA[i];
    stagesA[i] = stagesB[i];
    stagesB[i] = t;
  }
}

static inline void bmcPsychUp(int8_t userStages[5], const int8_t targetStages[5]) {
  for (int i = 0; i < 5; ++i) userStages[i] = targetStages[i];
}

// Belly Drum: custa 50% maxHp, maximiza Atk (maxStage = 6 por padrao, ou 2 no motor 3v3).
static inline bool bmcBellyDrum(uint16_t& hp, uint16_t maxHp, int8_t& atkStage, int8_t maxStage = 6) {
  if (!maxHp || atkStage >= maxStage) return false;
  uint16_t cost = maxHp / 2;
  if (cost == 0) cost = 1;
  if (hp <= cost) return false;
  hp -= cost;
  atkStage = maxStage;
  return true;
}

// Shell Smash: -1 Def/SpD, +2 Atk/SpA/Spe
static inline void bmcShellSmash(int8_t stages[5], int8_t minStage = -6, int8_t maxStage = 6) {
  stages[0] = (int8_t)bmcClamp(stages[0] + 2, minStage, maxStage);
  stages[1] = (int8_t)bmcClamp(stages[1] - 1, minStage, maxStage);
  stages[2] = (int8_t)bmcClamp(stages[2] + 2, minStage, maxStage);
  stages[3] = (int8_t)bmcClamp(stages[3] - 1, minStage, maxStage);
  stages[4] = (int8_t)bmcClamp(stages[4] + 2, minStage, maxStage);
}

// ---------------------------------------------------------------------------
// 7. Perish Song, Destiny Bond e Curse (BattleMon::miscFlags = 1 byte)
// Layout: perishT:3 | destinyBond:1 | endure:1 | nightmare:1 | curse:1 | lastWasSpec:1
// ---------------------------------------------------------------------------
struct BmcMiscFlags {
  uint8_t perishT;    // 0 = inativo; 3..1 = contagem regressiva
  bool destinyBond;
  bool endure;
  bool nightmare;
  bool curse;
  bool lastWasSpec;
};

static inline uint8_t bmcPackMiscFlags(const BmcMiscFlags& f) {
  return (uint8_t)((f.perishT & 7) |
                   ((f.destinyBond ? 1 : 0) << 3) |
                   ((f.endure ? 1 : 0) << 4) |
                   ((f.nightmare ? 1 : 0) << 5) |
                   ((f.curse ? 1 : 0) << 6) |
                   ((f.lastWasSpec ? 1 : 0) << 7));
}

static inline BmcMiscFlags bmcUnpackMiscFlags(uint8_t raw) {
  BmcMiscFlags f{};
  f.perishT = raw & 7;
  f.destinyBond = (raw >> 3) & 1;
  f.endure = (raw >> 4) & 1;
  f.nightmare = (raw >> 5) & 1;
  f.curse = (raw >> 6) & 1;
  f.lastWasSpec = (raw >> 7) & 1;
  return f;
}

static inline bool bmcStartPerishSong(uint8_t& miscRaw, uint16_t hp) {
  if (!hp) return false;
  BmcMiscFlags f = bmcUnpackMiscFlags(miscRaw);
  if (f.perishT > 0) return false;
  f.perishT = 3;
  miscRaw = bmcPackMiscFlags(f);
  return true;
}

// Tick de fim de turno de Perish Song: 3 -> 2 -> 1 -> 0 (desmaia). Retorna true se desmaiou.
static inline bool bmcTickPerishSong(uint8_t& miscRaw, uint16_t& hp) {
  if (!hp) return false;
  BmcMiscFlags f = bmcUnpackMiscFlags(miscRaw);
  if (f.perishT == 0) return false;
  --f.perishT;
  miscRaw = bmcPackMiscFlags(f);
  if (f.perishT == 0) {
    hp = 0;
    return true;
  }
  return false;
}

static inline void bmcSetDestinyBond(uint8_t& miscRaw, bool on) {
  BmcMiscFlags f = bmcUnpackMiscFlags(miscRaw);
  f.destinyBond = on;
  miscRaw = bmcPackMiscFlags(f);
}

// Se o defensor tinha Destiny Bond ativo e desmaiou pelo golpe do atacante, o atacante tambem desmaia.
static inline bool bmcResolveDestinyBond(uint8_t& defenderMiscRaw, uint16_t defenderHp, uint16_t& attackerHp) {
  BmcMiscFlags f = bmcUnpackMiscFlags(defenderMiscRaw);
  if (!f.destinyBond) return false;
  f.destinyBond = false;
  defenderMiscRaw = bmcPackMiscFlags(f);
  if (defenderHp == 0 && attackerHp > 0) {
    attackerHp = 0;
    return true;
  }
  return false;
}

static inline bool bmcUseCurse(uint16_t& userHp, uint16_t userMaxHp, uint8_t userType1, uint8_t userType2,
                               int8_t userStages[5], uint8_t& targetMiscRaw,
                               int8_t minStage = -6, int8_t maxStage = 6) {
  if (!userHp || !userMaxHp) return false;
  if (userType1 == BMC_TY_GHOST || userType2 == BMC_TY_GHOST) {
    BmcMiscFlags tf = bmcUnpackMiscFlags(targetMiscRaw);
    if (tf.curse) return false;
    uint16_t cost = userMaxHp / 2;
    if (cost == 0) cost = 1;
    userHp = cost >= userHp ? 0 : (uint16_t)(userHp - cost);
    tf.curse = true;
    targetMiscRaw = bmcPackMiscFlags(tf);
    return true;
  }
  userStages[0] = (int8_t)bmcClamp(userStages[0] + 1, minStage, maxStage);
  userStages[1] = (int8_t)bmcClamp(userStages[1] + 1, minStage, maxStage);
  userStages[4] = (int8_t)bmcClamp(userStages[4] - 1, minStage, maxStage);
  return true;
}

// ---------------------------------------------------------------------------
// 8. Confusao (2..5 turnos, 33% de auto-dano poder 40 fisico sem tipo)
// ---------------------------------------------------------------------------
static inline bool bmcApplyConfusion(uint8_t& confuseT, uint32_t& rng) {
  if (confuseT > 0) return false;
  confuseT = (uint8_t)(2 + (bmcRandom(rng) % 4));  // 2..5 turnos
  return true;
}

static inline uint16_t bmcConfusionSelfDamage(uint8_t lv, uint16_t atk, uint16_t def) {
  if (def == 0) def = 1;
  uint32_t base = ((2u * lv / 5u + 2u) * 40u * atk / def) / 50u + 2u;
  return base ? (uint16_t)base : (uint16_t)1;
}

struct BmcConfusionStep {
  bool cured;
  bool hitSelf;
  uint16_t selfDamage;
};

static inline BmcConfusionStep bmcStepConfusion(uint8_t& confuseT, uint16_t& hp, uint8_t lv,
                                                uint16_t atk, uint16_t def, uint32_t& rng) {
  BmcConfusionStep res{};
  if (confuseT == 0 || hp == 0) return res;
  --confuseT;
  if (confuseT == 0) {
    res.cured = true;
    return res;
  }
  if ((bmcRandom(rng) % 100) < 33) {
    res.hitSelf = true;
    uint16_t dmg = bmcConfusionSelfDamage(lv, atk, def);
    if (dmg > hp) dmg = hp;
    hp -= dmg;
    res.selfDamage = dmg;
  }
  return res;
}

// ---------------------------------------------------------------------------
// 9. Itens: Knock Off, Trick / Switcheroo, Thief / Covet
// ---------------------------------------------------------------------------
static inline uint16_t bmcKnockOffPower(uint16_t basePower, uint8_t targetHeld) {
  return targetHeld != 0 ? (uint16_t)(basePower * 3 / 2) : basePower;
}

static inline uint8_t bmcKnockOffRemove(uint8_t& targetHeld) {
  uint8_t removed = targetHeld;
  targetHeld = 0;
  return removed;
}

static inline bool bmcTrickSwap(uint8_t& heldA, uint8_t& heldB) {
  if (heldA == 0 && heldB == 0) return false;
  uint8_t tmp = heldA;
  heldA = heldB;
  heldB = tmp;
  return true;
}

static inline bool bmcThiefSteal(uint8_t& userHeld, uint8_t& targetHeld) {
  if (userHeld != 0 || targetHeld == 0) return false;
  userHeld = targetHeld;
  targetHeld = 0;
  return true;
}

// ---------------------------------------------------------------------------
// 10. Adaptacoes deterministicas 3v3 sem troca
// ---------------------------------------------------------------------------
static inline void bmcPhazeTarget(int8_t targetStages[5], uint16_t& targetChargeMove) {
  for (int i = 0; i < 5; ++i) {
    if (targetStages[i] > 0) targetStages[i] = 0;
  }
  targetChargeMove = 0xFFFF;  // BATTLE_MOVE_STD
}

static inline bool bmcBatonPass(const int8_t userStages[5], int8_t allyStages[5], uint16_t allyHp,
                                int8_t minStage = -6, int8_t maxStage = 6) {
  if (!allyHp) return false;
  for (int i = 0; i < 5; ++i) {
    if (userStages[i] > 0) {
      allyStages[i] = (int8_t)bmcClamp(allyStages[i] + userStages[i], minStage, maxStage);
    }
  }
  return true;
}
