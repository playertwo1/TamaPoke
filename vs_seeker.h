#pragma once
// Fase 11-B (F11-B-REVANCHE-PASSOS.md): logica pura do Buscador (Vs. Seeker).
// Sem dependencia de Arduino, Pet ou tela: testado por TDD em test/test_vs_seeker.cpp.

#include "regions.h"
#include "gym.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

constexpr uint8_t  VS_VER            = 1;
constexpr uint16_t VS_STEPS_NEEDED   = 500;
constexpr uint8_t  VS_MAX_LEVEL      = 5;
constexpr uint8_t  VS_DAILY_PTS_CAP  = 10;
constexpr uint8_t  VS_DAILY_XP_CAP   = 3;
constexpr uint8_t  VS_GYMS_TOTAL     = REGION_COUNT * GYMS_PER_REGION;       // 72
constexpr size_t   VS_GYM_WIN_BYTES  = (VS_GYMS_TOTAL + 1) / 2;              // 36
constexpr size_t   VS_ROUTE_WIN_BYTES = (REGION_COUNT + 1) / 2;              // 5
constexpr char     VS_NVS_NS[]       = "tpidle";
constexpr char     VS_NVS_KEY[]      = "vs";

constexpr uint8_t VS_ROUTE_LV_DELTA[VS_MAX_LEVEL] = {0, 2, 4, 6, 8};
constexpr uint8_t VS_ROUTE_GENES[VS_MAX_LEVEL]    = {100, 104, 108, 112, 116};
constexpr uint8_t VS_GYM_LV_DELTA[VS_MAX_LEVEL]   = {1, 3, 5, 7, 9};

struct VsState {
  uint8_t  ver;
  uint8_t  charge;
  uint8_t  ptsToday;
  uint8_t  xpFightsToday;
  uint16_t steps;
  uint16_t routeBeatMask;
  uint32_t day;
  uint8_t  gymWins[VS_GYM_WIN_BYTES];
  uint8_t  routeWins[VS_ROUTE_WIN_BYTES];
  uint8_t  pad[3];
};
static_assert(sizeof(VsState) == 56, "VsState deve ter exatos 56 bytes");

static inline uint8_t vsClampTier(uint8_t tier) {
  if (tier < 1) return 1;
  if (tier > VS_MAX_LEVEL) return VS_MAX_LEVEL;
  return tier;
}

static inline uint8_t vsGetNibble(const uint8_t* arr, size_t idx) {
  const uint8_t b = arr[idx >> 1];
  return (idx & 1u) ? (uint8_t)(b >> 4) : (uint8_t)(b & 0x0Fu);
}

static inline void vsSetNibble(uint8_t* arr, size_t idx, uint8_t val) {
  const size_t byteIdx = idx >> 1;
  const uint8_t v = (uint8_t)(val & 0x0Fu);
  if (idx & 1u) {
    arr[byteIdx] = (uint8_t)((arr[byteIdx] & 0x0Fu) | (v << 4));
  } else {
    arr[byteIdx] = (uint8_t)((arr[byteIdx] & 0xF0u) | v);
  }
}

static inline void vsDefaults(VsState& st) {
  memset(&st, 0, sizeof(st));
  st.ver = VS_VER;
}

static inline bool vsValid(const VsState& st) {
  if (st.ver != VS_VER) return false;
  if (st.charge > 1) return false;
  if (st.charge == 1 && st.steps != VS_STEPS_NEEDED) return false;
  if (st.charge == 0 && st.steps >= VS_STEPS_NEEDED) return false;
  if (st.ptsToday > VS_DAILY_PTS_CAP) return false;
  if (st.xpFightsToday > VS_DAILY_XP_CAP) return false;
  if ((st.routeBeatMask & (uint16_t)(~((1u << REGION_COUNT) - 1u))) != 0) return false;
  if (st.pad[0] != 0 || st.pad[1] != 0 || st.pad[2] != 0) return false;

  for (size_t i = 0; i < VS_GYMS_TOTAL; ++i) {
    if (vsGetNibble(st.gymWins, i) > VS_MAX_LEVEL) return false;
  }
  if ((VS_GYMS_TOTAL & 1u) != 0 && (st.gymWins[VS_GYM_WIN_BYTES - 1] >> 4) != 0) return false;

  for (size_t r = 0; r < REGION_COUNT; ++r) {
    if (vsGetNibble(st.routeWins, r) > VS_MAX_LEVEL) return false;
  }
  if ((REGION_COUNT & 1u) != 0 && (st.routeWins[VS_ROUTE_WIN_BYTES - 1] >> 4) != 0) return false;

  return true;
}

