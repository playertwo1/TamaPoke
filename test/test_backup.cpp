// Testes host da restauracao segura de backup (docs/PROPOSTA-RESTAURACAO-SEGURA.md).
// Usa exclusivamente dados ficticios, NVS em memoria e fazenda/SD simulados.
#include "framework.h"
#include "../backup_logic.h"
#include "../pet.h"
#include <map>
#include <string>
#include <vector>

namespace {

static const char *const BK_NS_NAMES[BK_NS_COUNT] = {
  "tamapoke", "chess", "fest", "link", "mail", "tpidle", "tpteam"
};

struct BkBuilder {
  std::vector<uint8_t> raw;
  uint16_t count = 0;

  void begin(uint32_t epoch, uint8_t ver = BK_VER) {
    raw.clear();
    count = 0;
    raw.insert(raw.end(), { 'T', 'P', 'B', 'K', ver });
    pushU32(epoch);
    pushU16(0);  // placeholder para count
  }

  void pushU16(uint16_t v) {
    raw.push_back((uint8_t)(v & 0xFF));
    raw.push_back((uint8_t)((v >> 8) & 0xFF));
  }

  void pushU32(uint32_t v) {
    raw.push_back((uint8_t)(v & 0xFF));
    raw.push_back((uint8_t)((v >> 8) & 0xFF));
    raw.push_back((uint8_t)((v >> 16) & 0xFF));
    raw.push_back((uint8_t)((v >> 24) & 0xFF));
  }

  void addRaw(uint8_t ns, uint8_t type, const char *key, const void *data, uint16_t len) {
    uint8_t kl = (uint8_t)strlen(key);
    raw.push_back(ns);
    raw.push_back(type);
    raw.push_back(kl);
    raw.insert(raw.end(), key, key + kl);
    pushU16(len);
    const uint8_t *p = (const uint8_t *)data;
    raw.insert(raw.end(), p, p + len);
    count++;
    raw[9] = (uint8_t)(count & 0xFF);
    raw[10] = (uint8_t)((count >> 8) & 0xFF);
  }

  void addU8(uint8_t ns, const char *key, uint8_t v) { addRaw(ns, BK_NVS_U8, key, &v, 1); }
  void addI16(uint8_t ns, const char *key, int16_t v) {
    uint8_t b[2] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF) };
    addRaw(ns, BK_NVS_I16, key, b, 2);
  }
  void addU16(uint8_t ns, const char *key, uint16_t v) {
    uint8_t b[2] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF) };
    addRaw(ns, BK_NVS_U16, key, b, 2);
  }
  void addU32(uint8_t ns, const char *key, uint32_t v) {
    uint8_t b[4] = { (uint8_t)(v & 0xFF), (uint8_t)((v >> 8) & 0xFF),
                     (uint8_t)((v >> 16) & 0xFF), (uint8_t)((v >> 24) & 0xFF) };
    addRaw(ns, BK_NVS_U32, key, b, 4);
  }
  void addStr(uint8_t ns, const char *key, const char *s) {
    addRaw(ns, BK_NVS_STR, key, s, (uint16_t)(strlen(s) + 1));
  }
  void addBlob(uint8_t ns, const char *key, const void *d, uint16_t n) {
    addRaw(ns, BK_NVS_BLOB, key, d, n);
  }
};

