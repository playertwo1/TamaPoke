#pragma once
// Fatia I.2c (docs/battle/FASE10-I-EFEITOS.md): logica pura e deterministica para
// auto-KO, golpes de 2 turnos/carga, aprisionamento e multigolpes especiais (33 golpes + variantes).
// Modulo independente para acoplamento futuro em battle.h / battle_moves.h.
#include <stdint.h>

// Valores espelhados de battle_wx.h (BW_* e BT_*) para manter este modulo 100% independente
enum : uint8_t {
  BMT_WX_NONE = 0, BMT_WX_RAIN, BMT_WX_SUN, BMT_WX_SNOW, BMT_WX_STORM
};
enum : uint8_t {
  BMT_TERRAIN_NONE = 0, BMT_TERRAIN_ELECTRIC, BMT_TERRAIN_GRASSY, BMT_TERRAIN_MISTY, BMT_TERRAIN_PSYCHIC
};

// Sub-efeitos da Fatia I.2c
enum BmtEffect : uint8_t {
  BMT_NONE = 0,
  // Auto-KO (3 golpes)
  BMT_AUTOKO,            // Self-Destruct, Explosion
  BMT_AUTOKO_MISTY,      // Misty Explosion (+50% poder em BT_MISTY)
  // Dois turnos / carga (17 golpes + Future Sight/Doom Desire)
  BMT_CHARGE_BASIC,      // Razor Wind, Sky Attack, Freeze Shock, Ice Burn
  BMT_CHARGE_FLY,        // Fly, Bounce, Sky Drop (semi-invuln: BMT_INV_AIR)
  BMT_CHARGE_DIG,        // Dig (semi-invuln: BMT_INV_GROUND)
  BMT_CHARGE_DIVE,       // Dive (semi-invuln: BMT_INV_WATER)
  BMT_CHARGE_SHADOW,     // Phantom Force, Shadow Force (semi-invuln: BMT_INV_SHADOW)
  BMT_CHARGE_SOLAR,      // Solar Beam, Solar Blade (instantaneo em BW_SUN; 0.5x em chuva/neve/areia)
  BMT_CHARGE_SKULL_BASH, // Skull Bash (+1 Def na carga)
  BMT_CHARGE_METEOR,     // Meteor Beam (+1 SpA na carga)
  BMT_CHARGE_ELECTRO,    // Electro Shot (+1 SpA na carga; instantaneo em BW_RAIN)
  BMT_CHARGE_GEOMANCY,   // Geomancy (+2 SpA/SpD/Spe na resolucao; sem dano)
  BMT_FUTURE_SIGHT,      // Future Sight, Doom Desire (atrasado em 2 turnos)
  // Aprisionamento (10 golpes)
  BMT_TRAP,              // Wrap, Bind, Fire Spin, Whirlpool, Clamp, Sand Tomb, Magma Storm, Infestation, Snap Trap, Thunder Cage
  // Multigolpes especiais (4 golpes)
  BMT_TRIPLE_KICK,       // Triple Kick: 10/20/30 com precisao por acerto
  BMT_TRIPLE_AXEL,       // Triple Axel: 20/40/60 com precisao por acerto
  BMT_SURGING_STRIKES,   // Surging Strikes: 3 acertos com critico garantido
  BMT_POPULATION_BOMB    // Population Bomb: ate 10 acertos com precisao por acerto
};

// Estados de semi-invulnerabilidade durante o turno de carga
enum BmtInvuln : uint8_t {
  BMT_INV_NONE = 0,
  BMT_INV_AIR,
  BMT_INV_GROUND,
  BMT_INV_WATER,
  BMT_INV_SHADOW
};

struct BmtStageDelta {
  int8_t atk, def, spa, spd, spe;
};

struct BmtChargeState {
  uint16_t move;   // 0xFFFF = nenhum
  uint8_t  bmt;    // BmtEffect
  uint8_t  invuln; // BmtInvuln
};

struct BmtFutureSlot {
  uint8_t  turns;   // 0 = inativo; comeca em 2
  uint8_t  srcSlot; // slot + 1 do lancador (0 = nenhum)
  uint16_t move;    // 0xFFFF = nenhum
};