static inline bool vsLoadBlob(VsState& out, const void* buf, size_t len, bool* migrated = nullptr) {
  if (!buf || len != sizeof(VsState)) {
    vsDefaults(out);
    if (migrated) *migrated = true;
    return false;
  }
  memcpy(&out, buf, sizeof(VsState));
  if (!vsValid(out)) {
    vsDefaults(out);
    if (migrated) *migrated = true;
    return false;
  }
  if (migrated) *migrated = false;
  return true;
}

static inline size_t vsSaveBlob(const VsState& in, void* buf, size_t cap) {
  if (!buf || cap < sizeof(VsState)) return 0;
  memcpy(buf, &in, sizeof(VsState));
  return sizeof(VsState);
}

static inline void vsRollDay(VsState& st, uint32_t nowEpoch) {
  if (nowEpoch == 0) return;
  const uint32_t d = nowEpoch / 86400u;
  if (d != st.day) {
    st.day = d;
    st.ptsToday = 0;
    st.xpFightsToday = 0;
  }
}

static inline bool vsReady(const VsState& st) {
  return st.charge >= 1;
}

static inline uint16_t vsStepsLeft(const VsState& st) {
  if (vsReady(st) || st.steps >= VS_STEPS_NEEDED) return 0;
  return (uint16_t)(VS_STEPS_NEEDED - st.steps);
}

static inline bool vsAddSteps(VsState& st, uint32_t delta) {
  if (vsReady(st) || delta == 0) return false;
  const uint16_t rem = vsStepsLeft(st);
  if (delta >= (uint32_t)rem) {
    st.steps = VS_STEPS_NEEDED;
    st.charge = 1;
    return true;
  }
  st.steps = (uint16_t)(st.steps + (uint16_t)delta);
  return false;
}

static inline bool vsConsumeCharge(VsState& st) {
  if (!vsReady(st)) return false;
  st.charge = 0;
  st.steps = 0;
  return true;
}

static inline bool vsMarkRouteBeat(VsState& st, uint8_t region) {
  if (region >= REGION_COUNT) return false;
  const uint16_t bit = (uint16_t)(1u << region);
  if ((st.routeBeatMask & bit) != 0) return false;
  st.routeBeatMask |= bit;
  return true;
}

static inline bool vsRouteUnlocked(const VsState& st, uint8_t region, bool hasTrailOrBadgeProgress) {
  if (region >= REGION_COUNT) return false;
  return hasTrailOrBadgeProgress || ((st.routeBeatMask & (uint16_t)(1u << region)) != 0);
}

static inline uint8_t vsGymWins(const VsState& st, uint8_t region, uint8_t gym) {
  if (region >= REGION_COUNT || gym >= GYMS_PER_REGION) return 0;
  const uint8_t w = vsGetNibble(st.gymWins, (size_t)region * GYMS_PER_REGION + gym);
  return w > VS_MAX_LEVEL ? VS_MAX_LEVEL : w;
}

static inline uint8_t vsRouteWins(const VsState& st, uint8_t region) {
  if (region >= REGION_COUNT) return 0;
  const uint8_t w = vsGetNibble(st.routeWins, region);
  return w > VS_MAX_LEVEL ? VS_MAX_LEVEL : w;
}

