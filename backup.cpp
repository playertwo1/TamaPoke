#include "backup.h"
#include "backup_logic.h"
#include "sdmon.h"
#include "pet.h"
#include <Arduino.h>
#include <FS.h>
#include <SD_MMC.h>
#include <nvs.h>
#include <nvs_flash.h>

// formato: "TPBK", u8 version, u32 hora, u16 n entradas; y por entrada:
// u8 espacio, u8 tipo (nvs_type_t), u8 largo de la clave, clave, u16 largo, datos
#define BK_PATH "/backup.bin"
#define BK_TMP "/backup.tmp"
// "link": numero de jugador y amigos de "Meet" (al final: las copias viejas siguen valiendo)
// "tpteam": el trio inicial y los reclutas de la ruta (al final: las copias viejas siguen valiendo)
// "tpidle": la ruta de las luchas idle (al final: las copias viejas siguen valiendo)
static const char *const NS[] = { "tamapoke", "chess", "fest", "link", "mail", "tpidle", "tpteam" };  // link y mail: ya sin uso (los indices no se mueven)
#define NS_COUNT 7
static_assert(NS_COUNT == BK_NS_COUNT, "NS_COUNT diverge de BK_NS_COUNT");
static_assert(BK_NVS_U8 == (uint8_t)NVS_TYPE_U8 && BK_NVS_I8 == (uint8_t)NVS_TYPE_I8 &&
              BK_NVS_U16 == (uint8_t)NVS_TYPE_U16 && BK_NVS_I16 == (uint8_t)NVS_TYPE_I16 &&
              BK_NVS_U32 == (uint8_t)NVS_TYPE_U32 && BK_NVS_I32 == (uint8_t)NVS_TYPE_I32 &&
              BK_NVS_U64 == (uint8_t)NVS_TYPE_U64 && BK_NVS_I64 == (uint8_t)NVS_TYPE_I64 &&
              BK_NVS_STR == (uint8_t)NVS_TYPE_STR && BK_NVS_BLOB == (uint8_t)NVS_TYPE_BLOB,
              "constantes BK_NVS_* divergem de nvs_type_t");

// limite maximo de /backup.bin: cabecera (11) + 256 entradas * (5 + 15) + 8192 bytes de datos
static const size_t BK_FILE_CAP = 11 + BK_ENT_CAP * 20 + BK_DATA_CAP;

static bool put(File &f, const void *d, size_t n) { return f.write((const uint8_t *)d, n) == n; }
static bool get(File &f, void *d, size_t n) { return f.read((uint8_t *)d, n) == (int)n; }

// lee el valor de una entrada a buf (hasta cap): largo, 0 si falla
static size_t readValue(nvs_handle_t h, const char *key, nvs_type_t t, uint8_t *buf, size_t cap) {
  size_t n = cap;
  switch (t) {
    case NVS_TYPE_U8: return nvs_get_u8(h, key, (uint8_t *)buf) == ESP_OK ? 1 : 0;
    case NVS_TYPE_I8: return nvs_get_i8(h, key, (int8_t *)buf) == ESP_OK ? 1 : 0;
    case NVS_TYPE_U16: return nvs_get_u16(h, key, (uint16_t *)buf) == ESP_OK ? 2 : 0;
    case NVS_TYPE_I16: return nvs_get_i16(h, key, (int16_t *)buf) == ESP_OK ? 2 : 0;
    case NVS_TYPE_U32: return nvs_get_u32(h, key, (uint32_t *)buf) == ESP_OK ? 4 : 0;
    case NVS_TYPE_I32: return nvs_get_i32(h, key, (int32_t *)buf) == ESP_OK ? 4 : 0;
    case NVS_TYPE_U64: return nvs_get_u64(h, key, (uint64_t *)buf) == ESP_OK ? 8 : 0;
    case NVS_TYPE_I64: return nvs_get_i64(h, key, (int64_t *)buf) == ESP_OK ? 8 : 0;
    case NVS_TYPE_STR: return nvs_get_str(h, key, (char *)buf, &n) == ESP_OK ? n : 0;  // con el 0 final
    case NVS_TYPE_BLOB: return nvs_get_blob(h, key, buf, &n) == ESP_OK ? n : 0;
    default: return 0;
  }
}

