#pragma once
// Fatia I.2b (docs/battle/FASE10-I-EFEITOS.md): logica pura e deterministica de dano
// variavel, fixo e condicional. Sem dependencias de battle.h ou tela: testavel no PC.
#include <stdint.h>
#include "battle_data.h"
#include "battle_status.h"
#include "battle_weight.h"
#include "sport.h"

// Valores equivalentes a BW_* e BT_* de battle_wx.h (sem puxar weather.h / ArduinoJson.h).
enum : uint8_t { BMV_WX_NONE = 0, BMV_WX_RAIN, BMV_WX_SUN, BMV_WX_SNOW, BMV_WX_STORM, BMV_WX_COUNT };
enum : uint8_t { BMV_TERRAIN_NONE = 0, BMV_TERRAIN_ELECTRIC, BMV_TERRAIN_GRASSY, BMV_TERRAIN_MISTY, BMV_TERRAIN_PSYCHIC, BMV_TERRAIN_COUNT };

// Sub-efeitos de dano variavel, fixo e condicional (BMV_*).
enum BmvKind : uint8_t {
  BMV_NONE = 0,
  // OHKO (4 golpes: guillotine, horn-drill, fissure, sheer-cold)
  BMV_OHKO,
  // Dano fixo / nivel (5 golpes: seismic-toss, night-shade, sonic-boom, dragon-rage, psywave)
  BMV_FIXED_LEVEL,
  BMV_FIXED_20,
  BMV_FIXED_40,
  BMV_PSYWAVE,
  // Fracao de HP / Endeavor / Final Gambit (6 golpes)
  BMV_HALF_HP,
  BMV_THREE_QUARTER_HP,
  BMV_ENDEAVOR,
  BMV_FINAL_GAMBIT,
  // HP restante (8 golpes)
  BMV_FLAIL,
  BMV_ERUPTION,
  BMV_CRUSH_GRIP,
  // Peso e velocidade (6 golpes)
  BMV_WEIGHT_TARGET,
  BMV_WEIGHT_RATIO,
  BMV_GYRO_BALL,
  BMV_ELECTRO_BALL,
  // Contra-ataque (Counter, Mirror Coat, Metal Burst)
  BMV_COUNTER,
  BMV_MIRROR_COAT,
  BMV_METAL_BURST,
  // Falso golpe (False Swipe, Hold Back: deixa >= 1 HP)
  BMV_FALSE_SWIPE,
  // Defesa fisica em especial / Def do atacante
  BMV_PSYSHOCK,
  BMV_BODY_PRESS,
  // Condicional por status / HP
  BMV_FACADE,
  BMV_HEX,
  BMV_VENOSHOCK,
  BMV_BRINE,
  BMV_SMELLING_SALTS,
  BMV_WAKE_UP_SLAP,
  BMV_DREAM_EATER,
  BMV_SNORE,
  // Estagios / ignora estagios
  BMV_STORED_POWER,
  BMV_PUNISHMENT,
  BMV_IGNORE_DEF_STAGE,
  // Clima / terreno
  BMV_WEATHER_BALL,
  BMV_TERRAIN_PULSE,
  BMV_RISING_VOLTAGE,
  BMV_EXPANDING_FORCE,
  BMV_PSYBLADE,
  BMV_HYDRO_STEAM,
  // Item
  BMV_ACROBATICS,
  BMV_COUNT
};

// Peso em hectogramas para uma especie (1..DEX_COUNT); 0 se invalido.
static inline uint16_t bmvWeightHg(int16_t dex) {
  return (dex >= 1 && dex <= DEX_COUNT) ? BATTLE_WEIGHT_HG[dex] : 0;
}

// ---- Peso: Grass Knot / Low Kick e Heavy Slam / Heat Crash ----
static inline int bmvPowerWeightTarget(uint16_t targetWeightHg) {
  if (targetWeightHg < 100) return 20;
  if (targetWeightHg < 250) return 40;
  if (targetWeightHg < 500) return 60;
  if (targetWeightHg < 1000) return 80;
  if (targetWeightHg < 2000) return 100;
  return 120;
}

static inline int bmvPowerWeightRatio(uint16_t atkWeightHg, uint16_t defWeightHg) {
  if (defWeightHg == 0) return 40;
  if ((uint32_t)atkWeightHg >= (uint32_t)defWeightHg * 5) return 120;
  if ((uint32_t)atkWeightHg >= (uint32_t)defWeightHg * 4) return 100;
  if ((uint32_t)atkWeightHg >= (uint32_t)defWeightHg * 3) return 80;
  if ((uint32_t)atkWeightHg >= (uint32_t)defWeightHg * 2) return 60;
  return 40;
}