static inline uint8_t vsNextTier(uint8_t wins) {
  return wins < VS_MAX_LEVEL ? (uint8_t)(wins + 1) : VS_MAX_LEVEL;
}

static inline uint8_t vsRouteFoeLevel(uint8_t teamAvg, uint8_t tier) {
  const uint8_t t = vsClampTier(tier);
  int lv = (int)teamAvg + (int)VS_ROUTE_LV_DELTA[t - 1];
  if (lv < 1) lv = 1;
  if (lv > 100) lv = 100;
  return (uint8_t)lv;
}

static inline uint8_t vsRouteFoeGenes(uint8_t tier) {
  return VS_ROUTE_GENES[vsClampTier(tier) - 1];
}

static inline uint8_t vsRouteFoeTrain(uint8_t teamAvgTr, uint8_t tier) {
  const uint8_t t = vsClampTier(tier);
  int tr = (int)teamAvgTr + (int)(t - 1) * 5;
  if (tr > 100) tr = 100;
  return (uint8_t)tr;
}

static inline uint8_t vsGymFoeLevel(uint8_t baseGymFoeLv, uint8_t tier) {
  const uint8_t t = vsClampTier(tier);
  int lv = (int)baseGymFoeLv + (int)VS_GYM_LV_DELTA[t - 1];
  if (lv < 1) lv = 1;
  if (lv > 100) lv = 100;
  return (uint8_t)lv;
}

static inline uint8_t vsGymFoeTrain(uint8_t baseTr, uint8_t tier) {
  const uint8_t t = vsClampTier(tier);
  int tr = (int)baseTr + (int)t * 4;
  if (tr > 100) tr = 100;
  return (uint8_t)tr;
}

static inline uint8_t vsRawPoints(bool isLeader, uint8_t tier) {
  const uint8_t t = vsClampTier(tier);
  return isLeader ? (uint8_t)(4 + t) : (uint8_t)(2 + t);
}

static inline bool vsApplyResult(VsState& st, bool isLeader, uint8_t region, uint8_t gym,
                                  bool won, uint32_t nowEpoch,
                                  uint8_t* ptsOut = nullptr, bool* xpAllowedOut = nullptr,
                                  uint8_t* tierFoughtOut = nullptr) {
  vsRollDay(st, nowEpoch);

  if (region >= REGION_COUNT || (isLeader && gym >= GYMS_PER_REGION)) {
    if (ptsOut) *ptsOut = 0;
    if (xpAllowedOut) *xpAllowedOut = false;
    if (tierFoughtOut) *tierFoughtOut = 1;
    return false;
  }

  const uint8_t curWins = isLeader ? vsGymWins(st, region, gym) : vsRouteWins(st, region);
  const uint8_t tier = vsNextTier(curWins);
  if (tierFoughtOut) *tierFoughtOut = tier;

  if (!won) {
    if (ptsOut) *ptsOut = 0;
    if (xpAllowedOut) *xpAllowedOut = false;
    return false;
  }

  const uint8_t raw = vsRawPoints(isLeader, tier);
  const uint8_t room = st.ptsToday < VS_DAILY_PTS_CAP ? (uint8_t)(VS_DAILY_PTS_CAP - st.ptsToday) : 0;
  const uint8_t pts = raw < room ? raw : room;
  st.ptsToday = (uint8_t)(st.ptsToday + pts);
  if (ptsOut) *ptsOut = pts;

  const bool xpOk = st.xpFightsToday < VS_DAILY_XP_CAP;
  if (xpOk) st.xpFightsToday++;
  if (xpAllowedOut) *xpAllowedOut = xpOk;

  const uint8_t nextWins = curWins < VS_MAX_LEVEL ? (uint8_t)(curWins + 1) : VS_MAX_LEVEL;
  if (isLeader) {
    vsSetNibble(st.gymWins, (size_t)region * GYMS_PER_REGION + gym, nextWins);
  } else {
    vsSetNibble(st.routeWins, region, nextWins);
  }
  return true;
}
