#include "farm.h"
#include "sdmon.h"
#include <FS.h>
#include <SD_MMC.h>

// ~24 KB: en PSRAM (se reserva en farmLoad), la RAM interna la necesitan TLS y Wi-Fi
static FarmEntry *entries = nullptr;
static int count = 0;

static void farmPath(char *buf, size_t n, int16_t dex) {
  snprintf(buf, n, "/farm/f%04d.bin", dex);
}

static void setBit(Pet &p, int16_t dex, bool on) {
  uint8_t &b = p.farmReg[(dex - 1) >> 3];
  uint8_t m = (uint8_t)(1 << ((dex - 1) & 7));
  b = on ? (b | m) : (b & ~m);
}

// Una ficha de antes del XP (v<7) pasa a la actual al leerla, sea quien sea el que la lea: el XP es el del
// nivel que tenia por la edad (con lo crecido en la granja hasta migNow, la hora de farmLoad) y la version
// queda en la actual para que nadie la vuelva a convertir. farmLoad la reescribe (fRecMigrada).
static uint32_t migNow = 0;
static bool fRecMigrada = false;
static void migrateRec(PetRec &r) {
  fRecMigrada = false;
  if (r.ver >= PET_REC_VER) return;
  if (r.ver < 7) {
    if (r.ver < 3) r.farmEpoch = migNow;  // de antes de crecer en la granja: crece desde ahora
    const uint8_t evo = r.ver >= 4 ? r.evoCount : 0;
    r.xp = xpFromLegacyLevel(xpCurveOfDex(r.speciesId), levelOf(r.speciesId, evo, farmAge(r.ageMinutes, r.farmEpoch, migNow)));
  }
  // v8: naturaleza real por sus genes; los genes/entrenamiento extra y el objeto quedan en 0 (= como antes)
  if (r.ver < 8)
    r.natReal = natRealLegacy(r.speciesId, r.geneAtk, r.geneDef, r.geneSpe, r.ver >= 2 ? r.bornEpoch : 0);
  r.ver = PET_REC_VER;
  fRecMigrada = true;
}

// De v1 a v10, el largo identifica la version. Lo que falta queda en 0.
static bool readRec(const char *path, PetRec &r) {
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  memset(&r, 0, sizeof(r));
  size_t n = f.size();
  static uint8_t buf[sizeof(PetRec)];  // los ficheros mayores que una ficha no son de ninguna version
  bool ok = n <= sizeof(buf) && f.read(buf, n) == (int)n && petRecFromBytes(buf, n, r);
  f.close();
  if (ok) migrateRec(r);
  return ok;
}

// primero a un fichero aparte (fuera de /farm: farmLoad no lo ve) y luego se cambia por el bueno: si
// la escritura falla (tarjeta llena, un corte), el que ya habia sigue entero
#define FARM_TMP "/farm.tmp"

// lo que dejo un writeRec cortado (un corte, o un rename que fallo, entre borrar la ficha y renombrar la
// nueva). Si su especie se quedo sin fichero, la nueva, que ya estaba entera, pasa a serlo; si no,
// sobra (la vieja sigue ahi: el cambio no llego a hacerse) y se borra, que mas tarde no reviva a un
// pokemon que ya se saco de la granja
static void farmRecoverTmp() {
  if (!SD_MMC.exists(FARM_TMP)) return;
  PetRec t;
  if (readRec(FARM_TMP, t)) {
    char path[32];
    farmPath(path, sizeof(path), t.speciesId);
    if (!SD_MMC.exists(path) && SD_MMC.rename(FARM_TMP, path)) {
      Serial.println("granja: recuperada una ficha a medio guardar");
      return;
    }
  }
  SD_MMC.remove(FARM_TMP);
}

static bool writeRec(const char *path, const PetRec &r) {
  farmRecoverTmp();  // antes de reutilizar /farm.tmp: podria ser la unica copia de alguien
  File f = SD_MMC.open(FARM_TMP, FILE_WRITE);
  if (!f) return false;
  // siempre con la version actual: una ficha leida como v5 (64 B) y reescrita (fruta, habilidad)
  // saldria con 68 B y ver 5, y readRec la rechazaria
  const PetRec cur = petRecForWrite(r);
  bool ok = f.write((const uint8_t *)&cur, sizeof(cur)) == sizeof(cur);
  f.close();
  if (!ok) {
    SD_MMC.remove(FARM_TMP);
    return false;
  }
  SD_MMC.remove(path);  // FAT no renombra encima de otro fichero
  return SD_MMC.rename(FARM_TMP, path);
}

