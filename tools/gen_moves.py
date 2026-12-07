#!/usr/bin/env python3
"""Genera battle_moves.h: los ~150 golpes curados (tools/moves_curated.json, de curate_moves.py) y que
aprende cada especie por nivel (PokeAPI pokemon_moves.csv, ultimo grupo de versiones donde la especie aparece).
Nombres en ingles y portugues (tools/moves_pt.json). Uso: python tools/gen_moves.py"""
import csv
import json
import unicodedata
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import gen_battle  # noqa: E402  (solo para SUPPORT: golpe de apoyo -> EFF_*)

CSV_DIR = ROOT / 'tools' / 'downloads' / 'pokeapi'
COUNT = 1025
# tipos de PokeAPI (type_id 1..18) -> orden del juego (TY_* de battle_data.h)
PA_TYPES = ('normal', 'fighting', 'flying', 'poison', 'ground', 'rock', 'bug', 'ghost', 'steel',
            'fire', 'water', 'grass', 'electric', 'psychic', 'ice', 'dragon', 'dark', 'fairy')
CAT = {'physical': 0, 'special': 1, 'status': 2}
HITS_BIT = {(2, 2): 16, (2, 5): 32}  # 10.E fatia 3: BMF_HITS_2 / BMF_HITS_2_5
DRAIN_BIT = 128  # 10.E fatia 5: BMF_DRAIN = cura 50 % del dano causado
SELF_BIT = 64  # 10.E fatia 4: BMF_SELF = el golpe cambia los atributos de quien lo lanza (tabla BSELF)
RECOIL_BIT = {25: 2, 33: 4, 50: 8}  # 10.E fatia 2: BMF_RECOIL_25/33/50
LEGACY_N = 162  # 10.E: los golpes con indice >= LEGACY_N (fatias nuevas) no cambian el relleno ni los conjuntos de antes
MIN_DANO = 2  # una especie con menos golpes de dano que esto recibe los de su tipo (nivel 1 y 15)
# 8.12: los golpes fuertes con recarga (curate_moves.py, al final de la lista) llevan el bit BMF_RECHARGE. Aprenden por nivel (CSV),
# salvo los tres de los iniciales, que en el CSV solo vienen por tutor/maquina/entreno: los finales de los iniciales (en la
# ultima version donde aparecen) los aprenden a TUTOR_NIVEL.
TUTOR_RECARGA = ('blast-burn', 'hydro-cannon', 'frenzy-plant')
TUTOR_METODOS = ('3', '4', '12')  # tutor, maquina, entreno (pokemon_move_methods.csv)
TUTOR_NIVEL = 50
# 8.13: golpes de apoyo de terreno -> EFF_ELECTRIC_TERRAIN..EFF_PSYCHIC_TERRAIN (31..34 en battle_data.h; el 30 queda libre).
# En Gen 9 varios aprendices clasicos por nivel (Gardevoir, Vileplume, Magneton, Sylveon, Indeedee...) pasaron el golpe
# a TM: conservamos el aprendizaje por nivel (metodo 1) de la ultima generacion oficial en que la especie lo tuvo.
TERRENO_EFF = {'electric-terrain': 31, 'grassy-terrain': 32, 'misty-terrain': 33, 'psychic-terrain': 34}


