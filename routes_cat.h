#pragma once
// 10.B (docs/battle/fase10/F10-B-VARIAS-ROTAS.md): catalogo de rotas con ID estable, independiente de la
// pantalla. Region -> faixas de nivel -> varias rotas. El progreso de cada rota va por ID, nunca por el
// indice de una lista. Logica pura (testada en test/test_routes_cat.cpp).
#include <stdint.h>
#include <stddef.h>
#include "regions.h"  // REGION_COUNT

// IDs 0..REGION_COUNT-1 = la trilha de siempre de cada region ("legada": su progreso sigue en
// IdleState.trail[region], el de la ruta automatica). IDs desde ROUTE_ID_EXTRA = rutas nuevas, con progreso
// propio en RouteProg. Un ID jamas cambia de significado ni se reusa.
constexpr uint8_t ROUTE_ID_EXTRA = 16;
constexpr uint8_t ROUTE_EXTRA_N = 8;  // espacio de progreso (el piloto usa 5; las otras regiones, mas adelante)
constexpr uint8_t ROUTE_BANDS = 2, ROUTE_PER_BAND = 3;

struct RouteDef {
  uint8_t id;
  uint8_t region;
  uint8_t band;     // faixa de nivel 0..ROUTE_BANDS-1
  int8_t biome;     // terreno = bioma de los rivales (dex.h: 0 pradera 1 playa 2 bosque 3 volcan 4 montana 5 nieve); -1 = todos
  int8_t favItem;   // recompensa: item de preferencia del nodo de item (0..3 = IDLE_ITEM_ID); -1 = la de siempre
  uint8_t nameIdx;  // 0..5: S_RN_0 + nameIdx (i18n)
  int8_t foeAdj;    // niveles extra de los rivales (equilibrio medido con test/sim_routes.sh)
};

// Kanto (piloto): la faixa 0 = la trilha legada + Bosque + Playa; la faixa 1 = Montana + Volcan + Campo (la nieve de Kanto tiene 1 sola especie: no sirve de terreno).
static const RouteDef ROUTE_CAT[] = {
    {0, 0, 0, -1, -1, 0, 0},
    {16, 0, 0, 2, 0, 1, 9},
    {17, 0, 0, 1, 1, 2, 1},
    {18, 0, 1, 4, 2, 3, 0},
    {19, 0, 1, 3, 3, 4, 1},
    {20, 0, 1, 0, 0, 5, 6},
};
constexpr int ROUTE_CAT_N = (int)(sizeof(ROUTE_CAT) / sizeof(ROUTE_CAT[0]));

// nivel medio del equipo que pide cada faixa (la faixa 0 siempre esta abierta)
static inline uint8_t routeBandMinLv(uint8_t band) { return band == 0 ? 1 : 20; }

static inline bool routeIsLegacy(uint8_t id) { return id < REGION_COUNT; }

static inline const RouteDef *routeById(uint8_t id) {
  for (int i = 0; i < ROUTE_CAT_N; ++i)
    if (ROUTE_CAT[i].id == id) return &ROUTE_CAT[i];
  return nullptr;
}

// cuantas rutas tiene una region (0 = sin catalogo: solo su trilha de siempre)
static inline int routeCount(uint8_t region) {
  int n = 0;
  for (int i = 0; i < ROUTE_CAT_N; ++i) n += ROUTE_CAT[i].region == region;
  return n;
}

// la rota k de la faixa b de la region (en el orden del catalogo); nullptr si no existe
static inline const RouteDef *routeAt(uint8_t region, uint8_t band, int k) {
  for (int i = 0; i < ROUTE_CAT_N; ++i)
    if (ROUTE_CAT[i].region == region && ROUTE_CAT[i].band == band && k-- == 0) return &ROUTE_CAT[i];
  return nullptr;
}

// progreso de las rutas nuevas (NVS "tpidle" clave "rp"): mismo formato que IdleState.trail (nibble bajo = nodo,
// alto = vuelta); itemDone = bit por ruta nueva (id - ROUTE_ID_EXTRA)
struct RouteProg {
  uint8_t trail[ROUTE_EXTRA_N];
  uint8_t itemDone;
};

static inline bool routeProgValid(const RouteProg &p, uint8_t trailLen) {
  for (int i = 0; i < ROUTE_EXTRA_N; ++i)
    if ((p.trail[i] & 15) >= trailLen) return false;
  return true;
}