// Serializa um estado ficticio completo v9 (companheiro, 4 golpes, inventario, progresso, time, idle)
static BkBuilder buildV9Backup(const Pet &p, uint32_t bkEpoch, uint8_t teamCount = 2, uint16_t idleRoute = 3) {
  BkBuilder b;
  b.begin(bkEpoch);
  b.addU8(0, "init", 1);
  b.addU8(0, "pick", p.awaitingStarter() ? 1 : 0);
  b.addU8(0, "vac", p.vacant ? 1 : 0);
  b.addI16(0, "dexn", p.speciesId);
  b.addU8(0, "shy", p.shiny ? 1 : 0);
  b.addU8(0, "full", p.fullness);
  b.addU8(0, "joy", p.joy);
  b.addU8(0, "ene", p.energy);
  b.addU8(0, "hyg", p.hygiene);
  b.addU8(0, "poop", p.poops);
  b.addU8(0, "wgt", p.weight);
  b.addU8(0, "gatk", p.geneAtk);
  b.addU8(0, "gdef", p.geneDef);
  b.addU8(0, "gspe", p.geneSpe);
  b.addU8(0, "tatk", p.trAtk);
  b.addU8(0, "tdef", p.trDef);
  b.addU8(0, "tspe", p.trSpe);
  b.addU8(0, "nat", p.nature);
  b.addU8(0, "rnat", p.natReal);
  b.addU8(0, "ghp", p.geneHp);
  b.addU8(0, "gsa", p.geneSpA);
  b.addU8(0, "gsd", p.geneSpD);
  b.addU8(0, "thp", p.trHp);
  b.addU8(0, "tsa", p.trSpA);
  b.addU8(0, "tsd", p.trSpD);
  b.addU8(0, "held", p.heldItem);
  b.addU8(0, "mv0", p.moves[0]);
  b.addU8(0, "mv1", p.moves[1]);
  b.addU8(0, "mv2", p.moves[2]);
  b.addU8(0, "mv3", p.moves[3]);
  b.addU8(0, "bond", p.bond);
  b.addU8(0, "mist", p.careMistakes);
  b.addU8(0, "sick", p.sick ? 1 : 0);
  b.addU16(0, "sickm", p.sickMinutes);
  b.addU16(0, "medal", p.medals);
  b.addU32(0, "age", p.ageMinutes);
  b.addU32(0, "xp", p.xp);
  b.addU32(0, "born", p.bornEpoch);
  b.addU32(0, "seen", bkEpoch);
  b.addU32(0, "pts", (uint32_t)p.points);
  b.addStr(0, "nick", p.nick);
  b.addBlob(0, "bag", p.bag, sizeof(p.bag));
  b.addBlob(0, "dex", p.dexReg, sizeof(p.dexReg));
  b.addBlob(0, "dexsh", p.dexShinyReg, sizeof(p.dexShinyReg));
  // time (ns 6 = tpteam) e idle (ns 5 = tpidle)
  b.addU8(6, "tcnt", teamCount);
  b.addU16(5, "route", idleRoute);
  return b;
}

// Serializa backup legado (pre-XP, pre-v8, pre-v9: sem xp, rnat, mv0..mv3)
static BkBuilder buildLegacyBackup(int16_t dex, uint32_t bkEpoch, uint32_t ageMin, uint16_t lvFloor, const char *nick) {
  BkBuilder b;
  b.begin(bkEpoch);
  b.addU8(0, "init", 1);
  b.addU8(0, "pick", 0);
  b.addI16(0, "dexn", dex);
  b.addU8(0, "full", 80);
  b.addU8(0, "joy", 75);
  b.addU8(0, "ene", 90);
  b.addU8(0, "hyg", 85);
  b.addU8(0, "gatk", 102);
  b.addU8(0, "gdef", 98);
  b.addU8(0, "gspe", 105);
  b.addU8(0, "nat", NAT_PLAYFUL);
  b.addU32(0, "age", ageMin);
  b.addU16(0, "lvf", lvFloor);
  b.addU32(0, "seen", bkEpoch);
  b.addStr(0, "nick", nick);
  return b;
}

