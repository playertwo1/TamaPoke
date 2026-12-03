#pragma once
// Fundos de luta de arte (docs/arte/fundos/*.png): formato de runtime e ampliacao 2x, logica pura
// (test/test_battle_bg.cpp). Os ficheiros /mons/fightN.bin (N = BBG_*, battle_bg.h) os gera
// tools/make_fightbg.py e vao para a SD. O desenho e o cache em PSRAM estao em sdmon.cpp / gyms_bg.ino.
//
// Formato TPFB (little-endian), 42 + 240*240 bytes:
//   char[4] "TPFB", u16 w, u16 h, u8 colores (1..16), u8 0, u16 pal[16] RGB565, u8 idx[w*h]
// Indexado (57,6 KB em PSRAM, metade do RGB565); cada pixel vira 2x2 da tela de 480x480.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FB_W 240
#define FB_H 240
#define FB_COLORS 16
#define FB_HEAD (8 + 2 + FB_COLORS * 2)
#define FB_FILE_SIZE (FB_HEAD + FB_W * FB_H)

static inline void fbPath(uint8_t id, char *out, size_t cap) { snprintf(out, cap, "/mons/fight%u.bin", (unsigned)id); }

// cabecalho valido para a medida do ficheiro; devolve o numero de cores (0 = invalido)
static inline uint8_t fbHeadColors(const uint8_t *head, uint32_t fileSize) {
  if (memcmp(head, "TPFB", 4) != 0 || fileSize != FB_FILE_SIZE) return 0;
  uint16_t w, h;
  memcpy(&w, head + 4, 2);
  memcpy(&h, head + 6, 2);
  const uint8_t n = head[8];
  return (w == FB_W && h == FB_H && n >= 1 && n <= FB_COLORS) ? n : 0;
}

// todos os indices apontam para uma cor da paleta (um byte corrompido nao le fora dela)
static inline bool fbIndexesOk(const uint8_t *idx, uint32_t n, uint8_t colors) {
  for (uint32_t i = 0; i < n; i++)
    if (idx[i] >= colors) return false;
  return true;
}

// uma linha de 240 indices -> 2 linhas de 480 pixels RGB565 (nearest-neighbor, sem interpolar)
static inline void fbRow2x(const uint8_t *idx, const uint16_t *pal, uint16_t *out) {
  for (int x = 0; x < FB_W; x++) out[2 * x] = out[2 * x + 1] = pal[idx[x]];
  memcpy(out + 2 * FB_W, out, 2 * FB_W * sizeof(uint16_t));
}
