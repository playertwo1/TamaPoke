#pragma once
// Lista da Fazenda (farm_ui_list.ino): ordem das linhas. Logica pura, testada em test/test_farm_list.cpp.
#include <ctype.h>
#include <stdint.h>

enum : uint8_t { FL_LEVEL = 0, FL_NAME, FL_TYPE, FL_FAV, FL_SORTS };
constexpr int FL_ROWS = 5;

struct FlItem {
  const char *name;
  int16_t dex;
  int16_t idx;    // indice na fazenda; -1 = o companheiro
  uint8_t lv, type;
  bool fav;
};

static inline int flNameCmp(const char *a, const char *b) {
  for (; *a && tolower((uint8_t)*a) == tolower((uint8_t)*b); ++a, ++b) {}
  return tolower((uint8_t)*a) - tolower((uint8_t)*b);
}

// <0 se a vem antes. Nivel: do maior; nome: A-Z; tipo e favoritos: o grupo e, dentro dele, do maior nivel.
// Empate final pela dex, para a ordem nunca pular.
static inline int flCmp(const FlItem &a, const FlItem &b, uint8_t sort) {
  int c = 0;
  if (sort == FL_NAME) c = flNameCmp(a.name, b.name);
  else if (sort == FL_TYPE) c = (int)a.type - b.type;
  else if (sort == FL_FAV) c = (int)b.fav - a.fav;
  if (!c) c = (int)b.lv - a.lv;
  return c ? c : (int)a.dex - b.dex;
}

static inline void flSort(FlItem *v, int n, uint8_t sort) {
  for (int i = 1; i < n; ++i) {
    const FlItem it = v[i];
    int j = i;
    for (; j > 0 && flCmp(it, v[j - 1], sort) < 0; --j) v[j] = v[j - 1];
    v[j] = it;
  }
}

static inline int flPages(int n) { return n > 0 ? (n + FL_ROWS - 1) / FL_ROWS : 1; }
