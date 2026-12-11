#pragma once
// Surto raro semanal (F11-C, docs/planos/2026-12-10-f11-c-surto-horarios.md).
// Logica pura: sem Arduino nem NVS (testada em test/test_outbreak.cpp).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "dex.h"
#include "idle_trainer.h"
#include "regions.h"

constexpr uint8_t OB_VER = 1, OB_BLOCK_DAYS = 7, OB_ENC_PCT = 60, OB_SHINY_DEN = 16, OB_GENE_MIN = 100;
enum : uint8_t { OB_NONE = 0, OB_WARN, OB_ACTIVE };

struct ObState {
  uint8_t ver;
  uint8_t region;      // 0xFF = nenhum
  uint8_t start;       // 2..5 (dia dentro do bloco de 7 dias)
  uint8_t len;         // 1..2 dias
  uint8_t warn;        // 1..2 dias de aviso antes de start
  uint8_t seen;        // bit0 = aviso visto, bit1 = ativo visto
  int16_t dex;         // especie R_RARO basica do surto (0 = nenhum)
  uint32_t seed;       // semente da conta/ciclo
  uint32_t block;      // bloco sorteado (day / OB_BLOCK_DAYS)
  uint32_t bonusBlock; // ultimo bloco onde a vaga bonus foi gasta (0xFFFFFFFF = nunca)
};
static_assert(sizeof(ObState) == 20, "ObState muda o blob da NVS: suba OB_VER");

static inline bool obHasPrev(int16_t dex) {
  for (int16_t p = 1; p <= DEX_COUNT; ++p)
    if (DEX_TBL[p].evolvesTo == dex) return true;
  for (int i = 0; i < NUM_DEX_BRANCHES; ++i)
    if (DEX_BRANCHES[i].to == dex) return true;
  return false;
}

static inline bool obFarmHas(const uint8_t* farmReg, int16_t dex) {
  return farmReg && dex >= 1 && dex <= DEX_COUNT &&
         (farmReg[(dex - 1) >> 3] & (1u << ((dex - 1) & 7)));
}

static inline bool obSpeciesOk(uint8_t region, int16_t dex) {
  return idleTrainerOk(region, dex) && DEX_TBL[dex].rarity == R_RARO && !obHasPrev(dex);
}

static inline void obDefaults(ObState& s, uint32_t seed) {
  s = {};
  s.ver = OB_VER;
  s.region = 0xFF;
  s.start = 2;
  s.len = 1;
  s.warn = 1;
  s.seed = seed;
  s.block = 0xFFFFFFFFu;
  s.bonusBlock = 0xFFFFFFFFu;
}

static inline bool obValid(const ObState& s) {
  if (s.ver != OB_VER) return false;
  if (s.start < 2 || s.start > 5) return false;
  if (s.len < 1 || s.len > 2) return false;
  if (s.warn < 1 || s.warn > 2) return false;
  if (s.seen > 3) return false;
  if (s.region == 0xFF) return s.dex == 0;
  if (s.region >= REGION_COUNT) return false;
  return obSpeciesOk(s.region, s.dex);
}

static inline size_t obSaveBlob(const ObState& s, void* buf, size_t cap) {
  if (!buf || cap < sizeof(ObState)) return 0;
  memcpy(buf, &s, sizeof(ObState));
  return sizeof(ObState);
}

static inline bool obLoadBlob(ObState& out, const void* buf, size_t len, bool* migrated = nullptr) {
  if (buf && len == sizeof(ObState)) {
    ObState tmp;
    memcpy(&tmp, buf, sizeof(ObState));
    if (obValid(tmp)) {
      out = tmp;
      if (migrated) *migrated = false;
      return true;
    }
  }
  obDefaults(out, 0);
  if (migrated) *migrated = true;
  return false;
}

