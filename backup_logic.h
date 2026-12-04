#pragma once
// Logica pura de validacao, preservacao de companheiro e restauracao segura de backup.
// Compartilhada entre backup.cpp / screens.ino (firmware ESP32) e os testes host (test/test_backup.cpp).
//
// Politica explicita sem perda silenciosa (docs/PROPOSTA-RESTAURACAO-SEGURA.md):
// 1. O backup e validado integralmente antes de alterar fazenda ou NVS.
// 2. Placa nova (awaitingStarter), ovo, slot vazio ou despedida: restaura direto.
// 3. Companheiro ativo == mesmo individuo do backup: restaura direto (sem duplicar na fazenda).
// 4. Companheiro ativo != individuo do backup (outra especie ou mesma especie de outro individuo):
//    - Se a fazenda nao estiver pronta/carregada: bloqueia (BlockStorage).
//    - Se a fazenda ja tem a mesma especie:
//        * mesmo individuo ja salvo la -> restaura sem sobrescrever nem duplicar;
//        * outro individuo da mesma especie -> bloqueia (BlockFarmConflict), sem perda silenciosa.
//    - Se a fazenda estiver cheia (>= PET_DEX_MAX): bloqueia (BlockFarmFull).
//    - Caso contrario: salva na fazenda antes de restaurar; se a gravacao falhar, aborta;
//      se a restauracao da NVS falhar no meio, desfaz a gravacao na fazenda (farmTake) e
//      regrava o companheiro ativo da RAM na NVS.
// 5. Apos restaurar, o relogio so avanca ate a data do backup se estiver atrasado; nunca retrocede.

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "pet.h"

#define BK_VER 1
#define BK_NS_COUNT 7
#define BK_ENT_CAP 256
#define BK_DATA_CAP 8192
#define BK_VAL_MAX 1024

// Valores identicos a nvs_type_t do ESP-IDF (verificados por static_assert em backup.cpp).
enum : uint8_t {
  BK_NVS_U8 = 0x01,
  BK_NVS_I8 = 0x11,
  BK_NVS_U16 = 0x02,
  BK_NVS_I16 = 0x12,
  BK_NVS_U32 = 0x04,
  BK_NVS_I32 = 0x14,
  BK_NVS_U64 = 0x08,
  BK_NVS_I64 = 0x18,
  BK_NVS_STR = 0x21,
  BK_NVS_BLOB = 0x42,
};

struct BkEntry {
  uint8_t ns;
  uint8_t type;
  char key[16];
  uint16_t len;
  uint32_t off;  // deslocamento dos dados dentro do buffer de origem
};