// ---- HP restante: Flail / Reversal, Eruption / Water Spout, Crush Grip ----
static inline int bmvPowerFlail(uint16_t hp, uint16_t maxHp) {
  if (maxHp == 0) return 20;
  const uint32_t p = (uint32_t)48 * hp / maxHp;
  if (p <= 1) return 200;
  if (p <= 4) return 150;
  if (p <= 9) return 100;
  if (p <= 16) return 80;
  if (p <= 32) return 40;
  return 20;
}

static inline int bmvPowerEruption(uint16_t hp, uint16_t maxHp) {
  if (maxHp == 0 || hp == 0) return 1;
  const int p = (int)((uint32_t)150 * hp / maxHp);
  return p < 1 ? 1 : p;
}

static inline int bmvPowerCrushGrip(uint16_t defHp, uint16_t defMaxHp) {
  if (defMaxHp == 0 || defHp == 0) return 1;
  const int p = (int)((uint32_t)120 * defHp / defMaxHp);
  return p < 1 ? 1 : p;
}

// ---- Velocidade: Gyro Ball e Electro Ball ----
static inline int bmvPowerGyroBall(uint16_t atkSpe, uint16_t defSpe) {
  if (atkSpe == 0) return 150;
  int p = (int)((uint32_t)25 * defSpe / atkSpe);
  if (p < 1) p = 1;
  if (p > 150) p = 150;
  return p;
}

static inline int bmvPowerElectroBall(uint16_t atkSpe, uint16_t defSpe) {
  if (defSpe == 0) return 150;
  if ((uint32_t)atkSpe >= (uint32_t)defSpe * 4) return 150;
  if ((uint32_t)atkSpe >= (uint32_t)defSpe * 3) return 120;
  if ((uint32_t)atkSpe >= (uint32_t)defSpe * 2) return 80;
  if (atkSpe >= defSpe) return 60;
  return 40;
}

// ---- Condicional por status / HP: Facade, Hex, Venoshock, Brine, etc. ----
// Retorna 0 se o golpe falha por pre-requisito de status (Dream Eater / Snore).
static inline int bmvPowerStatus(uint8_t kind, uint8_t basePower, uint8_t atkStatus,
                                 uint8_t defStatus, uint16_t defHp, uint16_t defMaxHp) {
  switch (kind) {
    case BMV_FACADE:
      return (atkStatus == BS_POISON || atkStatus == BS_BURN || atkStatus == BS_PARALYSIS)
                 ? basePower * 2
                 : basePower;
    case BMV_HEX:
      return defStatus != BS_NONE ? basePower * 2 : basePower;
    case BMV_VENOSHOCK:
      return defStatus == BS_POISON ? basePower * 2 : basePower;
    case BMV_BRINE:
      return (defMaxHp > 0 && (uint32_t)defHp * 2 <= defMaxHp) ? basePower * 2 : basePower;
    case BMV_SMELLING_SALTS:
      return defStatus == BS_PARALYSIS ? basePower * 2 : basePower;
    case BMV_WAKE_UP_SLAP:
      return defStatus == BS_SLEEP ? basePower * 2 : basePower;
    case BMV_DREAM_EATER:
      return defStatus == BS_SLEEP ? basePower : 0;
    case BMV_SNORE:
      return atkStatus == BS_SLEEP ? basePower : 0;
    default:
      return basePower;
  }
}

// ---- Clima / Terreno: Weather Ball, Terrain Pulse, Rising Voltage, Expanding Force, Psyblade, Hydro Steam ----
static inline uint8_t bmvWeatherBallType(uint8_t wx) {
  switch (wx) {
    case BMV_WX_RAIN: return TY_WATER;
    case BMV_WX_SUN: return TY_FIRE;
    case BMV_WX_SNOW: return TY_ICE;
    case BMV_WX_STORM: return TY_ELECTRIC;
    default: return TY_NORMAL;
  }
}

static inline int bmvWeatherBallPower(uint8_t wx) {
  return (wx != BMV_WX_NONE && wx < BMV_WX_COUNT) ? 100 : 50;
}

static inline uint8_t bmvTerrainPulseType(uint8_t terrain) {
  switch (terrain) {
    case BMV_TERRAIN_ELECTRIC: return TY_ELECTRIC;
    case BMV_TERRAIN_GRASSY: return TY_GRASS;
    case BMV_TERRAIN_MISTY: return TY_FAIRY;
    case BMV_TERRAIN_PSYCHIC: return TY_PSYCHIC;
    default: return TY_NORMAL;
  }
}

static inline int bmvTerrainPulsePower(uint8_t terrain) {
  return (terrain != BMV_TERRAIN_NONE && terrain < BMV_TERRAIN_COUNT) ? 100 : 50;
}