static inline int16_t obPickInRegion(uint8_t region, const uint8_t* farmReg, int16_t petDex,
                                     bool preferFree, uint32_t h) {
  const int16_t lo = REGIONS[region].first, hi = REGIONS[region].last;
  int total = 0;
  for (int16_t d = lo; d <= hi; ++d) {
    if (!obSpeciesOk(region, d)) continue;
    if (preferFree && (obFarmHas(farmReg, d) || d == petDex)) continue;
    ++total;
  }
  if (!total) return 0;
  int k = (int)(h % (uint32_t)total);
  for (int16_t d = lo; d <= hi; ++d) {
    if (!obSpeciesOk(region, d)) continue;
    if (preferFree && (obFarmHas(farmReg, d) || d == petDex)) continue;
    if (k-- == 0) return d;
  }
  return 0;
}

// Sorteia 1 surto por bloco de 7 dias se epoch != 0, unlocked >= 1 e o bloco mudou.
// Zera seen e devolve true se o estado mudou (caller deve persistir).
static inline bool obRoll(ObState& s, uint32_t epoch, uint8_t unlocked, const uint8_t* farmReg,
                          int16_t petDex) {
  if (!epoch || !unlocked) return false;
  if (unlocked > REGION_COUNT) unlocked = REGION_COUNT;
  const uint32_t blk = (epoch / 86400u) / OB_BLOCK_DAYS;
  if (s.block == blk) return false;

  s.block = blk;
  s.seen = 0;

  uint32_t h = idleHash(s.seed ^ (blk * 0x9E3779B9u) ^ 0x0B57A7u);
  s.start = (uint8_t)(2u + (h % 4u));
  h = idleHash(h);
  s.len = (uint8_t)(1u + (h % 2u));
  h = idleHash(h);
  s.warn = (uint8_t)(1u + (h % 2u));

  s.region = 0xFF;
  s.dex = 0;

  for (int pass = 0; pass < 2 && !s.dex; ++pass) {
    const bool preferFree = (pass == 0);
    int nReg = 0;
    for (uint8_t r = 0; r < unlocked; ++r) {
      if (obPickInRegion(r, farmReg, petDex, preferFree, 0)) ++nReg;
    }
    if (!nReg) continue;
    h = idleHash(h);
    int pick = (int)(h % (uint32_t)nReg);
    for (uint8_t r = 0; r < unlocked; ++r) {
      if (!obPickInRegion(r, farmReg, petDex, preferFree, 0)) continue;
      if (pick-- == 0) {
        h = idleHash(h);
        s.region = r;
        s.dex = obPickInRegion(r, farmReg, petDex, preferFree, h);
        break;
      }
    }
  }
  return true;
}

static inline uint8_t obPhase(const ObState& s, uint32_t epoch) {
  if (!epoch || s.region >= REGION_COUNT || !s.dex) return OB_NONE;
  const uint32_t day = epoch / 86400u;
  if (day / OB_BLOCK_DAYS != s.block) return OB_NONE;
  const uint8_t d = (uint8_t)(day % OB_BLOCK_DAYS);
  if (d >= s.start && d < (uint8_t)(s.start + s.len)) return OB_ACTIVE;
  if (d < s.start && d >= (uint8_t)(s.start - s.warn)) return OB_WARN;
  return OB_NONE;
}

static inline uint8_t obDays(const ObState& s, uint32_t epoch) {
  const uint8_t ph = obPhase(s, epoch);
  if (ph == OB_NONE) return 0;
  const uint8_t d = (uint8_t)((epoch / 86400u) % OB_BLOCK_DAYS);
  if (ph == OB_WARN) return (uint8_t)(s.start - d);
  return (uint8_t)(s.start + s.len - d);
}

static inline bool obBonusFree(const ObState& s, uint32_t epoch) {
  if (obPhase(s, epoch) != OB_ACTIVE) return false;
  if (s.bonusBlock == 0xFFFFFFFFu) return true;
  if (s.block == s.bonusBlock) return false;
  if (s.bonusBlock > s.block && s.bonusBlock - s.block <= 4u) return false;
  return true;
}

static inline void obMarkBonus(ObState& s) {
  s.bonusBlock = s.block;
}