// Aplica entradas parseadas na mock NVS (espelhando backupRestore() em backup.cpp)
static bool applyParsedToMockNvs(const uint8_t *raw, const BkEntry *ents, uint16_t count, bool failMidway = false) {
  for (uint8_t ns = 0; ns < BK_NS_COUNT; ns++) {
    Preferences pr;
    pr.begin(BK_NS_NAMES[ns], false);
    pr.clear();
    if (failMidway && ns == 0) {
      // Simula falha apos apagar o namespace "tamapoke" no meio da gravacao
      pr.end();
      return false;
    }
    for (uint16_t i = 0; i < count; i++) {
      if (ents[i].ns != ns) continue;
      const uint8_t *v = raw + ents[i].off;
      switch (ents[i].type) {
        case BK_NVS_U8: pr.putUChar(ents[i].key, v[0]); break;
        case BK_NVS_I8: pr.putChar(ents[i].key, (int8_t)v[0]); break;
        case BK_NVS_U16: pr.putUShort(ents[i].key, bkReadU16(v)); break;
        case BK_NVS_I16: pr.putShort(ents[i].key, (int16_t)bkReadU16(v)); break;
        case BK_NVS_U32: pr.putUInt(ents[i].key, bkReadU32(v)); break;
        case BK_NVS_I32: pr.putInt(ents[i].key, (int32_t)bkReadU32(v)); break;
        case BK_NVS_STR: pr.putString(ents[i].key, (const char *)v); break;
        case BK_NVS_BLOB: pr.putBytes(ents[i].key, v, ents[i].len); break;
        default: pr.end(); return false;
      }
    }
    pr.end();
  }
  return true;
}

struct MockRestoreEnv {
  std::vector<uint8_t> backupBytes;
  bool sdReady = true;
  bool farmOk = true;
  bool failFarmPut = false;
  bool failNvsMidway = false;
  int forceFarmCount = -1;  // >= 0 sobrescreve farm.size() (para simular fazenda cheia)
  uint32_t rtc = 1765000000u;
  std::map<int16_t, PetRec> farm;
  std::vector<std::string> album;  // paginas ficticias de album na SD

  int farmPutCalls = 0;
  int farmTakeCalls = 0;
  int applyCalls = 0;
  int setRtcCalls = 0;

  void setFarmBit(Pet &p, int16_t dex, bool on) {
    uint8_t &b = p.farmReg[(dex - 1) >> 3];
    uint8_t m = (uint8_t)(1 << ((dex - 1) & 7));
    b = on ? (b | m) : (b & ~m);
  }

  void seedFarm(Pet &p, const PetRec &r) {
    farm[r.speciesId] = r;
    setFarmBit(p, r.speciesId, true);
  }

  BkRestoreOps ops() {
    BkRestoreOps o;
    o.ctx = this;
    o.backupInfo = [](void *c, uint32_t &ep) -> bool {
      auto *e = (MockRestoreEnv *)c;
      if (!e->sdReady || e->backupBytes.empty()) return false;
      uint16_t cnt = 0;
      return bkParseBuffer(e->backupBytes.data(), e->backupBytes.size(), ep, cnt);
    };
    o.backupPetRec = [](void *c, PetRec &out, uint32_t now) -> bool {
      auto *e = (MockRestoreEnv *)c;
      if (!e->sdReady || e->backupBytes.empty()) return false;
      BkEntry ents[BK_ENT_CAP];
      uint32_t ep = 0;
      uint16_t cnt = 0;
      return bkParseBuffer(e->backupBytes.data(), e->backupBytes.size(), ep, cnt, ents, BK_ENT_CAP) &&
             bkExtractPetRec(e->backupBytes.data(), ents, cnt, out, now);
    };
    o.farmReady = [](void *c) -> bool { return ((MockRestoreEnv *)c)->sdReady; };
    o.farmLoadOk = [](void *c) -> bool { return ((MockRestoreEnv *)c)->farmOk; };
    o.farmCount = [](void *c) -> int {
      auto *e = (MockRestoreEnv *)c;
      return e->forceFarmCount >= 0 ? e->forceFarmCount : (int)e->farm.size();
    };
    o.farmPeek = [](void *c, int16_t dex, PetRec &out) -> bool {
      auto *e = (MockRestoreEnv *)c;
      auto it = e->farm.find(dex);
      if (it == e->farm.end()) return false;
      out = it->second;
      return true;
    };
    o.farmPut = [](void *c, Pet &p, const PetRec &r) -> bool {
      auto *e = (MockRestoreEnv *)c;
      e->farmPutCalls++;
      if (!e->sdReady || e->failFarmPut) return false;
      e->farm[r.speciesId] = r;
      e->setFarmBit(p, r.speciesId, true);
      return true;
    };
    o.farmTake = [](void *c, Pet &p, int16_t dex, PetRec &out) -> bool {
      auto *e = (MockRestoreEnv *)c;
      e->farmTakeCalls++;
      auto it = e->farm.find(dex);
      if (it == e->farm.end()) return false;
      out = it->second;
      e->farm.erase(it);
      e->setFarmBit(p, dex, false);
      return true;
    };
    o.applyBackup = [](void *c) -> bool {
      auto *e = (MockRestoreEnv *)c;
      e->applyCalls++;
      if (!e->sdReady || e->backupBytes.empty()) return false;
      BkEntry ents[BK_ENT_CAP];
      uint32_t ep = 0;
      uint16_t cnt = 0;
      if (!bkParseBuffer(e->backupBytes.data(), e->backupBytes.size(), ep, cnt, ents, BK_ENT_CAP)) return false;
      return applyParsedToMockNvs(e->backupBytes.data(), ents, cnt, e->failNvsMidway);
    };
    o.getRtc = [](void *c) -> uint32_t { return ((MockRestoreEnv *)c)->rtc; };
    o.setRtc = [](void *c, uint32_t ep) {
      auto *e = (MockRestoreEnv *)c;
      e->setRtcCalls++;
      e->rtc = ep;
    };
    return o;
  }
};