static esp_err_t writeValue(nvs_handle_t h, const char *key, nvs_type_t t, const uint8_t *b, size_t n) {
  switch (t) {
    case NVS_TYPE_U8: return nvs_set_u8(h, key, *(const uint8_t *)b);
    case NVS_TYPE_I8: return nvs_set_i8(h, key, *(const int8_t *)b);
    case NVS_TYPE_U16: return nvs_set_u16(h, key, *(const uint16_t *)b);
    case NVS_TYPE_I16: return nvs_set_i16(h, key, *(const int16_t *)b);
    case NVS_TYPE_U32: return nvs_set_u32(h, key, *(const uint32_t *)b);
    case NVS_TYPE_I32: return nvs_set_i32(h, key, *(const int32_t *)b);
    case NVS_TYPE_U64: return nvs_set_u64(h, key, *(const uint64_t *)b);
    case NVS_TYPE_I64: return nvs_set_i64(h, key, *(const int64_t *)b);
    case NVS_TYPE_STR: return nvs_set_str(h, key, (const char *)b);
    case NVS_TYPE_BLOB: return nvs_set_blob(h, key, b, n);
    default: return ESP_ERR_INVALID_ARG;
  }
}

static bool openHeader(const char *path, File &f, uint32_t &epoch, uint16_t &count) {
  if (!sdReady) return false;
  f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  char mag[4];
  uint8_t ver;
  if (!get(f, mag, 4) || memcmp(mag, "TPBK", 4) || !get(f, &ver, 1) || ver != BK_VER || !get(f, &epoch, 4) ||
      !get(f, &count, 2)) {
    f.close();
    return false;
  }
  return true;
}

// una copia que se quedo a medio cambiar: se borro la vieja y la nueva no llego a renombrarse (un
// corte entre los dos pasos, o fallo el rename). La nueva ya estaba entera: el numero de entradas se
// escribe lo ultimo, asi que con count > 0 esta completa. Pasa a ser la copia; sin esto el menu no la
// veia y la siguiente copia automatica la borraba
static void recuperarTmp() {
  if (!sdReady || SD_MMC.exists(BK_PATH) || !SD_MMC.exists(BK_TMP)) return;
  File f;
  uint32_t epoch;
  uint16_t count;
  if (!openHeader(BK_TMP, f, epoch, count)) return;
  f.close();
  if (count > 0 && SD_MMC.rename(BK_TMP, BK_PATH)) Serial.println("copia: recuperada la que quedo a medio guardar");
}

// lee el fichero completo de backup a PSRAM (validacion previa antes de tocar NVS o fazenda)
static bool readBackupFile(uint8_t *&buf, size_t &size) {
  buf = nullptr;
  size = 0;
  if (!sdReady) return false;
  recuperarTmp();
  File f = SD_MMC.open(BK_PATH, FILE_READ);
  if (!f) return false;
  size_t sz = f.size();
  if (sz < 11 || sz > BK_FILE_CAP) {
    f.close();
    return false;
  }
  uint8_t *mem = (uint8_t *)ps_malloc(sz);
  if (!mem) {
    f.close();
    return false;
  }
  bool ok = f.read(mem, sz) == (int)sz;
  f.close();
  if (!ok) {
    free(mem);
    return false;
  }
  buf = mem;
  size = sz;
  return true;
}

