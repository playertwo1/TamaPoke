#pragma once
// 8.19 Fazenda viva: la logica pura de la escena (sin pantalla, sin Arduino): donde anda cada bicho de la
// pagina, cuando para y cuando sigue, hacia donde mira, que pagina toca y a quien se toco. El dibujo esta en
// farm_ui.ino (farmDrawBackground + farmDrawScene) y las pruebas en test/test_farm_scene.cpp.
// Todo es entero (posiciones en 1/16 de px) y el azar sale de un xorshift por bicho que solo avanza al decidir:
// la misma semilla y los mismos dt dan siempre el mismo paseo. Sin heap.
#include <stdint.h>

#define FS_PER_PAGE 10                   // maximo de bichos por pagina (y por tanto animados a la vez)
#define FS_FP 16                         // 1 px = 16 unidades
// el gramado por donde pisan (los PIES del bicho, px): bajo el horizonte y sobre la franja de botones (y >= 416)
#define FS_X0 48
#define FS_X1 432
#define FS_Y0 236
#define FS_Y1 398
#define FS_HALF_W 30                     // medio ancho de un bicho (px) para el toque y la separacion
#define FS_SPR_H 64                      // alto aprox. de un bicho dibujado (px) para el toque
#define FS_MIN_DX 44                     // separacion minima horizontal entre dos bichos (px)...
#define FS_MIN_DY 14                     // ...si ademas estan a menos de esto en vertical
#define FS_STROLL 120                    // hasta donde elige ir de una vez (px)
#define FS_DT_MAX 300                    // un hueco largo (otra pantalla) no es un salto

struct FsMover {
  int32_t x, y;        // pies, 1/16 px
  int32_t tx, ty;      // destino
  int32_t timer;       // ms que le quedan parado
  uint32_t rng;        // xorshift32 propio (nunca 0)
  uint16_t speed;      // 1/16 px por segundo
  uint8_t walking;     // 1 = andando hacia (tx, ty)
  int8_t dir;          // -1 mira a la izquierda, +1 a la derecha
};

static inline uint32_t fsRand(FsMover &m) {
  uint32_t v = m.rng;
  v ^= v << 13;
  v ^= v >> 17;
  v ^= v << 5;
  m.rng = v ? v : 0x9E3779B9u;
  return m.rng;
}