struct BmtMultiHitResult {
  uint8_t  hits;
  uint16_t hitPowers[10];
  bool     crits[10];
};

// Xorshift32 identico ao battleRandom() de battle.h
static inline uint32_t bmtRand(uint32_t& rng) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return rng;
}

static inline int8_t bmtClampStage(int val) {
  return val < -2 ? int8_t(-2) : (val > 2 ? int8_t(2) : int8_t(val));
}

static inline void bmtApplyStageDelta(int8_t stage[5], const BmtStageDelta& d) {
  const int8_t delta[5] = { d.atk, d.def, d.spa, d.spd, d.spe };
  for (int i = 0; i < 5; ++i) {
    if (delta[i]) stage[i] = bmtClampStage(stage[i] + delta[i]);
  }
}

// ============================================================================
// 1. Auto-KO (Self-Destruct, Explosion, Misty Explosion)
// ============================================================================

static inline bool bmtIsAutoKo(uint8_t bmt) {
  return bmt == BMT_AUTOKO || bmt == BMT_AUTOKO_MISTY;
}

// Misty Explosion recebe 1,5x de poder base em Misty Terrain (BMT_TERRAIN_MISTY).
static inline uint16_t bmtAutoKoPower(uint8_t bmt, uint16_t basePower, uint8_t terrain) {
  if (bmt == BMT_AUTOKO_MISTY && terrain == BMT_TERRAIN_MISTY) {
    return uint16_t((uint32_t(basePower) * 3u) / 2u);
  }
  return basePower;
}

// Zera o HP do usuario apos o golpe (mesmo se errar, exceto quando bloqueado por Protect).
// Retorna true se o usuario caiu por auto-KO.
static inline bool bmtAutoKoSelfSacrifice(uint16_t& userHp, bool blockedByProtect) {
  if (blockedByProtect || userHp == 0) return false;
  userHp = 0;
  return true;
}

// Regra de empate em auto-KO: lado 0 perde se ambos os lados caem no mesmo golpe.
// Retorna 0 (vitoria lado 0), 1 (vitoria lado 1) ou 2 (BATTLE_ONGOING).
static inline uint8_t bmtAutoKoBothFaintedWinner(uint16_t side0Alive, uint16_t side1Alive) {
  if (side0Alive == 0 && side1Alive == 0) return 1;
  if (side0Alive == 0) return 1;
  if (side1Alive == 0) return 0;
  return 2;
}

// ============================================================================
// 2. Dois turnos / carga e ataques futuros
// ============================================================================

static inline bool bmtIsChargeMove(uint8_t bmt) {
  return bmt >= BMT_CHARGE_BASIC && bmt <= BMT_CHARGE_GEOMANCY;
}

static inline uint8_t bmtInvulnOf(uint8_t bmt) {
  switch (bmt) {
    case BMT_CHARGE_FLY:    return BMT_INV_AIR;
    case BMT_CHARGE_DIG:    return BMT_INV_GROUND;
    case BMT_CHARGE_DIVE:   return BMT_INV_WATER;
    case BMT_CHARGE_SHADOW: return BMT_INV_SHADOW;
    default:                return BMT_INV_NONE;
  }
}

static inline bool bmtCanHitInvuln(uint8_t invuln, bool bypassesInvuln) {
  return invuln == BMT_INV_NONE || bypassesInvuln;
}

static inline bool bmtIsInstantCharge(uint8_t bmt, uint8_t wx) {
  if (bmt == BMT_CHARGE_SOLAR)   return wx == BMT_WX_SUN;
  if (bmt == BMT_CHARGE_ELECTRO) return wx == BMT_WX_RAIN;
  return false;
}

// Solar Beam / Solar Blade tem metade da forca sob chuva, neve ou tempestade/areia.
static inline uint16_t bmtChargeWeatherPower(uint8_t bmt, uint16_t basePower, uint8_t wx) {
  if (bmt == BMT_CHARGE_SOLAR && (wx == BMT_WX_RAIN || wx == BMT_WX_SNOW || wx == BMT_WX_STORM)) {
    return uint16_t(basePower / 2u);
  }
  return basePower;
}

