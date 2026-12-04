#!/usr/bin/env python3
"""Genera gyms.h (lideres de gimnasio, medallas y equipos de las 9 regiones, y sus ligas)
desde tools/gyms_data.json.

    python3 tools/gen_gyms.py

El JSON: {"regions": [{"region", "gyms": [8 x {leader_en, city_en, type, badge_en,
team: [3 numeros de pokedex]}], "elite_four": [4 x {name_en, type, team}], "champion":
{name_en, type, team}}]} en el orden de las regiones del juego (Kanto ... Paldea). Los
equipos salen del anime (o, si no, del juego). Los nombres en los demas idiomas van al
lado (leader_pt, city_pt, badge_pt): solo los oficiales de los juegos de ese
idioma; el que falta (o es como el ingles) sale en ingles.

Fase 7.12a: ademas de gyms.h genera los equipos rivales explicitos (4 golpes, pasiva, objeto
que lleva y baya de cada uno de los 351 Pokemon de los 117 lideres):

    gyms_plans.h                    la tabla RIVAL_PLANS que lee el juego (battle_rival.h)
    tools/gyms_plans.json           lo mismo, en claro (lo compara test/test_rivals.cpp)
    docs/battle/lideres-planos.md   un plan de una linea por lider

Las reglas son deterministas (sin azar): por tema (tipo) del lider y por papel de cada especie
(atacante / pared / apoyo, de sus estadisticas base). Lee los datos de la lucha de los propios
.h generados (battle_data.h, battle_moves.h): una sola fuente de verdad.
"""
import json
import os
import unicodedata

import gym_plans

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TYPES = ['normal', 'fire', 'water', 'grass', 'electric', 'ice', 'fighting', 'poison', 'ground',
         'flying', 'psychic', 'bug', 'rock', 'ghost', 'dragon', 'dark', 'steel', 'fairy']
ORDER = ['kanto', 'johto', 'hoenn', 'sinnoh', 'unova', 'kalos', 'alola', 'galar', 'paldea']
LANGS = ["pt"]  # los de enum Lang (i18n.h) menos el ingles


def lit(s, lang='en'):
    """Literal C. El latino va para la fuente 5x7 (CP437, un byte por letra): las letras
    con acento que tiene, en octal; las que no (mayusculas con acento salvo la E, a y o con
    tilde...), sin acento."""
    s = s.replace('\\', '\\\\').replace('"', '\\"')
    out = ''
    for c in s:
        b = c.encode('cp437', 'ignore')
        if c.isascii():
            out += c
        elif b and 0x80 <= b[0] <= 0xA5:  # las letras acentuadas de CP437
            out += '\\%03o' % b[0]
        else:
            base = unicodedata.normalize('NFD', c)[0]
            assert base.isascii() and base.isalpha(), (s, c)
            out += base
    return '"' + out + '"'


def tipo(t):
    t = (t or '').lower()
    return f'TY_{t.upper()}' if t in TYPES else '0xFF'  # 0xFF: varios (campeones)


def persona(en, t, team):
    assert len(team) == 3 and all(1 <= d <= 1025 for d in team), (en, team)
    return f'{{ {lit(en)}, {tipo(t)}, {{ {team[0]}, {team[1]}, {team[2]} }} }}'


def local(d, campo, lang):
    """El nombre de `campo` en `lang`, o None si sale el ingles."""
    s = d.get(f'{campo}_{lang}')
    return s if s and s != d[f'{campo}_en'] else None


# ---------------------------------------------------------------- equipos rivales (7.12a)

