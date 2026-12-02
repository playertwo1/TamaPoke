#include "Arduino.h"
#include "Preferences.h"
#include "../../audio.h"
#include <map>
#include <vector>
#include <stdarg.h>

// ---------------- reloj falso ----------------
static uint32_t gMillis = 0;
uint32_t millis() { return gMillis; }
void mockSetMillis(uint32_t ms) { gMillis = ms; }
void mockAdvanceMillis(uint32_t ms) { gMillis += ms; }

// ---------------- random determinista ----------------
// LCG propio: reproducible entre plataformas (no depende de rand()).
static uint32_t gSeed = 12345;
static bool gForced = false;
static long gForcedValue = 0;

void randomSeed(unsigned long seed) { gSeed = seed ? (uint32_t)seed : 1; }
void mockForceRandom(long value) { gForced = true; gForcedValue = value; }
void mockClearForcedRandom() { gForced = false; }

static uint32_t nextRand() {
  gSeed = gSeed * 1664525u + 1013904223u;
  return gSeed >> 1;
}

long random(long howbig) {
  if (howbig <= 0) return 0;
  if (gForced) return gForcedValue < howbig ? gForcedValue : howbig - 1;
  return (long)(nextRand() % (uint32_t)howbig);
}

long random(long howsmall, long howbig) {
  if (howsmall >= howbig) return howsmall;
  return howsmall + random(howbig - howsmall);
}

// ---------------- Serial ----------------
MockSerial Serial;
static bool gQuiet = true;
void mockSerialSilence(bool quiet) { gQuiet = quiet; }

void (*mockSerialSink)(const char *s, size_t n) = nullptr;

int MockSerial::printf(const char *fmt, ...) {
  if (gQuiet) return 0;
  va_list ap;
  va_start(ap, fmt);
  int n;
  if (mockSerialSink) {
    char buf[1024];
    n = vsnprintf(buf, sizeof buf, fmt, ap);
    if (n > (int)sizeof buf - 1) n = (int)sizeof buf - 1;
    if (n > 0) mockSerialSink(buf, (size_t)n);
  } else {
    n = vprintf(fmt, ap);
  }
  va_end(ap);
  return n;
}
void MockSerial::print(const char *s) {
  if (gQuiet) return;
  if (mockSerialSink) mockSerialSink(s, strlen(s));
  else fputs(s, stdout);
}
void MockSerial::println(const char *s) { if (!gQuiet) printf("%s\n", s); }
void MockSerial::begin(unsigned long) {}

// ---------------- audio (stubs) ----------------
static bool gAudioOn = true;
// debiles: el simulador pone su propia version completa (sim/stubs.cpp)
__attribute__((weak)) void audioBegin() {}
__attribute__((weak)) void sfxPlay(uint8_t) {}
__attribute__((weak)) void audioSetEnabled(bool on) { gAudioOn = on; }
__attribute__((weak)) bool audioEnabled() { return gAudioOn; }

// ---------------- Preferences en memoria ----------------
typedef std::map<std::string, std::vector<uint8_t> > KV;
static std::map<std::string, KV> gStore;

static uint32_t gRev = 0;  // sube con cada cambio: el simulador guarda al archivo cuando cambia
uint32_t mockNvsRevision() { return gRev; }
void mockNvsReset() { gStore.clear(); gRev++; }
size_t mockNvsKeyCount(const char *ns) {
  std::map<std::string, KV>::iterator it = gStore.find(ns);
  return it == gStore.end() ? 0 : it->second.size();
}

bool Preferences::begin(const char *name, bool readOnly) {
  ns_ = name;
  ro_ = readOnly;
  open_ = true;
  return true;
}
void Preferences::end() { open_ = false; }
bool Preferences::clear() {
  if (!open_ || ro_) return false;
  gStore[ns_].clear();
  gRev++;
  return true;
}
bool Preferences::isKey(const char *key) {
  if (!open_) return false;
  KV &kv = gStore[ns_];
  return kv.find(key) != kv.end();
}
bool Preferences::remove(const char *key) {
  if (!open_ || ro_) return false;
  gRev++;
  return gStore[ns_].erase(key) > 0;
}

static size_t rawPut(std::map<std::string, KV> &store, const std::string &ns, bool open,
                     bool ro, const char *k, const void *v, size_t len) {
  if (!open || ro) return 0;
  const uint8_t *p = (const uint8_t *)v;
  store[ns][k].assign(p, p + len);
  gRev++;
  return len;
}

template <class T>
static size_t putScalar(std::map<std::string, KV> &store, const std::string &ns, bool open,
                        bool ro, const char *k, T v) {
  return rawPut(store, ns, open, ro, k, &v, sizeof(T));
}

template <class T>
static T getScalar(std::map<std::string, KV> &store, const std::string &ns, bool open,
                   const char *k, T def) {
  if (!open) return def;
  KV &kv = store[ns];
  KV::iterator it = kv.find(k);
  if (it == kv.end() || it->second.size() != sizeof(T)) return def;
  T out;
  memcpy(&out, &it->second[0], sizeof(T));
  return out;
}