static inline int bmvPowerRisingVoltage(uint8_t terrain, uint8_t basePower) {
  return terrain == BMV_TERRAIN_ELECTRIC ? basePower * 2 : basePower;
}

static inline int bmvPowerExpandingForce(uint8_t terrain, uint8_t basePower) {
  return terrain == BMV_TERRAIN_PSYCHIC ? (basePower * 3) / 2 : basePower;
}

static inline int bmvPowerPsyblade(uint8_t terrain, uint8_t basePower) {
  return terrain == BMV_TERRAIN_ELECTRIC ? (basePower * 3) / 2 : basePower;
}

static inline int bmvPowerHydroSteam(uint8_t wx, uint8_t basePower) {
  return wx == BMV_WX_SUN ? (basePower * 3) / 2 : basePower;
}

// ---- Estagios e item ----
static inline int bmvPowerStoredPower(const int8_t atkStages[5], uint8_t basePower) {
  int boosts = 0;
  for (int i = 0; i < 5; ++i) {
    if (atkStages[i] > 0) boosts += atkStages[i];
  }
  return basePower + 20 * boosts;
}

static inline int bmvPowerPunishment(const int8_t defStages[5]) {
  int boosts = 0;
  for (int i = 0; i < 5; ++i) {
    if (defStages[i] > 0) boosts += defStages[i];
  }
  const int p = 60 + 20 * boosts;
  return p > 200 ? 200 : p;
}

static inline int bmvPowerAcrobatics(uint8_t held, uint8_t basePower) {
  return held == 0 ? basePower * 2 : basePower;
}

// ---- Dano fixo: Seismic Toss, Night Shade, Sonic Boom, Dragon Rage, Psywave ----
// Respeita imunidade de tipo (effectiveness == 0 -> 0).
static inline int bmvFixedDamage(uint8_t kind, uint8_t atkLv, int effectiveness, uint32_t rngVal) {
  if (effectiveness == 0) return 0;
  switch (kind) {
    case BMV_FIXED_LEVEL: return atkLv;
    case BMV_FIXED_20: return 20;
    case BMV_FIXED_40: return 40;
    case BMV_PSYWAVE: {
      const int d = (int)((uint32_t)atkLv * (50 + (rngVal % 101)) / 100);
      return d < 1 ? 1 : d;
    }
    default: return 0;
  }
}

// ---- Fracao de HP / Endeavor / Final Gambit ----
static inline int bmvFractionDamage(uint8_t kind, uint16_t atkHp, uint16_t defHp, int effectiveness) {
  if (effectiveness == 0 || defHp == 0) return 0;
  switch (kind) {
    case BMV_HALF_HP: {
      const int d = defHp / 2;
      return d < 1 ? 1 : d;
    }
    case BMV_THREE_QUARTER_HP: {
      const int d = (int)((uint32_t)defHp * 3 / 4);
      return d < 1 ? 1 : d;
    }
    case BMV_ENDEAVOR:
      return defHp > atkHp ? (int)(defHp - atkHp) : 0;
    case BMV_FINAL_GAMBIT:
      return (int)atkHp;
    default:
      return 0;
  }
}

// ---- Contra-ataque: Counter, Mirror Coat, Metal Burst ----
static inline int bmvCounterDamage(uint8_t kind, uint16_t lastDmg, bool lastWasSpec, int effectiveness) {
  if (lastDmg == 0 || effectiveness == 0) return 0;
  switch (kind) {
    case BMV_COUNTER:
      return !lastWasSpec ? (int)lastDmg * 2 : 0;
    case BMV_MIRROR_COAT:
      return lastWasSpec ? (int)lastDmg * 2 : 0;
    case BMV_METAL_BURST: {
      const int d = (int)((uint32_t)lastDmg * 3 / 2);
      return d < 1 ? 1 : d;
    }
    default:
      return 0;
  }
}

// ---- False Swipe / Hold Back: garante >= 1 HP ao alvo vivo ----
static inline int bmvClampFalseSwipe(int damage, uint16_t defHp) {
  if (defHp == 0) return 0;
  if (damage >= (int)defHp) return (int)defHp - 1;
  return damage;
}

// ---- OHKO: precisao 30 + (a.lv - d.lv); 0 se a.lv < d.lv, imune ou Sturdy ----
static inline int bmvOhkoAcc(uint8_t atkLv, uint8_t defLv, uint8_t defPassive, int effectiveness) {
  if (effectiveness == 0 || atkLv < defLv || defPassive == EFF_STURDY) return 0;
  const int acc = 30 + (int)atkLv - (int)defLv;
  return acc > 100 ? 100 : acc;
}
