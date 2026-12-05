#pragma once
// Fase 10.A: el equipo de las Rotas. Logica pura: resolver el equipo (automatico o elegido por el dueño) sobre la lista de
// la granja. El equipo elegido guarda la ESPECIE de la ficha (la ficha de la granja es un archivo por especie: no la posicion).
#include <stdint.h>

struct RtCand { int16_t dex; uint16_t lv; bool fav; };  // un bicho de la granja (en el orden de la lista)

// hay equipo elegido (alguna ranura con especie); si no, automatico
static inline bool rtIsManual(const int16_t manual[2]) { return manual[0] > 0 || manual[1] > 0; }

// Resuelve el equipo: pick[0..1] = indices en c[] (-1 = vacio); devuelve cuantos hay. missing = ranuras elegidas que ya no estan
// en la granja (se quedan vacias a proposito: no se rellena en silencio). partner = especie del companero (no se repite).
static inline int rtResolve(const int16_t manual[2], const RtCand *c, int n, int16_t partner, int pick[2], uint8_t *missing = nullptr) {
  pick[0] = pick[1] = -1;
  int got = 0;
  uint8_t miss = 0;
  if (rtIsManual(manual)) {
    for (int k = 0; k < 2; ++k) {
      const int16_t d = manual[k];
      if (d < 1 || d == partner || (k == 1 && d == manual[0])) continue;  // vacia, repite al companero o a la otra ranura
      int at = -1;
      for (int i = 0; i < n && at < 0; ++i)
        if (c[i].dex == d) at = i;
      if (at < 0) ++miss;
      else pick[got++] = at;
    }
  } else {  // automatico (como siempre): favoritos primero, luego los de mas nivel
    for (int i = 0; i < n && got < 2; ++i)
      if (c[i].fav) pick[got++] = i;
    while (got < 2) {
      int best = -1, bestLv = -1;
      for (int i = 0; i < n; ++i) {
        if (i == pick[0] || i == pick[1]) continue;
        if (c[i].lv > bestLv) { best = i; bestLv = c[i].lv; }
      }
      if (best < 0) break;
      pick[got++] = best;
    }
  }
  if (missing) *missing = miss;
  return got;
}
