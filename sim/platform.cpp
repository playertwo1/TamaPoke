// Plataforma del simulador: lo que en la placa es hardware de ESP32 (I2C, tarjeta SD, tiempo,
// interrupciones) hecho con el PC. Preferences, millis() y random() vienen de test/shim/shim.cpp.
#include <Arduino.h>
#include <SD_MMC.h>
#include <TouchDrvCSTXXX.hpp>
#include <chrono>
#include <thread>
#include <filesystem>
#include <algorithm>
#include "pin_config.h"
#include "sim.h"

namespace stdfs = std::filesystem;

TwoWire Wire;
EspClass ESP;
SimPointer simPointer;
SDMMCFS SD_MMC;
std::string simSdRoot = "sdcard";
std::string simSdWrite = "sdsave";

// ---- tiempo: el simulador decide si delay() duerme de verdad o solo adelanta el reloj virtual ----
bool simRealtime = true;  // false: modo headless, el reloj es solo virtual y no se duerme
void simSleepHook(uint32_t) {}
void delay(uint32_t ms) {
  if (simRealtime) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
  else mockAdvanceMillis(ms);
}
void delayMicroseconds(uint32_t us) {
  if (simRealtime && us >= 1000) std::this_thread::sleep_for(std::chrono::microseconds(us));
}
uint32_t micros() { return millis() * 1000u; }
uint32_t esp_random() { return (uint32_t)random(0x7fffffff) ^ ((uint32_t)random(0x7fffffff) << 1); }

// ---- tactil: el "INT" baja mientras hay un dedo (el raton) ----
static void (*sTouchIsr)() = nullptr;
void attachInterrupt(int pin, void (*fn)(), int) {
  if (pin == TP_INT) sTouchIsr = fn;
}
void simTouchInterrupt() {
  if (sTouchIsr) sTouchIsr();
}
int digitalRead(int pin) { return (pin == TP_INT && simPointer.down) ? LOW : HIGH; }

// ---- FS / SD_MMC sobre una carpeta ----
namespace fs {
size_t File::H::size() const {
  if (dir) return 0;
  std::error_code ec;
  auto n = stdfs::file_size(real, ec);
  return ec ? 0 : (size_t)n;
}

std::string FS::under(const std::string &base, const char *p) const {
  std::string r = base;
  if (!p || !*p) return r;
  if (p[0] != '/') r += '/';
  r += p;
  while (r.size() > 1 && r.back() == '/') r.pop_back();
  return r;
}

std::string FS::real(const char *p, bool write) const {
  std::string w = under(wroot(), p);
  if (write) return w;
  std::error_code ec;
  return stdfs::exists(w, ec) ? w : under(root(), p);
}

static void listDir(const std::string &dir, std::vector<std::string> &names) {
  std::error_code ec;
  if (!stdfs::is_directory(dir, ec)) return;
  for (auto &e : stdfs::directory_iterator(dir, ec)) names.push_back(e.path().filename().string());
}

File FS::open(const char *path, const char *mode, bool create) {
  File f;
  std::error_code ec;
  if (!strcmp(mode, FILE_READ)) {
    std::string rp = real(path);
    if (stdfs::is_directory(rp, ec)) {
      f.h_ = std::make_shared<File::H>();
      f.h_->dir = true;
      f.h_->real = rp;
      f.h_->vpath = path;
      listDir(under(root(), path), f.h_->names);   // las dos carpetas, sin repetir
      listDir(under(wroot(), path), f.h_->names);
      std::sort(f.h_->names.begin(), f.h_->names.end());
      f.h_->names.erase(std::unique(f.h_->names.begin(), f.h_->names.end()), f.h_->names.end());
    } else {
      FILE *fp = fopen(rp.c_str(), "rb");
      if (!fp) return f;
      f.h_ = std::make_shared<File::H>();
      f.h_->fp = fp;
      f.h_->real = rp;
      f.h_->vpath = path;
    }
  } else {
    std::string rp = real(path, true);
    stdfs::create_directories(stdfs::path(rp).parent_path(), ec);
    FILE *fp = fopen(rp.c_str(), !strcmp(mode, FILE_APPEND) ? "ab" : "wb");
    if (!fp) return f;
    f.h_ = std::make_shared<File::H>();
    f.h_->fp = fp;
    f.h_->real = rp;
    f.h_->vpath = path;
  }
  std::string v = path ? path : "";
  size_t sl = v.find_last_of('/');
  f.h_->base = sl == std::string::npos ? v : v.substr(sl + 1);
  return f;
}

File File::openNextFile() {
  File out;
  if (!h_ || !h_->dir || h_->next >= h_->names.size()) return out;
  std::string n = h_->names[h_->next++];
  std::string vp = h_->vpath;
  if (vp.empty() || vp.back() != '/') vp += '/';
  vp += n;
  // se reabre por su ruta virtual para que valga la regla de lectura (wroot primero)
  out = ::SD_MMC.open(vp.c_str(), FILE_READ);
  return out;
}

bool FS::exists(const char *path) {
  std::error_code ec;
  return stdfs::exists(real(path), ec);
}
bool FS::remove(const char *path) {  // solo se borra lo que escribio el juego; la SD "de verdad" no se toca
  std::error_code ec;
  return stdfs::remove(real(path, true), ec);
}
bool FS::rename(const char *a, const char *b) {
  std::error_code ec;
  std::string to = real(b, true);
  stdfs::create_directories(stdfs::path(to).parent_path(), ec);
  stdfs::rename(real(a, true), to, ec);
  return !ec;
}
bool FS::mkdir(const char *path) {
  std::error_code ec;
  stdfs::create_directories(real(path, true), ec);
  return !ec;
}
bool FS::rmdir(const char *path) {
  std::error_code ec;
  return stdfs::remove(real(path, true), ec);
}
}  // namespace fs

bool SDMMCFS::begin(const char *, bool, bool, int, uint8_t) {
  std::error_code ec;
  stdfs::create_directories(simSdWrite, ec);
  return stdfs::is_directory(simSdWrite, ec);
}