def todos_los_lideres(regiones):
    """Los 117 lideres en el orden de la tabla del juego: por region, 8 gimnasios, 4 del alto
    mando y el campeon. Cada uno: (region, indice 0..12, nombre, tipo, equipo, dificultad)."""
    out = []
    for r, name in enumerate(ORDER):
        reg = regiones[name]
        for k, g in enumerate(reg['gyms']):
            out.append((name, k, g['leader_en'], g['type'], g['team'], r * 8 + k))
        for m, e in enumerate(reg['elite_four'] + [reg['champion']]):
            out.append((name, 8 + m, e['name_en'], e.get('type') or 'mixed', e['team'], r * 8 + 8 + m))
    assert len(out) == 117
    return out


def monta_planes(regiones):
    d = gym_plans.Datos(ROOT)
    filas = []
    for region, idx, nombre, tipo, team, dif in todos_los_lideres(regiones):
        miembros = [gym_plans.monta_miembro(d, dex, tipo, dif) for dex in team]
        filas.append({'region': region, 'idx': idx, 'leader': nombre, 'type': tipo, 'difficulty': dif,
                      'plan': gym_plans.plan_linea(d, tipo, miembros), 'team': miembros})
    return d, filas


def saved(moves):
    """Como Athlete.moves / el save: indice de BMOVES + 1; 0 = hueco vacio."""
    return [m + 1 for m in moves] + [0] * (4 - len(moves))