static void makeCompanion(Pet &p, int16_t dex, uint32_t born, const char *nick) {
  mockNvsReset();
  mockSetMillis(0);
  randomSeed(42);
  p = Pet();
  p.begin();
  p.chooseStarter(dex);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.speciesId = dex;
  p.bornEpoch = born;
  p.lastSeenEpoch = born + 3600;
  p.ageMinutes = 600;
  p.xp = 1200;
  p.geneAtk = 101; p.geneDef = 99; p.geneSpe = 104;
  p.nature = NAT_PLAYFUL;
  p.natReal = 5;
  strncpy(p.nick, nick, sizeof(p.nick) - 1);
  p.nick[sizeof(p.nick) - 1] = 0;
  p.markDirty();
  p.flushSave();
}

}  // namespace

TEST(backup_safe, restaura_v9_preservando_outro_companheiro_golpes_time_inventario_e_album) {
  // 1. Criar companheiro A ficticio (Bulbasaur #1) com 4 golpes, inventario, progresso e time
  Pet petA;
  makeCompanion(petA, 1, 1764000000u, "FicBulba");
  petA.moves[0] = 3; petA.moves[1] = 7; petA.moves[2] = 12; petA.moves[3] = 19;
  petA.points = 345;
  petA.bag[ITEM_CANDY] = 9;
  petA.bag[ITEM_MEDICINE] = 4;
  petA.medals = 0x05;
  petA.registerSpecies(25, true);
  BkBuilder bk = buildV9Backup(petA, 1764100000u, 3, 7);

  // 2. Estado atual da placa: outro companheiro ficticio B (Charmander #4) com seus 4 golpes
  Pet petB;
  makeCompanion(petB, 4, 1764200000u, "FicChar");
  petB.moves[0] = 1; petB.moves[1] = 2; petB.moves[2] = 8; petB.moves[3] = 14;
  petB.points = 99;
  petB.markDirty();
  petB.flushSave();

  MockRestoreEnv env;
  env.backupBytes = bk.raw;
  env.rtc = 1764300000u;  // relogio valido (mais recente que o backup)
  env.album.push_back("FicOldie-lv50");

  BkRestoreStatus st = bkExecuteRestore(petB, env.ops());
  CHECK(st == BkRestoreStatus::Ok);
  CHECK_EQ(env.farmPutCalls, 1);
  CHECK_EQ(env.farm.size(), (size_t)1);
  CHECK(env.farm.count(4) == 1);
  CHECK_EQ(std::string(env.farm[4].nick), std::string("FicChar"));
  CHECK_EQ(env.farm[4].moves[0], (uint8_t)1);
  CHECK_EQ(env.farm[4].moves[3], (uint8_t)14);
  CHECK_EQ(env.farm[4].farDeclinedAge, petB.ageMinutes + 1440u);
  // Album na SD permanece intocado
  CHECK_EQ(env.album.size(), (size_t)1);
  CHECK_EQ(env.album[0], std::string("FicOldie-lv50"));
  // Relogio valido nao retrocede
  CHECK_EQ(env.setRtcCalls, 0);
  CHECK_EQ(env.rtc, 1764300000u);

  // 3. Simula reinicio carregando da NVS restaurada
  Pet restored;
  restored.begin();
  CHECK_EQ(restored.speciesId, (int16_t)1);
  CHECK_EQ(std::string(restored.nick), std::string("FicBulba"));
  CHECK_EQ(restored.moves[0], (uint8_t)3);
  CHECK_EQ(restored.moves[1], (uint8_t)7);
  CHECK_EQ(restored.moves[2], (uint8_t)12);
  CHECK_EQ(restored.moves[3], (uint8_t)19);
  CHECK_EQ(restored.points, (int32_t)345);
  CHECK_EQ(restored.bag[ITEM_CANDY], (uint16_t)9);
  CHECK_EQ(restored.bag[ITEM_MEDICINE], (uint16_t)4);
  CHECK_EQ(restored.medals, (uint16_t)0x05);
  CHECK(restored.isShinyRegistered(25));

  // Time e rota idle restaurados
  Preferences pt;
  pt.begin("tpteam", true);
  CHECK_EQ(pt.getUChar("tcnt", 0), (uint8_t)3);
  pt.end();
  Preferences pi;
  pi.begin("tpidle", true);
  CHECK_EQ(pi.getUShort("route", 0), (uint16_t)7);
  pi.end();
}