def load(name):
    with open(CSV_DIR / name, encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


def main():
    curated = json.load(open(ROOT / 'tools' / 'moves_curated.json', encoding='utf-8'))
    pt = json.load(open(ROOT / 'tools' / 'moves_pt.json', encoding='utf-8'))
    for m in curated:
        if m['identifier'] not in pt:
            raise SystemExit('falta nombre en portugues: ' + m['identifier'])
    idx = {m['id']: i for i, m in enumerate(curated)}
    eff_de = {}
    for eff, names in gen_battle.SUPPORT + gen_battle.NEW_SUPPORT:
        for n in names:
            eff_de.setdefault(n, eff)

    eff_de['scary-face'] = 9  # Intimidar (baja el Atq del rival) = el golpe que asusta
    eff_de.update(TERRENO_EFF)
    game_type = {t: i for i, t in enumerate(gen_battle.TYPES)}
    rows = []
    for m in curated:
        eff = eff_de.get(m['identifier'], 255) if (m['category'] == 'status' or m['identifier'] == 'fake-out') else 255
        rows.append((game_type[m['type']], CAT[m['category']], m['power'] or 0, m['accuracy'] or 0,
                     m['pp'], m['priority'], eff, (1 if m.get('recharge') else 0) | RECOIL_BIT.get(m.get('recoil', 0), 0) | HITS_BIT.get(tuple(m.get('hits', ())), 0) | (SELF_BIT if m.get('self') else 0) | (DRAIN_BIT if m.get('drain_fx') else 0)))

    # que aprende cada especie por nivel, en el ultimo grupo de versiones donde aparece
    por_vg = defaultdict(lambda: defaultdict(list))  # especie -> vg -> [(move_id, nivel)]
    tutor_id = {m['id'] for m in curated if m['identifier'] in TUTOR_RECARGA}
    terreno_id = {m['id'] for m in curated if m['identifier'] in TERRENO_EFF}
    terreno_lv = {}  # (especie, move_id) -> (vg, nivel): ultimo grupo de versiones donde lo aprendio por nivel
    tutor = defaultdict(set)  # especie -> golpes de recarga que le ensena el tutor (no cambian el grupo de versiones de arriba)
    for r in load('pokemon_moves.csv'):
        sp = int(r['pokemon_id'])
        if sp > COUNT:
            continue
        mid = int(r['move_id'])
        if r['pokemon_move_method_id'] == '1':
            vg = int(r['version_group_id'])
            lv = int(r['level'] or 0)
            por_vg[sp][vg].append((mid, lv))
            if mid in terreno_id:
                prev = terreno_lv.get((sp, mid))
                lv1 = max(lv, 1)
                if prev is None or vg > prev[0] or (vg == prev[0] and lv1 < prev[1]):
                    terreno_lv[(sp, mid)] = (vg, lv1)
        elif mid in tutor_id and r['pokemon_move_method_id'] in TUTOR_METODOS:
            tutor[sp].add(mid)
    tipos = defaultdict(dict)
    for r in load('pokemon_types.csv'):
        if int(r['pokemon_id']) <= COUNT:
            tipos[int(r['pokemon_id'])][int(r['slot'])] = PA_TYPES[int(r['type_id']) - 1]

    # golpes de dano por tipo, del mas flojo al mas fuerte (para el relleno)
    por_tipo = defaultdict(list)
    for m in curated[:LEGACY_N]:
        if m['category'] != 'status' and not m.get('recharge'):  # 8.12: el relleno de las especies sin golpes sigue igual
            por_tipo[m['type']].append(m)
    for t in por_tipo:
        por_tipo[t].sort(key=lambda m: (m['power'], m['id']))
    tackle = next(m for m in curated if m['identifier'] == 'tackle')

    aprende = {}
    rellenadas = 0
    for sp in range(1, COUNT + 1):
        vgs = por_vg.get(sp)
        lst = {}
        if vgs:
            for mid, lv in vgs[max(vgs)]:
                if mid in idx:
                    lv = max(lv, 1)
                    lst[mid] = min(lv, lst.get(mid, 255))
        for mid in sorted(tutor.get(sp, ())):  # 8.12: finales de los iniciales
            lst.setdefault(mid, TUTOR_NIVEL)
        for mid in sorted(terreno_id):  # 8.13: aprendices por nivel de terreno (ultima generacion en que lo tuvieron)
            if (sp, mid) in terreno_lv:
                lst.setdefault(mid, terreno_lv[(sp, mid)][1])
        dano = [mid for mid in lst if idx[mid] < LEGACY_N and curated[idx[mid]]['category'] != 'status' and not curated[idx[mid]].get('recharge')]
        if len(dano) < MIN_DANO:
            rellenadas += 1
            for t, nivel in zip((tipos[sp].get(1, 'normal'), tipos[sp].get(2) or tipos[sp].get(1, 'normal')), (1, 15)):
                cand = por_tipo.get(t) or [tackle]
                m = cand[0] if nivel == 1 else cand[len(cand) // 2]
                lst.setdefault(m['id'], nivel)
            if not any(idx[mid] < LEGACY_N and curated[idx[mid]]['category'] != 'status' for mid in lst):
                lst[tackle['id']] = 1
        aprende[sp] = sorted(((lv, idx[mid]) for mid, lv in lst.items()))

    start, flat = [], []
    for sp in range(1, COUNT + 1):
        start.append(len(flat))
        flat.extend(aprende[sp])
    start.append(len(flat))
    assert max(start) < 65536 and all(lv < 256 for lv, _ in flat)

    out = ['// GENERADO por tools/gen_moves.py - no editar',
           '#pragma once',
           '#include <stdint.h>',
           '',
           '// Golpes curados (tools/curate_moves.py) y lo que aprende cada especie por nivel. Como dex.h:',
           '// en el ESP32 las tablas static const ya van en flash, sin PROGMEM.',
           '#define BMOVE_COUNT %d' % len(curated),
           '#define BMOVE_SPECIES %d' % COUNT,
           '',
           '// type = TY_* de battle_data.h; cat: 0 fisico, 1 especial, 2 estado; power 0 si no daña;',
           '// acc 0 = no falla; prio = prioridad (-7..+5); eff = EFF_* de battle_data.h o 255 (ninguno);',
           '// fl = bits BMF_* (8.12: BMF_RECHARGE = golpe fuerte tras el que el Pokemon pierde la accion del turno siguiente).',
           'enum : uint8_t { BMF_RECHARGE = 1, BMF_RECOIL_25 = 2, BMF_RECOIL_33 = 4, BMF_RECOIL_50 = 8, BMF_HITS_2 = 16, BMF_HITS_2_5 = 32, BMF_SELF = 64, BMF_DRAIN = 128 };  // 10.E: recuo = 25/33/50 % del dano causado',
           'using BMoveId = uint16_t;',
           'struct BMove { uint8_t type, cat, power, acc, pp; int8_t prio; uint8_t eff, fl; };',
           'struct BSelfStage { BMoveId move; int8_t d[5]; };  // 10.E: estadio que gana/pierde quien lanza el golpe (Atq, Def, AtqEsp, DefEsp, Vel)',
           'struct BLearn { uint8_t level; BMoveId move; };  // move = indice en BMOVES',
           '',
           'static const BMove BMOVES[BMOVE_COUNT] = {']
    for m, r in zip(curated, rows):
        out.append('  { %d, %d, %d, %d, %d, %d, %d, %d },  // %d %s' % (*r, m['id'], m['identifier']))
    selfs = [(idx[m['id']], m['self']) for m in curated if m.get('self')]
    out += ['};', '', 'static const BSelfStage BSELF[%d] = {' % max(len(selfs), 1)]
    for i, ch in selfs:
        out.append('  { %d, { %s } },' % (i, ', '.join(str(ch.get(str(k), 0)) for k in range(5))))
    if not selfs:
        out.append('  { 0, { 0, 0, 0, 0, 0 } },')
    out += ['};', 'constexpr int BSELF_COUNT = %d;' % len(selfs)]
    out += ['', '// sin acentos: la fuente del juego es ASCII', 'static const char *const BMOVE_NAME_PT[BMOVE_COUNT] = {']
    out += ['  "%s",' % unicodedata.normalize('NFD', pt[m['identifier']]).encode('ascii', 'ignore').decode() for m in curated]
    out += ['};', '', '// Que aprende la especie dex (1..%d): BLEARN[BLEARN_START[dex-1] .. BLEARN_START[dex]), por nivel.' % COUNT,
            'static const uint16_t BLEARN_START[BMOVE_SPECIES + 1] = {']
    for i in range(0, len(start), 16):
        out.append('  ' + ', '.join(str(x) for x in start[i:i + 16]) + ',')
    out += ['};', '', 'static const BLearn BLEARN[%d] = {' % len(flat)]
    for i in range(0, len(flat), 8):
        out.append('  ' + ' '.join('{%d,%d},' % x for x in flat[i:i + 8]))
    out += ['};', '']
    (ROOT / 'battle_moves.h').write_text('\n'.join(out), encoding='utf-8', newline='\n')
    out_en = ['// GENERADO por tools/gen_moves.py - no editar',
              '#pragma once',
              '#include "../battle_moves.h"',
              '',
              'static const char *const BMOVE_NAME_EN[BMOVE_COUNT] = {']
    out_en += ['  "%s",' % m['name_en'] for m in curated]
    out_en += ['};', '']
    (ROOT / 'test' / 'battle_moves_en.h').write_text('\n'.join(out_en), encoding='utf-8', newline='\n')
    print('golpes %d, entradas de aprendizado %d (%d B), especies con relleno %d' % (
        len(curated), len(flat), len(flat) * 4 + len(start) * 2 + len(curated) * 8, rellenadas))


if __name__ == '__main__':
    main()