static inline BmtStageDelta bmtChargeStartBonus(uint8_t bmt) {
  switch (bmt) {
    case BMT_CHARGE_SKULL_BASH: return { 0, 1, 0, 0, 0 };
    case BMT_CHARGE_METEOR:     return { 0, 0, 1, 0, 0 };
    case BMT_CHARGE_ELECTRO:    return { 0, 0, 1, 0, 0 };
    default:                    return { 0, 0, 0, 0, 0 };
  }
}

static inline BmtStageDelta bmtChargeResolveBonus(uint8_t bmt) {
  if (bmt == BMT_CHARGE_GEOMANCY) return { 0, 0, 2, 2, 2 };
  return { 0, 0, 0, 0, 0 };
}

// Inicia um golpe de 2 turnos. Retorna true se dispara imediatamente no turno 1
// (ex.: Solar Beam no Sol, Electro Shot na Chuva); false se entrou em carga.
static inline bool bmtStartCharge(BmtChargeState& cs, uint16_t move, uint8_t bmt,
                                  uint8_t wx, int8_t stage[5]) {
  bmtApplyStageDelta(stage, bmtChargeStartBonus(bmt));
  if (bmtIsInstantCharge(bmt, wx)) {
    cs.move = 0xFFFFu;
    cs.bmt = BMT_NONE;
    cs.invuln = BMT_INV_NONE;
    return true;
  }
  cs.move = move;
  cs.bmt = bmt;
  cs.invuln = bmtInvulnOf(bmt);
  return false;
}

// Resolve o golpe em carga no turno 2, aplicando bonus de resolucao e limpando o estado.
// Retorna o ID do golpe resolvido ou 0xFFFF se nao havia carga ativa.
static inline uint16_t bmtResolveCharge(BmtChargeState& cs, int8_t stage[5]) {
  if (cs.move == 0xFFFFu || cs.bmt == BMT_NONE) return 0xFFFFu;
  const uint16_t resolved = cs.move;
  bmtApplyStageDelta(stage, bmtChargeResolveBonus(cs.bmt));
  cs.move = 0xFFFFu;
  cs.bmt = BMT_NONE;
  cs.invuln = BMT_INV_NONE;
  return resolved;
}

// Future Sight / Doom Desire: agenda impacto para daqui a 2 turnos.
// Falha (retorna false) se ja existir um ataque futuro pendente nesse lado.
static inline bool bmtFutureStart(BmtFutureSlot& fs, uint8_t casterSlot, uint16_t move) {
  if (fs.turns > 0) return false;
  fs.turns = 2;
  fs.srcSlot = uint8_t(casterSlot + 1u);
  fs.move = move;
  return true;
}

// Avanca 1 turno do ataque futuro. Retorna true quando atinge o alvo (turns chega a 0).
static inline bool bmtFutureTick(BmtFutureSlot& fs, uint16_t& outMove, uint8_t& outCasterSlot) {
  if (fs.turns == 0) return false;
  --fs.turns;
  if (fs.turns > 0) return false;
  outMove = fs.move;
  outCasterSlot = fs.srcSlot > 0 ? uint8_t(fs.srcSlot - 1u) : uint8_t(0);
  fs.srcSlot = 0;
  fs.move = 0xFFFFu;
  return true;
}

// ============================================================================
// 3. Aprisionamento (Wrap, Bind, Fire Spin, Whirlpool, Clamp, Sand Tomb, etc.)
// ============================================================================

static inline uint8_t bmtTrapDuration(uint32_t& rng) {
  return uint8_t(4u + (bmtRand(rng) & 1u)); // 4 ou 5 turnos deterministicos
}

static inline uint8_t bmtTrapPack(uint8_t turns, uint8_t actorSlot) {
  return uint8_t((turns & 0x0Fu) | (((actorSlot + 1u) & 0x0Fu) << 4));
}

static inline uint8_t bmtTrapTurns(uint8_t packed) {
  return uint8_t(packed & 0x0Fu);
}

static inline uint8_t bmtTrapBy(uint8_t packed) {
  return uint8_t((packed >> 4) & 0x0Fu);
}