TEST(backup_safe, backup_antigo_pre_v9_migra_xp_e_natureza_e_preserva_companheiro_atual) {
  BkBuilder legacy = buildLegacyBackup(7, 1764050000u, 2000, 12, "FicOldSq");

  // Valida parser + migracao de PetRec
  uint32_t ep = 0;
  uint16_t cnt = 0;
  BkEntry ents[BK_ENT_CAP];
  CHECK(bkParseBuffer(legacy.raw.data(), legacy.raw.size(), ep, cnt, ents, BK_ENT_CAP));
  CHECK_EQ(ep, 1764050000u);
  PetRec rec;
  CHECK(bkExtractPetRec(legacy.raw.data(), ents, cnt, rec, 1764100000u));
  CHECK_EQ(rec.ver, (uint8_t)PET_REC_VER);
  CHECK_EQ(rec.speciesId, (int16_t)7);
  CHECK(rec.xp > 0);
  CHECK(rec.natReal >= 1 && rec.natReal <= NATURE_COUNT);
  CHECK_EQ(rec.moves[0], (uint8_t)0);
  CHECK_EQ(rec.moves[3], (uint8_t)0);

  // Restaura sobre companheiro ativo diferente (Charmander #4)
  Pet active;
  makeCompanion(active, 4, 1764200000u, "FicAtivo");
  MockRestoreEnv env;
  env.backupBytes = legacy.raw;

  CHECK(bkExecuteRestore(active, env.ops()) == BkRestoreStatus::Ok);
  CHECK(env.farm.count(4) == 1);
  Pet after;
  after.begin();
  CHECK_EQ(after.speciesId, (int16_t)7);
  CHECK_EQ(std::string(after.nick), std::string("FicOldSq"));
}