size_t Preferences::putBool(const char *k, bool v)       { return putScalar(gStore, ns_, open_, ro_, k, (uint8_t)(v ? 1 : 0)); }
size_t Preferences::putUChar(const char *k, uint8_t v)   { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putChar(const char *k, int8_t v)     { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putShort(const char *k, int16_t v)   { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putUShort(const char *k, uint16_t v) { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putInt(const char *k, int32_t v)     { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putUInt(const char *k, uint32_t v)   { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putULong64(const char *k, uint64_t v) { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putBytes(const char *k, const void *v, size_t len) {
  return rawPut(gStore, ns_, open_, ro_, k, v, len);
}
size_t Preferences::putString(const char *k, const char *v) {
  return rawPut(gStore, ns_, open_, ro_, k, v, strlen(v) + 1);
}

bool Preferences::getBool(const char *k, bool def)         { return getScalar<uint8_t>(gStore, ns_, open_, k, def ? 1 : 0) != 0; }
uint8_t Preferences::getUChar(const char *k, uint8_t def)  { return getScalar(gStore, ns_, open_, k, def); }
int8_t Preferences::getChar(const char *k, int8_t def)     { return getScalar(gStore, ns_, open_, k, def); }
int16_t Preferences::getShort(const char *k, int16_t def)  { return getScalar(gStore, ns_, open_, k, def); }
uint16_t Preferences::getUShort(const char *k, uint16_t def){ return getScalar(gStore, ns_, open_, k, def); }
int32_t Preferences::getInt(const char *k, int32_t def)    { return getScalar(gStore, ns_, open_, k, def); }
uint32_t Preferences::getUInt(const char *k, uint32_t def) { return getScalar(gStore, ns_, open_, k, def); }
uint64_t Preferences::getULong64(const char *k, uint64_t def) { return getScalar(gStore, ns_, open_, k, def); }

size_t Preferences::getBytes(const char *k, void *buf, size_t maxLen) {
  if (!open_) return 0;
  KV &kv = gStore[ns_];
  KV::iterator it = kv.find(k);
  if (it == kv.end()) return 0;   // como la NVS real: deja el buffer intacto
  size_t n = it->second.size() < maxLen ? it->second.size() : maxLen;
  memcpy(buf, &it->second[0], n);
  return n;
}

size_t Preferences::getBytesLength(const char *k) {
  if (!open_) return 0;
  KV &kv = gStore[ns_];
  KV::iterator it = kv.find(k);
  return it == kv.end() ? 0 : it->second.size();
}

size_t Preferences::getString(const char *k, char *buf, size_t maxLen) {
  if (!open_ || maxLen == 0) return 0;
  KV &kv = gStore[ns_];
  KV::iterator it = kv.find(k);
  if (it == kv.end()) { buf[0] = 0; return 0; }
  size_t n = it->second.size() < maxLen ? it->second.size() : maxLen - 1;
  memcpy(buf, &it->second[0], n);
  buf[n < maxLen ? n : maxLen - 1] = 0;
  return strlen(buf);
}

// ---------------- persistencia en archivo (solo la usa el simulador de PC) ----------------
// formato: "TPNV1" | n_ns | { len nombre, nombre, n_claves | { len clave, clave, len dato, dato } }
static void wr32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static bool rd32(FILE *f, uint32_t &v) { return fread(&v, 4, 1, f) == 1; }
bool mockNvsSave(const char *path) {
  FILE *f = fopen(path, "wb");
  if (!f) return false;
  fwrite("TPNV1", 1, 5, f);
  wr32(f, (uint32_t)gStore.size());
  for (std::map<std::string, KV>::iterator n = gStore.begin(); n != gStore.end(); ++n) {
    wr32(f, (uint32_t)n->first.size());
    fwrite(n->first.data(), 1, n->first.size(), f);
    wr32(f, (uint32_t)n->second.size());
    for (KV::iterator k = n->second.begin(); k != n->second.end(); ++k) {
      wr32(f, (uint32_t)k->first.size());
      fwrite(k->first.data(), 1, k->first.size(), f);
      wr32(f, (uint32_t)k->second.size());
      if (!k->second.empty()) fwrite(&k->second[0], 1, k->second.size(), f);
    }
  }
  fclose(f);
  return true;
}
bool mockNvsLoad(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return false;
  char magic[5];
  uint32_t nns = 0;
  bool ok = fread(magic, 1, 5, f) == 5 && memcmp(magic, "TPNV1", 5) == 0 && rd32(f, nns);
  std::map<std::string, KV> in;
  for (uint32_t i = 0; ok && i < nns; i++) {
    uint32_t l, nk;
    ok = rd32(f, l) && l < 64;
    std::string name(l, 0);
    ok = ok && (l == 0 || fread(&name[0], 1, l, f) == l) && rd32(f, nk);
    for (uint32_t j = 0; ok && j < nk; j++) {
      uint32_t kl, dl;
      ok = rd32(f, kl) && kl < 64;
      std::string key(kl, 0);
      ok = ok && (kl == 0 || fread(&key[0], 1, kl, f) == kl) && rd32(f, dl) && dl < (1u << 20);
      std::vector<uint8_t> d(dl);
      ok = ok && (dl == 0 || fread(&d[0], 1, dl, f) == dl);
      if (ok) in[name][key] = d;
    }
  }
  fclose(f);
  if (ok) { gStore = in; gRev++; }
  return ok;
}