static inline int32_t fsClampI(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline int32_t fsAbs(int32_t v) { return v < 0 ? -v : v; }

// ---------- paginas ----------
static inline int fsPages(int total) { return total > 0 ? (total + FS_PER_PAGE - 1) / FS_PER_PAGE : 1; }
static inline int fsPageFirst(int page) { return page * FS_PER_PAGE; }
// cuantos hay en esa pagina (0 si la pagina no existe)
static inline int fsPageCount(int total, int page) {
  int n = total - fsPageFirst(page);
  return n < 0 ? 0 : n > FS_PER_PAGE ? FS_PER_PAGE : n;
}

// ---------- movimiento ----------
static inline void fsPlace(FsMover &m, int px, int py) {
  m.x = fsClampI(px, FS_X0, FS_X1) * FS_FP;
  m.y = fsClampI(py, FS_Y0, FS_Y1) * FS_FP;
}

// el bicho i de n: arranca repartido en dos filas (no apilados), con algo de azar, y parado un rato
static inline void fsInit(FsMover &m, int i, int n, uint32_t seed) {
  m.rng = seed * 2246822519u + (uint32_t)(i + 1) * 2654435761u + 1u;  // semillas contiguas dan paseos distintos
  for (int k = 0; k < 4; k++) fsRand(m);
  int rows = n > 5 ? 2 : 1, perRow = (n + rows - 1) / rows;
  int row = i / perRow, col = i % perRow;
  int w = FS_X1 - FS_X0;
  int px = FS_X0 + w * (2 * col + 1 + (row & 1)) / (2 * perRow + 1) + (int)(fsRand(m) % 21) - 10;
  int py = rows == 1 ? (FS_Y0 + FS_Y1) / 2 : FS_Y0 + (FS_Y1 - FS_Y0) * (row * 2 + 1) / 4;
  py += (int)(fsRand(m) % 21) - 10;
  fsPlace(m, px, py);
  m.tx = m.x;
  m.ty = m.y;
  m.walking = 0;
  m.dir = (fsRand(m) & 1) ? 1 : -1;
  m.speed = 0;
  m.timer = 200 + (int32_t)(fsRand(m) % 1800);  // no arrancan todos a la vez
}

// elige el siguiente destino: 3 candidatos cerca; gana el mas lejos del resto de bichos
static inline void fsPick(FsMover *a, int n, int i) {
  FsMover &m = a[i];
  int32_t bestX = m.x, bestY = m.y, bestScore = -1;
  for (int c = 0; c < 3; c++) {
    int32_t cx = fsClampI(m.x + ((int32_t)(fsRand(m) % (2 * FS_STROLL + 1)) - FS_STROLL) * FS_FP, FS_X0 * FS_FP, FS_X1 * FS_FP);
    int32_t cy = fsClampI(m.y + ((int32_t)(fsRand(m) % (FS_STROLL + 1)) - FS_STROLL / 2) * FS_FP, FS_Y0 * FS_FP, FS_Y1 * FS_FP);
    int32_t score = 1 << 30;
    for (int j = 0; j < n; j++) {
      if (j == i) continue;
      int32_t d = fsAbs(cx - a[j].x) + fsAbs(cy - a[j].y) * 3;  // pesa mas lo vertical: filas distintas se ven bien
      if (d < score) score = d;
    }
    if (n == 1) score = fsAbs(cx - m.x) + fsAbs(cy - m.y);       // solo: que se mueva un buen trozo
    if (score > bestScore) { bestScore = score; bestX = cx; bestY = cy; }
  }
  m.tx = bestX;
  m.ty = bestY;
  m.speed = (uint16_t)((14 + fsRand(m) % 13) * FS_FP);           // 14..26 px/s
  m.walking = 1;
  int32_t dx = m.tx - m.x;
  if (fsAbs(dx) > 2 * FS_FP) m.dir = dx > 0 ? 1 : -1;
}

// avanza dtMs: a los parados se les gasta el rato; a los que andan, los pasos. Despues se separan y se encierran en el gramado
static inline void fsStep(FsMover *a, int n, uint32_t dtMs) {
  if (dtMs > FS_DT_MAX) dtMs = FS_DT_MAX;
  for (int i = 0; i < n; i++) {
    FsMover &m = a[i];
    if (!m.walking) {
      m.timer -= (int32_t)dtMs;
      if (m.timer <= 0) fsPick(a, n, i);
      continue;
    }
    int32_t dx = m.tx - m.x, dy = m.ty - m.y;
    int32_t ax = fsAbs(dx), ay = fsAbs(dy);
    int32_t dist = ax > ay ? ax + ay / 2 : ay + ax / 2;       // norma aproximada
    int32_t step = (int32_t)((uint64_t)m.speed * dtMs / 1000);
    if (step < 1) step = 1;
    if (dist <= step) {
      m.x = m.tx;
      m.y = m.ty;
      m.walking = 0;
      m.timer = 700 + (int32_t)(fsRand(m) % 3300);             // se queda 0,7 a 4 s
      continue;
    }
    m.x += (int32_t)((int64_t)dx * step / dist);
    m.y += (int32_t)((int64_t)dy * step / dist);
    if (ax > 2 * FS_FP) m.dir = dx > 0 ? 1 : -1;
  }
  // separacion suave: si dos se pisan (casi mismo sitio) se apartan un poco en horizontal
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++) {
      int32_t dx = a[j].x - a[i].x, dy = fsAbs(a[j].y - a[i].y);
      if (fsAbs(dx) < FS_MIN_DX * FS_FP && dy < FS_MIN_DY * FS_FP) {
        int32_t push = 1 * FS_FP;
        if (dx >= 0) { a[i].x -= push; a[j].x += push; }
        else { a[i].x += push; a[j].x -= push; }
      }
    }
  for (int i = 0; i < n; i++) {
    a[i].x = fsClampI(a[i].x, FS_X0 * FS_FP, FS_X1 * FS_FP);
    a[i].y = fsClampI(a[i].y, FS_Y0 * FS_FP, FS_Y1 * FS_FP);
  }
}

// salto del paso (px hacia arriba) segun el reloj: 0 parado; andando, un rebote de 4 tiempos
static inline int fsBob(const FsMover &m, int i, uint32_t nowMs) {
  if (!m.walking) return 0;
  static const int8_t HOP[4] = { 0, 3, 5, 3 };
  return HOP[((nowMs / 110) + (uint32_t)i) & 3];
}

// ---------- dibujo y toque ----------
// orden de dibujo: del fondo al frente (y mayor, delante). order[] recibe los indices de a[0..n)
static inline void fsDrawOrder(const FsMover *a, int n, uint8_t *order) {
  for (int i = 0; i < n; i++) order[i] = (uint8_t)i;
  for (int i = 1; i < n; i++) {  // insercion: n <= FS_PER_PAGE
    uint8_t v = order[i];
    int j = i - 1;
    while (j >= 0 && a[order[j]].y > a[v].y) { order[j + 1] = order[j]; j--; }
    order[j + 1] = v;
  }
}

// a quien se toco en (px, py): el de delante si se solapan; -1 = ninguno. Caja: FS_HALF_W a cada lado, de los
// pies hacia arriba FS_SPR_H (con un margen de 8 px por debajo para la sombra)
static inline int fsHit(const FsMover *a, int n, int px, int py) {
  int best = -1;
  int32_t bestY = -1;
  for (int i = 0; i < n; i++) {
    int x = a[i].x / FS_FP, y = a[i].y / FS_FP;
    if (px < x - FS_HALF_W || px > x + FS_HALF_W || py < y - FS_SPR_H || py > y + 8) continue;
    if (a[i].y > bestY) { bestY = a[i].y; best = i; }
  }
  return best;
}
