#!/usr/bin/env python3
"""Genera routes_cat.h para las 9 regiones (F10-B.6, docs/battle/fase10/F10-B-VARIAS-ROTAS.md).

    python3 tools/gen_routes.py

Valida contra regions.h y dex.h que cada bioma no legado tenga >= 3 especies elegibles
en su region (no legendarias ni R_NONE), conserva intactos los IDs y ajustes de Kanto,
y asigna IDs estables 0..8 (legadas) y 16..60 (5 rutas nuevas por region).
"""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

# nameIdx para bioma 0..5 -> S_RN_0 + nameIdx
BIOME_NAME_IDX = {
    0: 5,  # Meadow -> Open Field
    1: 2,  # Beach -> Beach Walk
    2: 1,  # Forest -> Forest Path
    3: 4,  # Volcano -> Volcano Road
    4: 3,  # Mountain -> Mountain Pass
    5: 6,  # Snow -> Snowy Trail
}

REGION_NAMES = [
    'Kanto', 'Johto', 'Hoenn', 'Sinnoh', 'Unova', 'Kalos', 'Alola', 'Galar', 'Paldea',
]

# Por region: lista de 5 rutas nuevas (band 0: 2 rutas; band 1: 3 rutas)
# Cada entrada: (biome, favItem, foeAdj)
# Kanto (0) conserva exactamente los valores calibrados en F10-B.5.
REGION_ROUTES = {
    0: [(2, 0, 9), (1, 1, 1), (4, 2, 0), (3, 3, 1), (0, 0, 6)],
    1: [(2, 0, 7), (1, 1, 0), (4, 2, -1), (5, 3, 9), (0, 0, 6)],
    2: [(1, 1, 0), (2, 2, 14), (3, 3, 0), (4, 0, 0), (0, 1, 7)],
    3: [(0, 2, 4), (2, 3, 11), (4, 0, 3), (5, 1, 11), (1, 2, 0)],
    4: [(2, 3, 12), (0, 0, 5), (3, 1, 5), (1, 2, 0), (5, 3, 17)],
    5: [(2, 0, 13), (0, 1, 5), (1, 2, 0), (4, 3, 5), (3, 0, 5)],
    6: [(1, 1, 3), (2, 2, 5), (3, 3, 1), (4, 0, -1), (0, 1, 3)],
    7: [(0, 2, 3), (1, 3, 0), (2, 0, 7), (4, 1, 3), (5, 2, 18)],
    8: [(0, 3, 4), (1, 0, 0), (2, 1, 5), (3, 2, 3), (4, 3, 3)],
}


def load_regions():
    with open(os.path.join(ROOT, 'regions.h'), encoding='utf-8') as fh:
        return [(int(a), int(b)) for a, b in re.findall(r'\{\s*(\d+),\s*(\d+)\s*\}', fh.read())]


def load_dex():
    dex = {}
    pat = re.compile(
        r'\{\s*"[^"]+",\s*\d+,\s*\d+,\s*(\w+),\s*0x[0-9A-Fa-f]+,\s*'
        r'\d+,\s*\d+,\s*\d+,\s*\d+,\s*(\d+)\s*\},\s*//\s*(\d+)'
    )
    with open(os.path.join(ROOT, 'dex.h'), encoding='utf-8') as fh:
        for m in pat.finditer(fh.read()):
            dex[int(m.group(3))] = (m.group(1), int(m.group(2)))
    return dex


def validate(regions, dex):
    assert len(regions) == len(REGION_NAMES), f'Esperadas {len(REGION_NAMES)} regiones'
    for r, (lo, hi) in enumerate(regions):
        cnt = [0] * 6
        for d in range(lo, hi + 1):
            rar, bio = dex[d]
            if rar not in ('R_LEGENDARIO', 'R_NONE') and bio < 6:
                cnt[bio] += 1
        routes = REGION_ROUTES[r]
        assert len(routes) == 5, f'Region {r} debe tener 5 rutas nuevas'
        biomes = [b for b, _, _ in routes]
        assert len(set(biomes)) == 5, f'Region {r} repite bioma: {biomes}'
        for bio, fav, _ in routes:
            assert 0 <= fav <= 3, f'favItem invalido: {fav}'
            assert cnt[bio] >= 3, f'Region {r} ({REGION_NAMES[r]}) bioma {bio} solo tiene {cnt[bio]} especies'