TEST(backup_safe, rejeita_backups_corrompidos_e_parciais_sem_alterar_fazenda_ou_nvs) {
  Pet p;
  makeCompanion(p, 4, 1764200000u, "FicIntacto");
  BkBuilder good = buildV9Backup(p, 1764210000u);

  auto checkInvalid = [&](const std::vector<uint8_t> &bad) {
    MockRestoreEnv env;
    env.backupBytes = bad;
    uint32_t ep = 0;
    uint16_t cnt = 0;
    CHECK(!bkParseBuffer(bad.data(), bad.size(), ep, cnt));
    CHECK(bkExecuteRestore(p, env.ops()) == BkRestoreStatus::InvalidBackup);
    CHECK_EQ(env.farmPutCalls, 0);
    CHECK_EQ(env.applyCalls, 0);
    CHECK(env.farm.empty());
  };

  // Vazio e cabecalho curto
  checkInvalid({});
  checkInvalid({ 'T', 'P', 'B', 'K', 1 });

  // Magic invalido
  { auto b = good.raw; b[0] = 'X'; checkInvalid(b); }
  // Versao invalida
  { auto b = good.raw; b[4] = 99; checkInvalid(b); }
  // Epoch 0 (sem data identificavel)
  { auto b = good.raw; b[5] = b[6] = b[7] = b[8] = 0; checkInvalid(b); }
  // Count 0
  { auto b = good.raw; b[9] = b[10] = 0; checkInvalid(b); }
  // Truncado no meio do payload
  { auto b = good.raw; b.resize(b.size() / 2); checkInvalid(b); }
  // Bytes extras no final (lixo)
  { auto b = good.raw; b.push_back(0xAA); checkInvalid(b); }
  // Tipo NVS incompativel com tamanho (U32 com len=2)
  {
    BkBuilder b;
    b.begin(1764210000u);
    uint8_t two[2] = { 1, 2 };
    b.addRaw(0, BK_NVS_U32, "age", two, 2);
    checkInvalid(b.raw);
  }
  // String sem terminador NUL
  {
    BkBuilder b;
    b.begin(1764210000u);
    b.addRaw(0, BK_NVS_STR, "nick", "ABC", 3);
    checkInvalid(b.raw);
  }
  // Sem namespace tamapoke (nao identificavel)
  {
    BkBuilder b;
    b.begin(1764210000u);
    b.addU8(6, "tcnt", 2);
    checkInvalid(b.raw);
  }

  // Companheiro original continua intacto na NVS
  Pet reloaded;
  reloaded.begin();
  CHECK_EQ(reloaded.speciesId, (int16_t)4);
  CHECK_EQ(std::string(reloaded.nick), std::string("FicIntacto"));
}

TEST(backup_safe, placa_nova_restaura_sem_inicial_descartavel_e_ajusta_relogio_atrasado) {
  Pet saved;
  makeCompanion(saved, 7, 1764000000u, "FicSquirt");
  BkBuilder bk = buildV9Backup(saved, 1764100000u);

  // Placa nova (NVS limpa, aguardando inicial, RTC zerado)
  mockNvsReset();
  Pet fresh;
  fresh.begin();
  CHECK(fresh.awaitingStarter());

  MockRestoreEnv env;
  env.backupBytes = bk.raw;
  env.rtc = 0;  // placa nova sem hora

  CHECK(bkExecuteRestore(fresh, env.ops()) == BkRestoreStatus::Ok);
  CHECK_EQ(env.farmPutCalls, 0);
  CHECK_EQ(env.setRtcCalls, 1);
  CHECK_EQ(env.rtc, 1764100000u);

  // Apos reiniciar com o RTC igual ao backup, syncClock nao adianta nem encurta evolucao/tratamento
  Pet booted;
  booted.begin();
  CHECK(!booted.awaitingStarter());
  CHECK_EQ(booted.speciesId, (int16_t)7);
  uint32_t ageBefore = booted.ageMinutes;
  uint16_t sickBefore = booted.sickMinutes;
  booted.syncClock(env.rtc);
  CHECK_EQ(booted.ageMinutes, ageBefore);
  CHECK_EQ(booted.sickMinutes, sickBefore);
}