static FarmEntry entryOf(const PetRec &r) {
  FarmEntry e;
  e.speciesId = r.speciesId;
  e.shiny = r.shiny;
  e.ageMinutes = r.ageMinutes;
  e.farmEpoch = r.farmEpoch;
  e.evoCount = r.ver >= 4 ? r.evoCount : 0;  // como importRec
  e.xp = r.xp;  // las fichas de antes (v<7) ya traen el XP puesto por farmLoad
  memcpy(e.nick, r.nick, sizeof(e.nick));
  e.nick[sizeof(e.nick) - 1] = 0;
  return e;
}

// inserta manteniendo el orden por especie (reemplaza si ya estaba)
static void indexPut(const FarmEntry &e) {
  if (!entries) return;
  int i = 0;
  while (i < count && entries[i].speciesId < e.speciesId) i++;
  if (i < count && entries[i].speciesId == e.speciesId) {
    entries[i] = e;
    return;
  }
  if (count >= PET_DEX_MAX) return;
  memmove(&entries[i + 1], &entries[i], (count - i) * sizeof(FarmEntry));
  entries[i] = e;
  count++;
}

static void indexDel(int16_t dex) {
  for (int i = 0; i < count; i++) {
    if (entries[i].speciesId != dex) continue;
    memmove(&entries[i], &entries[i + 1], (count - i - 1) * sizeof(FarmEntry));
    count--;
    return;
  }
}

bool farmReady() { return sdReady; }

static bool loadOk = false;
bool farmLoadOk() { return loadOk && sdReady; }

bool farmLoad(Pet &p) {
  loadOk = false;
  count = 0;
  memset(p.farmReg, 0, sizeof(p.farmReg));
  if (!sdReady) return false;
  if (!entries) entries = (FarmEntry *)ps_malloc(PET_DEX_MAX * sizeof(FarmEntry));
  if (!entries) return false;
  SD_MMC.mkdir("/farm");
  migNow = p.savedEpoch();
  farmRecoverTmp();  // antes de leer /farm: una ficha que se quedo a medio cambiar
  File dir = SD_MMC.open("/farm");
  if (!dir) return false;
  static uint8_t shiny[PET_DEX_BYTES];  // las shiny de la granja, para la Pokedex (farmLoaded)
  memset(shiny, 0, sizeof(shiny));
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    char path[32];
    snprintf(path, sizeof(path), "/farm/%s", f.name());
    f.close();
    PetRec r;
    if (!readRec(path, r)) continue;
    if (fRecMigrada) writeRec(path, r);  // ficha de antes del XP: se reescribe ya con el XP (si falla, se vuelve a migrar)
    indexPut(entryOf(r));
    setBit(p, r.speciesId, true);
    if (r.shiny) shiny[(r.speciesId - 1) >> 3] |= (uint8_t)(1 << ((r.speciesId - 1) & 7));
  }
  dir.close();
  Serial.printf("granja: %d\n", count);
  p.farmLoaded(shiny);  // una copia restaurada mas vieja que la granja (issue #20)
  loadOk = true;
  return true;
}

int farmCount() { return count; }

static bool allowOver = false;
bool farmFull() { return count >= FARM_MAX; }
void farmSetAllowOver(bool on) { allowOver = on; }

const FarmEntry &farmAt(int i) { return entries[i]; }

bool farmPut(Pet &p, const PetRec &r) {
  if (!sdReady || r.speciesId < 1 || r.speciesId > PET_DEX_MAX) return false;
  if (!allowOver && count >= FARM_MAX && !p.inFarm(r.speciesId)) return false;  // 9.A: una especie nueva con la granja llena; el que ya esta se puede reemplazar
  char path[32];
  farmPath(path, sizeof(path), r.speciesId);
  if (!writeRec(path, r)) return false;  // el que hubiera de esta especie sigue como estaba
  indexPut(entryOf(r));
  setBit(p, r.speciesId, true);
  return true;
}

bool farmPeek(int16_t dex, PetRec &out) {
  if (!sdReady || dex < 1 || dex > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), dex);
  return readRec(path, out);
}

bool farmTake(Pet &p, int16_t dex, PetRec &out) {
  if (!sdReady || dex < 1 || dex > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), dex);
  if (!readRec(path, out)) return false;
  SD_MMC.remove(path);
  indexDel(dex);
  setBit(p, dex, false);
  return true;
}
