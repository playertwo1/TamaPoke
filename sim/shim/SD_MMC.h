// SD_MMC sobre una carpeta del PC: simSdRoot (por defecto "sdcard"; sim/main.cpp la fija con --sd).
#pragma once
#include "FS.h"

extern std::string simSdRoot;   // la SD "de verdad": solo se lee (tools/sdcard)
extern std::string simSdWrite;  // lo que escribe el juego (granja, fotos...): no ensucia el repo

class SDMMCFS : public fs::FS {
 public:
  void setPins(int, int, int, int = -1, int = -1, int = -1) {}
  bool begin(const char * = "/sdcard", bool = false, bool = false, int = 0, uint8_t = 0);
  void end() {}
  uint64_t cardSize() const { return 8ULL * 1024 * 1024 * 1024; }
  uint64_t totalBytes() const { return 8ULL * 1024 * 1024 * 1024; }
  uint64_t usedBytes() const { return 1ULL * 1024 * 1024 * 1024; }
 protected:
  const std::string &root() const override { return simSdRoot; }
  const std::string &wroot() const override { return simSdWrite; }
};
extern SDMMCFS SD_MMC;