// Aplica aprisionamento de 4-5 turnos se o alvo ainda nao estiver preso.
static inline bool bmtTrapApply(uint8_t& trapPacked, uint8_t actorSlot, uint32_t& rng) {
  if (bmtTrapTurns(trapPacked) > 0) return false;
  trapPacked = bmtTrapPack(bmtTrapDuration(rng), actorSlot);
  return true;
}

static inline uint16_t bmtTrapDamage(uint16_t maxHp) {
  const uint16_t d = uint16_t(maxHp / 8u);
  return d > 0 ? d : uint16_t(1u);
}

// Executa o tick de fim de turno do aprisionamento e retorna o dano causado.
static inline uint16_t bmtTrapTick(uint8_t& trapPacked, uint16_t& targetHp,
                                   uint16_t targetMaxHp, bool trapperAlive) {
  const uint8_t turns = bmtTrapTurns(trapPacked);
  if (turns == 0 || targetHp == 0) return 0;
  if (!trapperAlive) {
    trapPacked = 0;
    return 0;
  }
  uint16_t dmg = bmtTrapDamage(targetMaxHp);
  if (dmg > targetHp) dmg = targetHp;
  targetHp = uint16_t(targetHp - dmg);
  const uint8_t rem = uint8_t(turns - 1u);
  if (rem == 0 || targetHp == 0) {
    trapPacked = 0;
  } else {
    trapPacked = uint8_t((trapPacked & 0xF0u) | rem);
  }
  return dmg;
}

// ============================================================================
// 4. Multigolpes especiais (Triple Kick, Triple Axel, Surging Strikes, Population Bomb)
// ============================================================================

static inline uint8_t bmtMultiMaxHits(uint8_t bmt) {
  switch (bmt) {
    case BMT_TRIPLE_KICK:
    case BMT_TRIPLE_AXEL:
    case BMT_SURGING_STRIKES: return 3;
    case BMT_POPULATION_BOMB: return 10;
    default:                  return 1;
  }
}

static inline bool bmtMultiPerHitAccCheck(uint8_t bmt) {
  return bmt == BMT_TRIPLE_KICK || bmt == BMT_TRIPLE_AXEL || bmt == BMT_POPULATION_BOMB;
}

static inline bool bmtMultiAlwaysCrit(uint8_t bmt) {
  return bmt == BMT_SURGING_STRIKES;
}

static inline uint16_t bmtMultiHitPower(uint8_t bmt, uint16_t basePower, uint8_t hitIndex) {
  if (bmt == BMT_TRIPLE_KICK) {
    const uint16_t unit = basePower > 0 ? basePower : uint16_t(10u);
    return uint16_t(unit * uint16_t(hitIndex + 1u));
  }
  if (bmt == BMT_TRIPLE_AXEL) {
    const uint16_t unit = basePower > 0 ? basePower : uint16_t(20u);
    return uint16_t(unit * uint16_t(hitIndex + 1u));
  }
  return basePower;
}

static inline BmtMultiHitResult bmtRollMultiHits(uint8_t bmt, uint16_t basePower,
                                                 uint8_t acc, uint32_t& rng) {
  BmtMultiHitResult res = {};
  const uint8_t maxHits = bmtMultiMaxHits(bmt);
  if (bmtMultiPerHitAccCheck(bmt)) {
    for (uint8_t i = 0; i < maxHits; ++i) {
      if (acc > 0 && acc < 100 && (bmtRand(rng) % 100u) >= acc) break;
      res.hitPowers[res.hits] = bmtMultiHitPower(bmt, basePower, i);
      res.crits[res.hits] = false;
      ++res.hits;
    }
    return res;
  }
  if (acc > 0 && acc < 100 && (bmtRand(rng) % 100u) >= acc) {
    return res;
  }
  const bool crit = bmtMultiAlwaysCrit(bmt);
  for (uint8_t i = 0; i < maxHits; ++i) {
    res.hitPowers[i] = bmtMultiHitPower(bmt, basePower, i);
    res.crits[i] = crit;
  }
  res.hits = maxHits;
  return res;
}
