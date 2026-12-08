#pragma once
#include <stddef.h>
#include <stdint.h>
#include "battle.h"
#include "battle_data.h"
#include "battle_moves.h"
#include "battle_replay.h"
#include "sport.h"

constexpr uint8_t  VFX_COUNT = 60;
constexpr uint8_t  VFX_NONE = 0xFF;
constexpr uint8_t  VFX_W = 32;
constexpr uint8_t  VFX_H = 32;
constexpr uint8_t  VFX_FRAMES = 4;
constexpr uint16_t VFX_HEAD_SIZE = 16;
constexpr uint16_t VFX_PAL_BYTES = 32;
constexpr uint16_t VFX_FRAME_BYTES = 512;
constexpr uint16_t VFX_REC_SIZE = 2080;
constexpr uint32_t VFX_FILE_SIZE = 124816;
constexpr uint16_t VFX_MIN_ACTION_MS = 500;
constexpr uint8_t  VFX_PHYS_BASE = 0;
constexpr uint8_t  VFX_SPEC_BASE = 18;

enum VfxId : uint8_t {
  VFX_HEAL = 36,
  VFX_BUFF = 37,
  VFX_DEBUFF = 38,
  VFX_SHIELD = 39,
  VFX_SPEED_FIELD = 40,
  VFX_ST_POISON = 41,
  VFX_ST_BURN = 42,
  VFX_ST_PARALYZE = 43,
  VFX_ST_SLEEP = 44,
  VFX_ST_FREEZE = 45,
  VFX_WEATHER = 46,
  VFX_TERRAIN = 47,
  VFX_SIG_FLAMETHROWER = 48,
  VFX_SIG_THUNDERBOLT = 49,
  VFX_SIG_HYDRO_PUMP = 50,
  VFX_SIG_ICE_BEAM = 51,
  VFX_SIG_SOLAR_BEAM = 52,
  VFX_SIG_RAZOR_LEAF = 53,
  VFX_SIG_EARTHQUAKE = 54,
  VFX_SIG_PSYCHIC = 55,
  VFX_SIG_HYPER_BEAM = 56,
  VFX_SIG_SHADOW_BALL = 57,
  VFX_SIG_ROCK_SLIDE = 58,
  VFX_SIG_DRAGON_METEOR = 59
};

enum VfxStyle : uint8_t {
  VFX_STYLE_IMPACT = 0,
  VFX_STYLE_PROJECTILE = 1,
  VFX_STYLE_AURA = 2
};

struct VfxSpec {
  uint8_t id;
  VfxStyle style;
};

static inline uint8_t vfxForEffect(uint8_t eff) {
  switch (eff) {
    case EFF_HEAL_PULSE:
    case EFF_LIFE_DEW:
    case EFF_RECOVER:
      return VFX_HEAL;
    case EFF_PROTECT:
    case EFF_BARRIER:
    case EFF_REDIRECT:
      return VFX_SHIELD;
    case EFF_TAILWIND:
    case EFF_TRICK_ROOM:
      return VFX_SPEED_FIELD;
    case EFF_POISON:
      return VFX_ST_POISON;
    case EFF_BURN:
      return VFX_ST_BURN;
    case EFF_PARALYZE:
      return VFX_ST_PARALYZE;
    case EFF_SLEEP:
      return VFX_ST_SLEEP;
    case EFF_FREEZE:
      return VFX_ST_FREEZE;
    case EFF_RAIN:
    case EFF_SUN:
    case EFF_SNOW:
      return VFX_WEATHER;
    case EFF_ELECTRIC_TERRAIN:
    case EFF_GRASSY_TERRAIN:
    case EFF_MISTY_TERRAIN:
    case EFF_PSYCHIC_TERRAIN:
      return VFX_TERRAIN;
    case EFF_TAUNT:
    case EFF_CHARM:
      return VFX_DEBUFF;
    default:
      return VFX_BUFF;
  }
}

static inline VfxSpec vfxForMove(BMoveId moveId, uint8_t fallbackType) {
  switch (moveId) {
    case 13:
    case 186:
      return { VFX_SIG_FLAMETHROWER, VFX_STYLE_PROJECTILE };
    case 28:
    case 180:
      return { VFX_SIG_THUNDERBOLT, VFX_STYLE_IMPACT };
    case 15:
    case 175:
      return { VFX_SIG_HYDRO_PUMP, VFX_STYLE_PROJECTILE };
    case 16:
    case 176:
      return { VFX_SIG_ICE_BEAM, VFX_STYLE_PROJECTILE };
    case 335:
      return { VFX_SIG_SOLAR_BEAM, VFX_STYLE_PROJECTILE };
    case 179:
      return { VFX_SIG_RAZOR_LEAF, VFX_STYLE_PROJECTILE };
    case 31:
      return { VFX_SIG_EARTHQUAKE, VFX_STYLE_IMPACT };
    case 34:
      return { VFX_SIG_PSYCHIC, VFX_STYLE_IMPACT };
    case 150:
      return { VFX_SIG_HYPER_BEAM, VFX_STYLE_PROJECTILE };
    case 63:
    case 94:
      return { VFX_SIG_SHADOW_BALL, VFX_STYLE_PROJECTILE };
    case 193:
      return { VFX_SIG_ROCK_SLIDE, VFX_STYLE_IMPACT };
    case 530:
    case 80:
      return { VFX_SIG_DRAGON_METEOR, VFX_STYLE_IMPACT };
    default:
      break;
  }

  if (moveId >= BMOVE_COUNT) {
    const uint8_t ty = fallbackType < TY_COUNT ? fallbackType : 0;
    return { (uint8_t)(VFX_PHYS_BASE + ty), VFX_STYLE_IMPACT };
  }

  const BMove &m = BMOVES[moveId];
  const uint8_t ty = m.type < TY_COUNT ? m.type : 0;
  if (m.cat == 0) return { (uint8_t)(VFX_PHYS_BASE + ty), VFX_STYLE_IMPACT };
  if (m.cat == 1) return { (uint8_t)(VFX_SPEC_BASE + ty), VFX_STYLE_PROJECTILE };
  return { vfxForEffect(m.eff), VFX_STYLE_AURA };
}