def escribe(path, texto):
    with open(os.path.join(ROOT, path), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write(texto)


def escribe_planes_h(d, filas):
    out = ['#pragma once',
           '// GENERADO por tools/gen_gyms.py (reglas en tools/gym_plans.py) - no editar.',
           '// Equipos rivales explicitos (Fase 7.12a): de cada Pokemon de los 117 lideres, sus 4 golpes',
           '// (indice de BMOVES + 1, como Athlete.moves y el save; 0 = hueco), la pasiva (passiveSel: efecto + 1,',
           '// 0 = la de la especie), el objeto que lleva (HELD_*) y la baya (bits KIT_BERRY_*). battle_rival.h',
           '// lo aplica al Athlete rival; sin datos (todo en 0) el juego usa el conjunto automatico (7.7).',
           '#include <stdint.h>', '',
           'struct RivalMon {',
           '  uint8_t moves[4];',
           '  uint8_t passive, held, kit;',
           '};',
           '// [region][0..7 gimnasios, 8..11 alto mando, 12 campeon][puesto del equipo]',
           'constexpr int RIVAL_PLAN_LEAGUE = 8;',
           'constexpr int RIVAL_PLAN_SLOTS = 13;', '',
           'static const RivalMon RIVAL_PLANS[9][RIVAL_PLAN_SLOTS][3] = {']
    por_region = {}
    for f in filas:
        por_region.setdefault(f['region'], []).append(f)
    for name in ORDER:
        out.append(f'  {{  // {name}')
        for f in por_region[name]:
            out.append(f'    {{  // {f["leader"]}: {f["plan"]}')
            for m in f['team']:
                mv = saved(m['moves'])
                out.append(f'      {{ {{ {mv[0]}, {mv[1]}, {mv[2]}, {mv[3]} }}, {m["passive"]}, {m["held"]}, {m["kit"]} }},'
                           f'  // {m["dex"]} {m["role"]}')
            out.append('    },')
        out.append('  },')
    out += ['};', '']
    escribe('gyms_plans.h', '\n'.join(out))


def escribe_planes_json(d, filas):
    data = {'comment': 'GENERADO por tools/gen_gyms.py - no editar. moves: indice de BMOVES + 1 (0 = hueco).',
            'leaders': []}
    for f in filas:
        data['leaders'].append({
            'region': f['region'], 'index': f['idx'], 'leader': f['leader'], 'type': f['type'],
            'plan': f['plan'],
            'team': [{'dex': m['dex'], 'role': m['role'], 'moves': saved(m['moves']),
                      'passive': m['passive'], 'held': m['held'], 'kit': m['kit']} for m in f['team']]})
    escribe('tools/gyms_plans.json', json.dumps(data, indent=1, ensure_ascii=True) + '\n')


def escribe_planes_md(d, filas):
    out = ['# Planos dos 117 líderes (Fase 7.12a)', '',
           'GERADO por `python tools/gen_gyms.py` (regras em `tools/gym_plans.py`) — não editar. Uma linha por líder:',
           'o plano do último do time (o mais forte) e, entre parênteses, os três (papel · golpes · passiva · item · baga).',
           'Os golpes são os que a espécie aprende (BLEARN) até um nível de referência da dificuldade do líder; o jogo',
           'completa com o conjunto automático o que a espécie ainda não sabe no nível real do rival.', '']
    pass_pt = {9: 'Intimidar', 10: 'Robustez', 11: 'Moxie', 20: 'Invocador', 21: 'Potência', 22: 'Regeneração',
               23: 'Armadura', 29: 'Contágio'}
    for name in ORDER:
        out += [f'## {name.capitalize()}', '', '| # | Líder | Tipo | Plano | Time |', '|---|---|---|---|---|']
        for f in [x for x in filas if x['region'] == name]:
            if f['idx'] < 8:
                tag = f'G{f["idx"] + 1}'
            else:
                tag = f'E{f["idx"] - 7}' if f['idx'] < 12 else 'C'
            tema = f['type'] if f['type'] in gym_plans.TYPES else 'misto'
            tema_pt = gym_plans.TYPES_PT[gym_plans.TYPES.index(tema)] if tema != 'misto' else 'Misto'
            membros = []
            for m in f['team']:
                gol = ', '.join(d.name_pt[x] for x in m['moves'])
                p = pass_pt.get(m['passive'] - 1, 'da espécie') if m['passive'] else 'da espécie'
                item = gym_plans.HELD_PT[m['held']] or 'nenhum'
                baga = gym_plans.BERRY_PT[m['kit']] or 'sem baga'
                membros.append(f'#{m["dex"]} {gym_plans.ROLES_PT[m["role"]]} · {gol} · {p} · {item} · {baga}')
            out.append(f'| {tag} | {f["leader"]} | {tema_pt} | {f["plan"]} | ' + ' ⟂ '.join(membros) + ' |')
        out.append('')
    escribe('docs/battle/lideres-planos.md', '\n'.join(out))


def main():
    data = json.load(open(os.path.join(HERE, 'gyms_data.json'), encoding='utf-8'))
    regiones = {r['region']: r for r in data['regions']}
    assert [r['region'] for r in data['regions']] == ORDER, 'regiones en otro orden'
    out = ['#pragma once',
           '// GENERADO por tools/gen_gyms.py desde tools/gyms_data.json - no editar.',
           '// Gimnasios de las 9 regiones (8 cada una) y sus ligas (alto mando + campeon), con',
           '// los nombres oficiales de cada idioma y equipos del anime.',
           '#include <stdint.h>', '#include "i18n.h"', '#include "sport.h"', '',
           'struct GymPerson {',
           '  const char *en;',
           '  uint8_t type;      // TY_* (0xFF: de varios tipos)',
           '  int16_t team[3];   // el mas fuerte, el ultimo',
           '};',
           'struct GymInfo {',
           '  GymPerson leader;',
           '  const char *cityEn, *badgeEn;',
           '};', '',
           'static const GymInfo GYMS[9][8] = {']
    for name in ORDER:
        r = regiones[name]
        assert len(r['gyms']) == 8, name
        out.append(f'  {{  // {name}')
        for g in r['gyms']:
            p = persona(g['leader_en'], g['type'], g['team'])
            out.append(f'    {{ {p}, {lit(g["city_en"])}, {lit(g["badge_en"])} }},')
        out.append('  },')
    out += ['};', '', '// alto mando (4) y campeon de cada region',
            'static const GymPerson LEAGUE[9][5] = {']
    for name in ORDER:
        r = regiones[name]
        assert len(r['elite_four']) == 4, name
        out.append(f'  {{  // {name}')
        for e in r['elite_four'] + [r['champion']]:
            out.append(f'    {persona(e["name_en"], e.get("type"), e["team"])},')
        out.append('  },')
    out += ['};', '',
            '// los nombres en los demas idiomas, como en GYMS y LEAGUE (nullptr: el ingles)',
            'struct GymNames {',
            '  const char *leader[9][8], *city[9][8], *badge[9][8];',
            '  const char *league[9][5];',
            '};']
    partes = [('lideres', lambda r: [(g, 'leader') for g in r['gyms']]),
              ('ciudades', lambda r: [(g, 'city') for g in r['gyms']]),
              ('medallas', lambda r: [(g, 'badge') for g in r['gyms']]),
              ('liga', lambda r: [(e, 'name') for e in r['elite_four'] + [r['champion']]])]
    con_tabla, cuenta = [], {}
    for lang in LANGS:
        cuenta[lang] = sum(local(d, campo, lang) is not None
                           for name in ORDER for _, filas in partes for d, campo in filas(regiones[name]))
        if not cuenta[lang]:
            continue  # sin ninguno propio: todo en ingles, sin tabla
        con_tabla.append(lang)
        out += ['', f'static const GymNames GYM_NAMES_{lang.upper()} = {{']
        for titulo, filas in partes:
            out.append(f'  {{  // {titulo}')
            for name in ORDER:
                cads = [local(d, campo, lang) for d, campo in filas(regiones[name])]
                out.append('    { ' + ', '.join(lit(s, lang) if s else 'nullptr' for s in cads) +
                           f' }},  // {name}')
            out.append('  },')
        out.append('};')
    out += ['', '// los del idioma de la placa (nullptr: todos en ingles)',
            'static inline const GymNames *gymNames() {', '  switch (gLang) {']
    out += [f'    case LANG_{lang.upper()}: return &GYM_NAMES_{lang.upper()};' for lang in con_tabla]
    out += ['    default: return nullptr;', '  }', '}', '',
            '// nombres en el idioma de la placa; el que no tiene, en ingles',
            'static inline const char *gymLeaderName(uint8_t r, uint8_t g) {',
            '  const GymNames *n = gymNames();',
            '  return n && n->leader[r][g] ? n->leader[r][g] : GYMS[r][g].leader.en;',
            '}',
            'static inline const char *gymCityName(uint8_t r, uint8_t g) {',
            '  const GymNames *n = gymNames();',
            '  return n && n->city[r][g] ? n->city[r][g] : GYMS[r][g].cityEn;',
            '}',
            'static inline const char *gymBadgeName(uint8_t r, uint8_t g) {',
            '  const GymNames *n = gymNames();',
            '  return n && n->badge[r][g] ? n->badge[r][g] : GYMS[r][g].badgeEn;',
            '}',
            '// m: 0..3 alto mando, 4 campeon',
            'static inline const char *leagueName(uint8_t r, uint8_t m) {',
            '  const GymNames *n = gymNames();',
            '  return n && n->league[r][m] ? n->league[r][m] : LEAGUE[r][m].en;',
            '}', '']
    with open(os.path.join(ROOT, 'gyms.h'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('\n'.join(out))
    d, filas = monta_planes(regiones)
    escribe_planes_h(d, filas)
    escribe_planes_json(d, filas)
    escribe_planes_md(d, filas)
    print('gyms_plans.h / tools/gyms_plans.json / docs/battle/lideres-planos.md:', len(filas), 'lideres,',
          sum(len(f['team']) for f in filas), 'pokemon')
    print('gyms.h:', sum(len(regiones[n]['gyms']) for n in ORDER), 'gimnasios,',
          sum(len(regiones[n]['elite_four']) + 1 for n in ORDER), 'de liga; nombres propios:',
          ', '.join(f'{lang} {cuenta[lang]}' for lang in LANGS))


if __name__ == '__main__':
    main()