bool backupSave(uint32_t wallEpoch) {
  if (!sdReady) return false;
  recuperarTmp();  // antes de borrar backup.tmp: podria ser la unica copia buena
  static uint8_t buf[1024];  // el blob mas grande es la pokedex (129 bytes) y la mochila
  SD_MMC.remove(BK_TMP);
  File f = SD_MMC.open(BK_TMP, FILE_WRITE);
  if (!f) return false;
  uint8_t ver = BK_VER;
  uint16_t count = 0;
  bool ok = put(f, "TPBK", 4) && put(f, &ver, 1) && put(f, &wallEpoch, 4) && put(f, &count, 2);
  for (uint8_t ns = 0; ns < NS_COUNT && ok; ns++) {
    nvs_handle_t h;
    if (nvs_open(NS[ns], NVS_READONLY, &h) != ESP_OK) {  // espacio aun sin crear
      continue;
    }
    nvs_iterator_t it = nullptr;
    esp_err_t e = nvs_entry_find(NVS_DEFAULT_PART_NAME, NS[ns], NVS_TYPE_ANY, &it);
    while (e == ESP_OK && ok) {
      nvs_entry_info_t info;
      nvs_entry_info(it, &info);
      size_t n = readValue(h, info.key, info.type, buf, sizeof(buf));
      if (n) {
        uint8_t t = (uint8_t)info.type, kl = (uint8_t)strlen(info.key);
        uint16_t len = (uint16_t)n;
        ok = put(f, &ns, 1) && put(f, &t, 1) && put(f, &kl, 1) && put(f, info.key, kl) && put(f, &len, 2) &&
             put(f, buf, n);
        count++;
      }
      e = nvs_entry_next(&it);
    }
    nvs_release_iterator(it);
    nvs_close(h);
  }
  if (ok) ok = f.seek(9) && put(f, &count, 2);  // el numero de entradas, ya sabido
  f.close();
  if (!ok || count == 0) {
    SD_MMC.remove(BK_TMP);
    return false;
  }
  SD_MMC.remove(BK_PATH);  // solo una copia: la nueva sustituye a la anterior
  ok = SD_MMC.rename(BK_TMP, BK_PATH);
  Serial.printf("copia: %u entradas %s\n", count, ok ? "guardada" : "FALLO");
  return ok;
}

bool backupInfo(uint32_t &wallEpoch) {
  uint8_t *raw = nullptr;
  size_t sz = 0;
  if (!readBackupFile(raw, sz)) return false;
  uint16_t count = 0;
  bool ok = bkParseBuffer(raw, sz, wallEpoch, count);
  free(raw);
  return ok;
}

bool backupPetRec(PetRec &r, uint32_t now) {
  uint8_t *raw = nullptr;
  size_t sz = 0;
  if (!readBackupFile(raw, sz)) return false;
  BkEntry *ents = (BkEntry *)ps_malloc(BK_ENT_CAP * sizeof(BkEntry));
  uint32_t epoch = 0;
  uint16_t count = 0;
  bool ok = ents && bkParseBuffer(raw, sz, epoch, count, ents, BK_ENT_CAP) &&
            bkExtractPetRec(raw, ents, count, r, now);
  free(ents);
  free(raw);
  return ok;
}

bool backupRestore() {
  uint8_t *raw = nullptr;
  size_t sz = 0;
  if (!readBackupFile(raw, sz)) return false;
  // se lee y valida entero antes de tocar nada: si el fichero esta roto, la partida actual sigue intacta
  BkEntry *ents = (BkEntry *)ps_malloc(BK_ENT_CAP * sizeof(BkEntry));
  uint32_t epoch = 0;
  uint16_t count = 0;
  bool ok = ents && bkParseBuffer(raw, sz, epoch, count, ents, BK_ENT_CAP);
  for (uint8_t ns = 0; ok && ns < NS_COUNT; ns++) {
    nvs_handle_t h;
    if (nvs_open(NS[ns], NVS_READWRITE, &h) != ESP_OK) {
      ok = false;
      break;
    }
    // cada paso se comprueba: si la NVS no deja escribir, no se da por restaurada (la pantalla no
    // reinicia y la partida de la RAM se vuelve a guardar). Se para ahi: lo que falta queda como estaba
    esp_err_t r = nvs_erase_all(h);
    for (uint16_t i = 0; r == ESP_OK && i < count; i++)
      if (ents[i].ns == ns) r = writeValue(h, ents[i].key, (nvs_type_t)ents[i].type, raw + ents[i].off, ents[i].len);
    if (r == ESP_OK) r = nvs_commit(h);
    nvs_close(h);
    if (r != ESP_OK) {
      Serial.printf("copia: no se pudo restaurar \"%s\": %s\n", NS[ns], esp_err_to_name(r));
      ok = false;
    }
  }
  free(ents);
  free(raw);
  if (ok) Serial.printf("copia restaurada: %u entradas\n", count);
  return ok;
}
