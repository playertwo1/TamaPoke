#include "png.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <zlib.h>

static void put32(std::vector<uint8_t> &v, uint32_t x) {
  v.push_back((uint8_t)(x >> 24)); v.push_back((uint8_t)(x >> 16)); v.push_back((uint8_t)(x >> 8)); v.push_back((uint8_t)x);
}
static bool chunk(FILE *f, const char *type, const std::vector<uint8_t> &data) {
  std::vector<uint8_t> hdr;
  put32(hdr, (uint32_t)data.size());
  fwrite(hdr.data(), 1, 4, f);
  fwrite(type, 1, 4, f);
  if (!data.empty()) fwrite(data.data(), 1, data.size(), f);
  uLong crc = crc32(0, (const Bytef *)type, 4);
  if (!data.empty()) crc = crc32(crc, data.data(), (uInt)data.size());
  std::vector<uint8_t> tail;
  put32(tail, (uint32_t)crc);
  fwrite(tail.data(), 1, 4, f);
  return true;
}

bool pngWriteRgb565(const char *path, const uint16_t *fb, int w, int h) {
  std::vector<uint8_t> raw;
  raw.reserve((size_t)(w * 3 + 1) * h);
  for (int y = 0; y < h; y++) {
    raw.push_back(0);  // filtro "ninguno"
    for (int x = 0; x < w; x++) {
      uint16_t p = fb[(size_t)y * w + x];
      uint8_t r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
      raw.push_back((uint8_t)((r << 3) | (r >> 2)));
      raw.push_back((uint8_t)((g << 2) | (g >> 4)));
      raw.push_back((uint8_t)((b << 3) | (b >> 2)));
    }
  }
  uLongf cap = compressBound((uLong)raw.size());
  std::vector<uint8_t> comp(cap);
  if (compress2(comp.data(), &cap, raw.data(), (uLong)raw.size(), 9) != Z_OK) return false;
  comp.resize(cap);
  FILE *f = fopen(path, "wb");
  if (!f) return false;
  static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  fwrite(sig, 1, 8, f);
  std::vector<uint8_t> ihdr;
  put32(ihdr, (uint32_t)w); put32(ihdr, (uint32_t)h);
  ihdr.push_back(8); ihdr.push_back(2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
  chunk(f, "IHDR", ihdr);
  chunk(f, "IDAT", comp);
  chunk(f, "IEND", std::vector<uint8_t>());
  fclose(f);
  return true;
}