TEST(backup_safe, placa_nova_sem_sd_ou_backup_invalido_mantem_escolha_inicial) {
  mockNvsReset();
  Pet fresh;
  fresh.begin();
  CHECK(fresh.awaitingStarter());

  MockRestoreEnv env;
  env.sdReady = false;
  CHECK(bkExecuteRestore(fresh, env.ops()) == BkRestoreStatus::InvalidBackup);
  CHECK(fresh.awaitingStarter());
  CHECK_EQ(env.applyCalls, 0);
}

TEST(backup_safe, mesmo_individuo_restaura_sem_duplicar_na_fazenda) {
  Pet p;
  makeCompanion(p, 4, 1764000000u, "FicMesmo");
  BkBuilder bk = buildV9Backup(p, 1764100000u);

  // Mesmo individuo progrediu um pouco depois do backup
  p.ageMinutes += 120;
  p.xp += 300;
  p.markDirty();
  p.flushSave();

  MockRestoreEnv env;
  env.backupBytes = bk.raw;

  CHECK(bkExecuteRestore(p, env.ops()) == BkRestoreStatus::Ok);
  CHECK_EQ(env.farmPutCalls, 0);
  CHECK(env.farm.empty());
}

TEST(backup_safe, mesma_especie_individuo_diferente_nao_se_perde_e_bloqueia_conflito_na_fazenda) {
  // Backup tem Charmander #4 nascido em t=1000
  Pet bkPet;
  makeCompanion(bkPet, 4, 1764001000u, "FicChar1");
  BkBuilder bk = buildV9Backup(bkPet, 1764100000u);

  // Ativo e OUTRO Charmander #4 nascido em t=2000
  Pet active;
  makeCompanion(active, 4, 1764002000u, "FicChar2");

  // Caso A: fazenda NAO tem Charmander -> preserva FicChar2 na fazenda antes de restaurar FicChar1
  {
    MockRestoreEnv env;
    env.backupBytes = bk.raw;
    CHECK(bkExecuteRestore(active, env.ops()) == BkRestoreStatus::Ok);
    CHECK_EQ(env.farmPutCalls, 1);
    CHECK(env.farm.count(4) == 1);
    CHECK_EQ(std::string(env.farm[4].nick), std::string("FicChar2"));
    CHECK_EQ(env.farm[4].bornEpoch, 1764002000u);

    Pet after;
    after.begin();
    CHECK_EQ(std::string(after.nick), std::string("FicChar1"));
  }

  // Caso B: fazenda JA tem um terceiro Charmander #4 (t=1500) -> bloqueia explicitamente sem perda silenciosa
  {
    makeCompanion(active, 4, 1764002000u, "FicChar2");
    MockRestoreEnv env;
    env.backupBytes = bk.raw;
    PetRec farmChar;
    active.exportRec(farmChar);
    farmChar.bornEpoch = 1764001500u;
    strncpy(farmChar.nick, "FicChar3", sizeof(farmChar.nick) - 1);
    env.seedFarm(active, farmChar);

    CHECK(bkExecuteRestore(active, env.ops()) == BkRestoreStatus::BlockFarmConflict);
    CHECK_EQ(env.farmPutCalls, 0);
    CHECK_EQ(env.applyCalls, 0);
    // Tanto o da fazenda quanto o ativo continuam intactos
    CHECK_EQ(std::string(env.farm[4].nick), std::string("FicChar3"));
    Pet after;
    after.begin();
    CHECK_EQ(std::string(after.nick), std::string("FicChar2"));
  }
}

