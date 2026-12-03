#!/usr/bin/env python3
"""Genera gyms.h (lideres de gimnasio, medallas y equipos de las 9 regiones, y sus ligas)
desde tools/gyms_data.json.

    python3 tools/gen_gyms.py

El JSON: {"regions": [{"region", "gyms": [8 x {leader_en, city_en, type, badge_en,
team: [3 numeros de pokedex]}], "elite_four": [4 x {name_en, type, team}], "champion":
{name_en, type, team}}]} en el orden de las regiones del juego (Kanto ... Paldea). Los
equipos salen del anime (o, si no, del juego). Los nombres en los demas idiomas van al
lado (leader_zh, city_fr, badge_ja, name_ko...): solo los oficiales de los juegos de ese
idioma; el que falta (o es como el ingles) sale en ingles.
"""
import json
import os
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TYPES = ['normal', 'fire', 'water', 'grass', 'electric', 'ice', 'fighting', 'poison', 'ground',
         'flying', 'psychic', 'bug', 'rock', 'ghost', 'dragon', 'dark', 'steel', 'fairy']
ORDER = ['kanto', 'johto', 'hoenn', 'sinnoh', 'unova', 'kalos', 'alola', 'galar', 'paldea']
LANGS = ["pt"]  # los de enum Lang (i18n.h) menos el ingles
CJK = {'zh', 'ja', 'ko'}


def lit(s, lang='en'):
    """Literal C. El latino va para la fuente 5x7 (CP437, un byte por letra): las letras
    con acento que tiene, en octal; las que no (mayusculas con acento salvo la E, a y o con
    tilde...), sin acento. Chino, japones y coreano, en UTF-8 (fuente U8g2)."""
    s = s.replace('\\', '\\\\').replace('"', '\\"')
    if lang in CJK:
        return '"' + s + '"'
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
    with open(os.path.join(ROOT, 'gyms.h'), 'w', encoding='utf-8') as fh:
        fh.write('\n'.join(out))
    print('gyms.h:', sum(len(regiones[n]['gyms']) for n in ORDER), 'gimnasios,',
          sum(len(regiones[n]['elite_four']) + 1 for n in ORDER), 'de liga; nombres propios:',
          ', '.join(f'{lang} {cuenta[lang]}' for lang in LANGS))


if __name__ == '__main__':
    main()