static inline uint16_t bkReadU16(const uint8_t *p) {
  return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t bkReadU32(const uint8_t *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

// Verifica se o valor lido do backup bate com o tipo NVS esperado.
static inline bool bkValueOk(uint8_t type, const uint8_t *b, size_t n) {
  switch (type) {
    case BK_NVS_U8:
    case BK_NVS_I8: return n == 1;
    case BK_NVS_U16:
    case BK_NVS_I16: return n == 2;
    case BK_NVS_U32:
    case BK_NVS_I32: return n == 4;
    case BK_NVS_U64:
    case BK_NVS_I64: return n == 8;
    case BK_NVS_STR: return n >= 1 && b[n - 1] == 0;
    case BK_NVS_BLOB: return true;
    default: return false;
  }
}

// Valida um buffer inteiro de /backup.bin (cabecalho, todas as entradas, tipos, limites e EOF exato).
// Exige epoch > 0, count > 0 e ao menos uma entrada no namespace "tamapoke" (ns == 0) para
// considerar o backup legivel e identificado. Se entsOut != nullptr, preenche as entradas.
static inline bool bkParseBuffer(const uint8_t *buf, size_t size, uint32_t &epochOut, uint16_t &countOut,
                                 BkEntry *entsOut = nullptr, uint16_t entsCap = 0) {
  epochOut = 0;
  countOut = 0;
  if (!buf || size < 11) return false;
  if (memcmp(buf, "TPBK", 4) != 0) return false;
  if (buf[4] != BK_VER) return false;
  uint32_t epoch = bkReadU32(buf + 5);
  uint16_t count = bkReadU16(buf + 9);
  if (epoch == 0 || count == 0 || count > BK_ENT_CAP) return false;
  if (entsOut && count > entsCap) return false;

  size_t pos = 11;
  uint32_t totalData = 0;
  bool hasTamaNs = false;
  for (uint16_t i = 0; i < count; i++) {
    if (pos + 3 > size) return false;
    uint8_t ns = buf[pos];
    uint8_t type = buf[pos + 1];
    uint8_t kl = buf[pos + 2];
    pos += 3;
    if (ns >= BK_NS_COUNT || kl == 0 || kl >= 16) return false;
    if (pos + kl + 2 > size) return false;
    const uint8_t *keyPtr = buf + pos;
    pos += kl;
    uint16_t len = bkReadU16(buf + pos);
    pos += 2;
    if (len > BK_VAL_MAX || totalData + len > BK_DATA_CAP) return false;
    if (pos + len > size) return false;
    if (!bkValueOk(type, buf + pos, len)) return false;
    if (ns == 0) hasTamaNs = true;
    if (entsOut) {
      BkEntry &e = entsOut[i];
      e.ns = ns;
      e.type = type;
      memcpy(e.key, keyPtr, kl);
      e.key[kl] = 0;
      e.len = len;
      e.off = (uint32_t)pos;
    }
    pos += len;
    totalData += len;
  }
  if (pos != size || !hasTamaNs) return false;
  epochOut = epoch;
  countOut = count;
  return true;
}

// Extrai o PetRec do companheiro salvo no backup (compativel com backups antigos pre-XP/pre-v8 e v9).
static inline bool bkExtractPetRec(const uint8_t *buf, const BkEntry *ents, uint16_t count, PetRec &r, uint32_t now) {
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = -1;
  bool sawXp = false;
  uint16_t lvFloor = 0;
  for (uint16_t i = 0; i < count; i++) {
    const BkEntry &e = ents[i];
    if (e.ns != 0) continue;  // somente namespace "tamapoke"
    const uint8_t *val = buf + e.off;
    uint8_t u8 = e.len >= 1 ? val[0] : 0;
    uint16_t u16 = e.len >= 2 ? bkReadU16(val) : 0;
    uint32_t u32 = e.len >= 4 ? bkReadU32(val) : 0;
    struct { const char *k; uint8_t *p; } U8[] = {
      { "shy", &r.shiny }, { "full", &r.fullness }, { "joy", &r.joy }, { "ene", &r.energy }, { "hyg", &r.hygiene },
      { "poop", &r.poops }, { "wgt", &r.weight }, { "gatk", &r.geneAtk }, { "gdef", &r.geneDef },
      { "gspe", &r.geneSpe }, { "tatk", &r.trAtk }, { "tdef", &r.trDef }, { "tspe", &r.trSpe },
      { "mist", &r.careMistakes }, { "bond", &r.bond }, { "sick", &r.sick }, { "nat", &r.nature },
      { "evoc", &r.evoCount }, { "evob", &r.evoBoost },
      { "sksup", &r.supportSel }, { "skpas", &r.passiveSel }, { "skdsc", &r.skillDisc },
      { "mv0", &r.moves[0] }, { "mv1", &r.moves[1] }, { "mv2", &r.moves[2] }, { "mv3", &r.moves[3] },
      { "rnat", &r.natReal }, { "ghp", &r.geneHp }, { "gsa", &r.geneSpA }, { "gsd", &r.geneSpD },
      { "thp", &r.trHp }, { "tsa", &r.trSpA }, { "tsd", &r.trSpD }, { "held", &r.heldItem } };
    for (auto &m : U8)
      if (!strcmp(e.key, m.k)) *m.p = u8;
    if (!strcmp(e.key, "dexn")) r.speciesId = (int16_t)u16;
    else if (!strcmp(e.key, "sickm")) r.sickMinutes = u16;
    else if (!strcmp(e.key, "medal")) r.medals = u16 & ~MED_RETIRED;
    else if (!strcmp(e.key, "age")) r.ageMinutes = u32;
    else if (!strcmp(e.key, "xp")) { r.xp = u32; sawXp = true; }
    else if (!strcmp(e.key, "lvf")) lvFloor = u16;
    else if (!strcmp(e.key, "born")) r.bornEpoch = u32;
    else if (!strcmp(e.key, "mega")) r.megaUntil = u32;
    else if (!strcmp(e.key, "nick")) {
      strncpy(r.nick, (const char *)val, sizeof(r.nick) - 1);
      r.nick[sizeof(r.nick) - 1] = 0;
    }
  }
  if (r.speciesId < 1 || r.speciesId > PET_DEX_MAX) return false;
  if (!sawXp) {
    uint16_t lv = levelOf(r.speciesId, r.evoCount, r.ageMinutes);
    if (lv < lvFloor) lv = lvFloor;
    r.xp = xpFromLegacyLevel(xpCurveOfDex(r.speciesId), lv);
  }
  if (r.natReal < 1 || r.natReal > NATURE_COUNT)
    r.natReal = natRealLegacy(r.speciesId, r.geneAtk, r.geneDef, r.geneSpe, r.bornEpoch);
  r.farmEpoch = now;
  r.farDeclinedAge = r.ageMinutes + 1440;
  return true;
}

// Compara identidade do individuo (nao assume que mesma especie == mesmo individuo).
static inline bool petSameIndividual(const PetRec &a, const PetRec &b) {
  if (a.speciesId < 1 || a.speciesId != b.speciesId) return false;
  if (a.bornEpoch != 0 && b.bornEpoch != 0 && a.bornEpoch != b.bornEpoch) return false;
  if (a.shiny != b.shiny) return false;
  if (a.geneAtk != b.geneAtk || a.geneDef != b.geneDef || a.geneSpe != b.geneSpe) return false;
  if (a.nature != b.nature) return false;
  if (a.bornEpoch == 0 || b.bornEpoch == 0) {
    if (strncmp(a.nick, b.nick, sizeof(a.nick)) != 0) return false;
  }
  return true;
}

// Retorna o novo epoch para o RTC se o relogio estiver atrasado em relacao ao backup;
// 0 se o relogio ja e valido (>= backupEpoch) e nao deve ser alterado (nunca retrocede).
static inline uint32_t bkRestoreClockTarget(uint32_t currentRtc, uint32_t backupEpoch) {
  return (backupEpoch > 0 && currentRtc < backupEpoch) ? backupEpoch : 0;
}

enum class BkRestoreStatus : uint8_t {
  Ok = 0,
  InvalidBackup,     // ausente, ilegivel, parcial ou corrompido
  BlockStorage,      // SD/fazenda indisponivel quando ha companheiro ativo para preservar
  BlockFarmConflict, // fazenda ja contem outro individuo da mesma especie
  BlockFarmFull,     // fazenda cheia (sem espaco para preservar o companheiro ativo)
  FarmWriteFailed,   // falha ao gravar companheiro na fazenda (nada restaurado)
  NvsWriteFailed,    // falha ao gravar NVS (rollback feito na fazenda e RAM regravada)
};

struct BkRestoreOps {
  void *ctx = nullptr;
  bool (*backupInfo)(void *ctx, uint32_t &epoch) = nullptr;
  bool (*backupPetRec)(void *ctx, PetRec &out, uint32_t now) = nullptr;
  bool (*farmReady)(void *ctx) = nullptr;
  bool (*farmLoadOk)(void *ctx) = nullptr;
  int (*farmCount)(void *ctx) = nullptr;
  bool (*farmPeek)(void *ctx, int16_t dex, PetRec &out) = nullptr;
  bool (*farmPut)(void *ctx, Pet &p, const PetRec &r) = nullptr;
  bool (*farmTake)(void *ctx, Pet &p, int16_t dex, PetRec &out) = nullptr;
  bool (*applyBackup)(void *ctx) = nullptr;
  uint32_t (*getRtc)(void *ctx) = nullptr;
  void (*setRtc)(void *ctx, uint32_t epoch) = nullptr;
};

// Executa a restauracao segura de ponta a ponta com validacao previa, preservacao do companheiro,
// rollback em caso de falha no meio da restauracao e ajuste seguro do relogio.
static inline BkRestoreStatus bkExecuteRestore(Pet &pet, const BkRestoreOps &ops) {
  uint32_t bkEpoch = 0;
  // 1. Validar backup antes de alterar qualquer dado (fazenda ou NVS)
  if (!ops.backupInfo || !ops.backupInfo(ops.ctx, bkEpoch)) return BkRestoreStatus::InvalidBackup;

  bool movedToFarm = false;
  if (pet.hasActiveCompanion()) {
    PetRec active;
    pet.exportRec(active);
    PetRec bkRec;
    bool hasBkPet = ops.backupPetRec && ops.backupPetRec(ops.ctx, bkRec, pet.lastSeenEpoch);
    bool sameAsBackup = hasBkPet && petSameIndividual(active, bkRec);
    if (!sameAsBackup) {
      if (!ops.farmReady || !ops.farmReady(ops.ctx) || !ops.farmLoadOk || !ops.farmLoadOk(ops.ctx))
        return BkRestoreStatus::BlockStorage;
      if (pet.inFarm(active.speciesId)) {
        PetRec existing;
        bool hasExisting = ops.farmPeek && ops.farmPeek(ops.ctx, active.speciesId, existing);
        if (!hasExisting || !petSameIndividual(active, existing))
          return BkRestoreStatus::BlockFarmConflict;
        // Mesmo individuo ja esta preservado na fazenda: nao sobrescreve nem duplica.
      } else {
        if (!ops.farmCount || ops.farmCount(ops.ctx) >= PET_DEX_MAX)
          return BkRestoreStatus::BlockFarmFull;
        active.farDeclinedAge = active.ageMinutes + 1440;
        if (!ops.farmPut || !ops.farmPut(ops.ctx, pet, active))
          return BkRestoreStatus::FarmWriteFailed;
        movedToFarm = true;
      }
    }
  }

  // 2. Aplicar backup na NVS
  if (ops.applyBackup && ops.applyBackup(ops.ctx)) {
    if (ops.getRtc && ops.setRtc) {
      uint32_t target = bkRestoreClockTarget(ops.getRtc(ops.ctx), bkEpoch);
      if (target) ops.setRtc(ops.ctx, target);
    }
    return BkRestoreStatus::Ok;
  }

  // 3. Falha na restauracao: desfazer ida para a fazenda (sem duplicar) e restaurar RAM na NVS
  if (movedToFarm && ops.farmTake) {
    PetRec tmp;
    ops.farmTake(ops.ctx, pet, pet.speciesId, tmp);
  }
  pet.markDirty();
  pet.flushSave();
  return BkRestoreStatus::NvsWriteFailed;
}