TEST(backup_safe, fazenda_cheia_ou_indisponivel_bloqueia_sem_perda_silenciosa) {
  Pet bkPet;
  makeCompanion(bkPet, 1, 1764000000u, "FicBk");
  BkBuilder bk = buildV9Backup(bkPet, 1764100000u);

  Pet active;
  makeCompanion(active, 4, 1764200000u, "FicAtivo");

  // Fazenda cheia
  {
    MockRestoreEnv env;
    env.backupBytes = bk.raw;
    env.forceFarmCount = PET_DEX_MAX;
    CHECK(bkExecuteRestore(active, env.ops()) == BkRestoreStatus::BlockFarmFull);
    CHECK_EQ(env.farmPutCalls, 0);
    CHECK_EQ(env.applyCalls, 0);
  }

  // Fazenda nao carregou corretamente
  {
    MockRestoreEnv env;
    env.backupBytes = bk.raw;
    env.farmOk = false;
    CHECK(bkExecuteRestore(active, env.ops()) == BkRestoreStatus::BlockStorage);
    CHECK_EQ(env.farmPutCalls, 0);
    CHECK_EQ(env.applyCalls, 0);
  }
}

TEST(backup_safe, falha_ao_gravar_fazenda_aborta_sem_tocar_nvs) {
  Pet bkPet;
  makeCompanion(bkPet, 1, 1764000000u, "FicBk");
  BkBuilder bk = buildV9Backup(bkPet, 1764100000u);

  Pet active;
  makeCompanion(active, 4, 1764200000u, "FicAtivo");
  MockRestoreEnv env;
  env.backupBytes = bk.raw;
  env.failFarmPut = true;

  CHECK(bkExecuteRestore(active, env.ops()) == BkRestoreStatus::FarmWriteFailed);
  CHECK_EQ(env.farmPutCalls, 1);
  CHECK_EQ(env.applyCalls, 0);
  CHECK(env.farm.empty());

  Pet after;
  after.begin();
  CHECK_EQ(after.speciesId, (int16_t)4);
  CHECK_EQ(std::string(after.nick), std::string("FicAtivo"));
}

TEST(backup_safe, falha_no_meio_da_restauracao_desfaz_fazenda_e_mantem_atual_na_nvs) {
  Pet bkPet;
  makeCompanion(bkPet, 1, 1764000000u, "FicBk");
  BkBuilder bk = buildV9Backup(bkPet, 1764100000u);

  Pet active;
  makeCompanion(active, 4, 1764200000u, "FicSalvo");
  active.moves[0] = 5; active.moves[1] = 6; active.moves[2] = 9; active.moves[3] = 11;
  active.points = 777;
  active.markDirty();
  active.flushSave();

  MockRestoreEnv env;
  env.backupBytes = bk.raw;
  env.failNvsMidway = true;

  CHECK(bkExecuteRestore(active, env.ops()) == BkRestoreStatus::NvsWriteFailed);
  // Foi salvo na fazenda e desfeito no rollback (zero duplicacao!)
  CHECK_EQ(env.farmPutCalls, 1);
  CHECK_EQ(env.farmTakeCalls, 1);
  CHECK(env.farm.empty());
  CHECK(!active.inFarm(4));

  // Companheiro atual foi regravado na NVS a partir da RAM
  Pet recovered;
  recovered.begin();
  CHECK_EQ(recovered.speciesId, (int16_t)4);
  CHECK_EQ(std::string(recovered.nick), std::string("FicSalvo"));
  CHECK_EQ(recovered.moves[0], (uint8_t)5);
  CHECK_EQ(recovered.moves[3], (uint8_t)11);
  CHECK_EQ(recovered.points, (int32_t)777);
}

TEST(backup_safe, relogio_avanca_apenas_quando_atrasado_e_nunca_retrocede) {
  CHECK_EQ(bkRestoreClockTarget(0, 1764100000u), 1764100000u);
  CHECK_EQ(bkRestoreClockTarget(1764000000u, 1764100000u), 1764100000u);
  CHECK_EQ(bkRestoreClockTarget(1764100000u, 1764100000u), 0u);
  CHECK_EQ(bkRestoreClockTarget(1764200000u, 1764100000u), 0u);
  CHECK_EQ(bkRestoreClockTarget(1764200000u, 0u), 0u);
}