def render(regions):
    extra_n = len(regions) * 5
    lines = [
        '#pragma once',
        '// GENERADO por tools/gen_routes.py - no editar a mano',
        '// 10.B (docs/battle/fase10/F10-B-VARIAS-ROTAS.md): catalogo de rotas con ID estable, independiente de la',
        '// pantalla. Region -> faixas de nivel -> varias rotas. El progreso de cada rota va por ID, nunca por el',
        '// indice de una lista. Logica pura (testada en test/test_routes_cat.cpp).',
        '#include <stdint.h>',
        '#include <stddef.h>',
        '#include "regions.h"  // REGION_COUNT',
        '',
        '// IDs 0..REGION_COUNT-1 = la trilha de siempre de cada region ("legada": su progreso sigue en',
        '// IdleState.trail[region], el de la ruta automatica). IDs desde ROUTE_ID_EXTRA = rutas nuevas, con progreso',
        '// propio en RouteProg. Un ID jamas cambia de significado ni se reusa.',
        'constexpr uint8_t ROUTE_ID_EXTRA = 16;',
        f'constexpr uint8_t ROUTE_EXTRA_N = {extra_n};  // {len(regions)} regiones x 5 rutas nuevas',
        'constexpr uint8_t ROUTE_ITEM_BYTES = (ROUTE_EXTRA_N + 7) / 8;',
        'constexpr uint8_t ROUTE_BANDS = 2, ROUTE_PER_BAND = 3;',
        '',
        'struct RouteDef {',
        '  uint8_t id;',
        '  uint8_t region;',
        '  uint8_t band;     // faixa de nivel 0..ROUTE_BANDS-1',
        '  int8_t biome;     // terreno = bioma de los rivales (dex.h: 0 pradera 1 playa 2 bosque 3 volcan 4 montana 5 nieve); -1 = todos',
        '  int8_t favItem;   // recompensa: item de preferencia del nodo de item (0..3 = IDLE_ITEM_ID); -1 = la de siempre',
        '  uint8_t nameIdx;  // 0..14: S_RN_0 + nameIdx (i18n)',
        '  int8_t foeAdj;    // niveles extra de los rivales (equilibrio medido con test/sim_routes.sh)',
        '};',
        '',
        'static const RouteDef ROUTE_CAT[] = {',
    ]
    for r in range(len(regions)):
        leg_name = 0 if r == 0 else 6 + r
        lines.append(f'    // {REGION_NAMES[r]}')
        lines.append(f'    {{{r}, {r}, 0, -1, -1, {leg_name}, 0}},')
        for j, (bio, fav, adj) in enumerate(REGION_ROUTES[r]):
            rid = 16 + r * 5 + j
            band = 0 if j < 2 else 1
            nidx = BIOME_NAME_IDX[bio]
            lines.append(f'    {{{rid}, {r}, {band}, {bio}, {fav}, {nidx}, {adj}}},')
    lines.extend([
        '};',
        'constexpr int ROUTE_CAT_N = (int)(sizeof(ROUTE_CAT) / sizeof(ROUTE_CAT[0]));',
        '',
        '// nivel medio del equipo que pide cada faixa (la faixa 0 siempre esta abierta)',
        'static inline uint8_t routeBandMinLv(uint8_t band) { return band == 0 ? 1 : 20; }',
        '',
        'static inline bool routeIsLegacy(uint8_t id) { return id < REGION_COUNT; }',
        '',
        'static inline const RouteDef *routeById(uint8_t id) {',
        '  for (int i = 0; i < ROUTE_CAT_N; ++i)',
        '    if (ROUTE_CAT[i].id == id) return &ROUTE_CAT[i];',
        '  return nullptr;',
        '}',
        '',
        '// cuantas rutas tiene una region (0 = sin catalogo: solo su trilha de siempre)',
        'static inline int routeCount(uint8_t region) {',
        '  int n = 0;',
        '  for (int i = 0; i < ROUTE_CAT_N; ++i) n += ROUTE_CAT[i].region == region;',
        '  return n;',
        '}',
        '',
        '// la rota k de la faixa b de la region (en el orden del catalogo); nullptr si no existe',
        'static inline const RouteDef *routeAt(uint8_t region, uint8_t band, int k) {',
        '  for (int i = 0; i < ROUTE_CAT_N; ++i)',
        '    if (ROUTE_CAT[i].region == region && ROUTE_CAT[i].band == band && k-- == 0) return &ROUTE_CAT[i];',
        '  return nullptr;',
        '}',
        '',
        '// progreso de las rutas nuevas (NVS "tpidle" clave "rp"): mismo formato que IdleState.trail (nibble bajo = nodo,',
        '// alto = vuelta); itemDone = bit por ruta nueva (id - ROUTE_ID_EXTRA)',
        'struct RouteProg {',
        '  uint8_t trail[ROUTE_EXTRA_N];',
        '  uint8_t itemDone[ROUTE_ITEM_BYTES];',
        '};',
        '',
        'static inline bool routeProgValid(const RouteProg &p, uint8_t trailLen) {',
        '  for (int i = 0; i < ROUTE_EXTRA_N; ++i)',
        '    if ((p.trail[i] & 15) >= trailLen) return false;',
        '  return true;',
        '}',
        '',
    ])
    return '\n'.join(lines)


def main():
    regions = load_regions()
    dex = load_dex()
    validate(regions, dex)
    out = os.path.join(ROOT, 'routes_cat.h')
    with open(out, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write(render(regions))
    print(f'Generado {out} ({len(regions)} regiones, {len(regions) * 6} rutas)')


if __name__ == '__main__':
    main()