static inline VfxSpec vfxForAction(const BattleLog &log, uint16_t head, uint8_t actorType1) {
  if (head >= log.n) return { VFX_NONE, VFX_STYLE_IMPACT };

  const BattleEvent &ev = log.ev[head];
  const uint8_t actor = ev.actor & 15;
  if (actor >= 6) return { VFX_NONE, VFX_STYLE_IMPACT };

  switch (ev.type) {
    case BE_START:
    case BE_END:
    case BE_TIMER_END:
    case BE_RECHARGE:
    case BE_STATUS_SKIP:
    case BE_STATUS_END:
    case BE_STATUS_DMG:
      return { VFX_NONE, VFX_STYLE_IMPACT };
    default:
      break;
  }

  BMoveId moveId = BATTLE_MOVE_STD;
  const uint16_t end = replayActionEnd(log, head);
  for (uint16_t i = head; i < end; ++i) {
    if (log.ev[i].type == BE_MOVE) {
      moveId = (BMoveId)log.ev[i].value;
      break;
    }
  }

  switch (ev.type) {
    case BE_BLOCK:
      return { VFX_SHIELD, VFX_STYLE_AURA };
    case BE_HEAL:
      return { VFX_HEAL, VFX_STYLE_AURA };
    case BE_WEATHER:
      return { VFX_WEATHER, VFX_STYLE_AURA };
    case BE_TERRAIN:
      return { VFX_TERRAIN, VFX_STYLE_AURA };
    case BE_INTIMIDATE:
      return { VFX_DEBUFF, VFX_STYLE_AURA };
    case BE_STAGE:
      return { (uint8_t)((ev.value % 8 >= 2) ? VFX_BUFF : VFX_DEBUFF), VFX_STYLE_AURA };
    case BE_STATUS:
      if (ev.value >= BS_POISON && ev.value <= BS_FREEZE)
        return { (uint8_t)(VFX_ST_POISON + ev.value - BS_POISON), VFX_STYLE_AURA };
      return { VFX_NONE, VFX_STYLE_IMPACT };
    case BE_SUPPORT:
      return { vfxForEffect((uint8_t)ev.value), VFX_STYLE_AURA };
    default:
      if ((ev.type >= BE_ATTACK && ev.type < BE_HEAL) || ev.type == BE_MISS)
        return vfxForMove(moveId, actorType1);
      return { VFX_NONE, VFX_STYLE_IMPACT };
  }
}

static inline bool vfxPackValid(const uint8_t *buf, size_t len) {
  if (!buf || len != VFX_FILE_SIZE) return false;
  if (buf[0] != 'V' || buf[1] != 'F' || buf[2] != 'X' || buf[3] != '1') return false;
  const uint16_t count = (uint16_t)buf[4] | ((uint16_t)buf[5] << 8);
  if (count != VFX_COUNT) return false;
  return buf[6] == VFX_W && buf[7] == VFX_H && buf[8] == VFX_FRAMES && buf[9] == 4;
}

static inline bool vfxEvalPos(VfxStyle style, int ax, int ay, int tx, int ty,
                              uint32_t progress, uint32_t dur,
                              int &outX, int &outY, uint8_t &outFrame) {
  if (dur == 0 || progress >= dur) return false;

  if (style == VFX_STYLE_PROJECTILE) {
    const uint64_t flyDur = (uint64_t)dur * 7u;
    const uint64_t progScaled = (uint64_t)progress * 10u;
    if (progScaled < flyDur) {
      outX = ax + (int)(((int64_t)(tx - ax) * (int64_t)progScaled) / (int64_t)flyDur);
      outY = ay + (int)(((int64_t)(ty - ay) * (int64_t)progScaled) / (int64_t)flyDur);
      const uint64_t f = (progScaled * 3u) / flyDur;
      outFrame = (uint8_t)(f > 2u ? 2u : f);
    } else {
      outX = tx;
      outY = ty;
      outFrame = 3;
    }
    return true;
  }

  outX = tx;
  outY = ty;
  const uint64_t f = ((uint64_t)progress * 4u) / dur;
  outFrame = (uint8_t)(f > 3u ? 3u : f);
  return true;
}

static inline uint16_t vfxReplayActionMs(uint16_t actions, bool vfxLoaded) {
  const uint16_t base = replayActionMs(actions);
  return (vfxLoaded && base < VFX_MIN_ACTION_MS) ? VFX_MIN_ACTION_MS : base;
}
