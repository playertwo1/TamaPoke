#!/usr/bin/env python3
"""Genera battle_data.h desde el cache de CSV de PokeAPI."""
import csv
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV_DIR = ROOT / 'tools' / 'downloads' / 'pokeapi'
CSV_URL = 'https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/{}.csv'
COUNT = 1025
TYPES = ('normal', 'fire', 'water', 'grass', 'electric', 'ice', 'fighting', 'poison',
         'ground', 'flying', 'psychic', 'bug', 'rock', 'ghost', 'dragon', 'dark',
         'steel', 'fairy')
DEFAULT_SUPPORT = (2, 0, 2, 2, 6, 3, 0, 9, 5, 6, 7, 3, 5, 9, 0, 9, 5, 2)
SUPPORT = (
    (4, ('follow-me', 'rage-powder')), (7, ('trick-room',)), (6, ('tailwind',)),
    (8, ('fake-out',)), (0, ('helping-hand',)), (1, ('coaching',)),
    (5, ('reflect', 'light-screen')), (2, ('heal-pulse',)), (3, ('life-dew',)),
)
PASSIVE = ((9, ('intimidate',)), (10, ('sturdy',)), (11, ('moxie',)))
# Fase 6 (docs/battle/FASE6-EFEITOS.md): solo OPCIONES de la pantalla de habilidades; no cambian el
# suporte ni la pasiva por defecto de nadie (esos salen de SUPPORT y PASSIVE de arriba).
NEW_SUPPORT = (
    (12, ('protect', 'detect', 'spiky-shield', 'kings-shield', 'baneful-bunker', 'obstruct',
          'silk-trap', 'burning-bulwark')),
    (13, ('rain-dance',)), (14, ('sunny-day',)), (15, ('snowscape', 'hail')),
    (16, ('swords-dance', 'nasty-plot', 'calm-mind', 'bulk-up', 'dragon-dance', 'work-up',
          'hone-claws', 'howl', 'agility', 'quiver-dance', 'shell-smash', 'coil', 'growth',
          'tail-glow', 'cosmic-power')),
    (17, ('recover', 'roost', 'synthesis', 'moonlight', 'morning-sun', 'soft-boiled',
          'slack-off', 'milk-drink', 'shore-up')),
    (18, ('taunt',)),
    (19, ('charm', 'growl', 'feather-dance', 'baby-doll-eyes', 'tickle', 'screech',
          'metal-sound', 'fake-tears', 'confide')),
    # Fase 6 paso 2 (docs/battle/FASE6-STATUS.md): un suporte por status
    (24, ('toxic', 'poison-powder', 'poison-gas', 'toxic-thread')),
    (25, ('will-o-wisp',)),
    (26, ('thunder-wave', 'stun-spore', 'glare', 'nuzzle', 'zap-cannon')),
    (27, ('spore', 'sleep-powder', 'hypnosis', 'sing', 'lovely-kiss', 'grass-whistle', 'yawn',
          'dark-void')),
    (28, ('ice-beam', 'blizzard', 'freeze-dry', 'powder-snow')),
)
NEW_PASSIVE = (
    (20, ('drizzle', 'drought', 'snow-warning')),
    (21, ('technician', 'adaptability', 'hustle', 'sheer-force', 'iron-fist', 'tough-claws',
          'strong-jaw', 'reckless', 'guts', 'skill-link', 'analytic')),
    (22, ('regenerator', 'natural-cure', 'shed-skin', 'rain-dish', 'ice-body', 'poison-heal',
          'hydration')),
    (23, ('shell-armor', 'battle-armor', 'multiscale', 'filter', 'solid-rock', 'magic-guard',
          'unaware', 'thick-fat', 'heatproof', 'bulletproof', 'fur-coat', 'ice-scales')),
    (29, ('static', 'flame-body', 'poison-point', 'effect-spore', 'poison-touch')),
)
# habilidad de clima -> BW_* de battle_wx.h (1 lluvia, 2 sol, 3 nieve)
WX_ABILITY = {'drizzle': 1, 'drought': 2, 'snow-warning': 3}
TYPE_NONE = 31
EFF_NONE = 255


def tabla(nombre, *columnas):
    path = CSV_DIR / f'{nombre}.csv'
    try:
        if not path.exists():
            CSV_DIR.mkdir(parents=True, exist_ok=True)
            tmp = path.with_suffix('.csv.tmp')
            try:
                subprocess.run(['curl', '-fsSL', '--max-time', '120', '-o', str(tmp),
                                CSV_URL.format(nombre)], check=True)
                tmp.replace(path)
            finally:
                tmp.unlink(missing_ok=True)
        with path.open(encoding='utf-8', newline='') as fh:
            rows = csv.DictReader(fh)
            missing = set(columnas) - set(rows.fieldnames or ())
            if missing:
                raise ValueError(f'faltan columnas: {", ".join(sorted(missing))}')
            yield from rows
    except (OSError, subprocess.SubprocessError, ValueError, csv.Error) as exc:
        raise ValueError(f'{path.name}: {exc}') from exc


def type_ids(rows):
    ids = {}
    for row in rows:
        api_id = int(row['id'])
        name = row['identifier']
        if api_id >= 10000 or name == 'stellar':
            continue
        if name not in TYPES:
            raise ValueError(f'types.csv: tipo desconocido {name}')
        ids[api_id] = TYPES.index(name)
    return ids


def species_values(rows, slot, value):
    values = {}
    for row in rows:
        dex = int(row['pokemon_id'])
        if 1 <= dex <= COUNT:
            values.setdefault(dex, {})[int(row[slot])] = value(row, dex)
    return values


def base_stat(row, dex):
    stat = int(row['base_stat'])
    if not 0 <= stat <= 255:
        raise ValueError(f'pokemon_stats.csv: especie {dex}, stat {row["stat_id"]} fuera de uint8_t: {stat}')
    return stat


def species_type(row, dex, ids):
    api_id = int(row['type_id'])
    if api_id not in ids:
        raise ValueError(f'pokemon_types.csv: especie {dex}, tipo desconocido {api_id}')
    return ids[api_id]


def priority_effects(links, id_column, names, priority):
    ranks = {name: rank for rank, (_, group) in enumerate(priority) for name in group}
    ids = {row['id']: ranks[row['identifier']] for row in names if row['identifier'] in ranks}
    best = {}
    for row in links:
        rank = ids.get(row[id_column])
        if rank is not None:
            dex = int(row['pokemon_id'])
            if 1 <= dex <= COUNT:
                best[dex] = min(rank, best.get(dex, rank))
    return {dex: priority[rank][0] for dex, rank in best.items()}


def effect_sets(links, id_column, names, priority):
    """{dex: {efecto, ...}}: todos los efectos de priority que aprende la especie (cualquier version o metodo)."""
    effects = {name: effect for effect, group in priority for name in group}
    ids = {row['id']: effects[row['identifier']] for row in names if row['identifier'] in effects}
    sets = {}
    for row in links:
        effect = ids.get(row[id_column])
        if effect is not None:
            dex = int(row['pokemon_id'])
            if 1 <= dex <= COUNT:
                sets.setdefault(dex, set()).add(effect)
    return sets


def support_bit(effect):
    """Bit de la mascara del suporte de id 0..9 (bit = id), 12..19 (bit = id - 2) o 24..28 (bit = id + 1)."""
    return effect if effect < 10 else effect - 2 if effect < 24 else effect + 1


def passive_bit(effect):
    """Bit de la mascara de la pasiva de id 9..11 (bit 18 + id - 9), 20..23 (bit 21 + id - 20) o 29 (bit 30)."""
    return 18 + effect - 9 if effect <= 11 else 21 + effect - 20 if effect < 29 else 30


def skill_mask(dex, support, passive, primary, new_support=None, new_passive=None):
    """uint32, ver SKILL_HEADER. Incluye el suporte por defecto del tipo primario si la especie no
    aprende NINGUN suporte de los viejos (0..9); los nuevos (12..19) no lo quitan."""
    learned = support.get(dex, set())
    mask = sum(1 << support_bit(effect) for effect in learned)
    mask |= sum(1 << support_bit(effect) for effect in (new_support or {}).get(dex, ()))
    mask |= sum(1 << passive_bit(effect) for effect in passive.get(dex, ()))
    mask |= sum(1 << passive_bit(effect) for effect in (new_passive or {}).get(dex, ()))
    if not learned:
        mask |= 1 << support_bit(DEFAULT_SUPPORT[primary])
    return mask


def wx_abilities(links, names):
    """[(dex, BW_*)] de las especies con habilidad de clima, por dex; si hay varias, gana la de mas arriba."""
    ids = {row['id']: WX_ABILITY[row['identifier']] for row in names if row['identifier'] in WX_ABILITY}
    found = {}
    for row in links:
        kind = ids.get(row['ability_id'])
        dex = int(row['pokemon_id'])
        if kind is not None and 1 <= dex <= COUNT:
            found.setdefault(dex, set()).add(kind)
    return [(dex, min(kinds)) for dex, kinds in sorted(found.items())]


def pack_species(dex, stats, types, support=EFF_NONE, passive=EFF_NONE):
    if not all(slot in stats for slot in range(1, 7)):
        raise ValueError(f'pokemon_stats.csv: faltan stats de la especie {dex}')
    if 1 not in types:
        raise ValueError(f'pokemon_types.csv: falta el tipo primario de la especie {dex}')
    support_code = 15 if support == EFF_NONE else support
    passive_code = 3 if passive == EFF_NONE else passive - 9
    packed = types[1] | (types.get(2, TYPE_NONE) << 5) | (support_code << 10) | (passive_code << 14)
    return (*(stats[slot] for slot in range(1, 7)), packed & 255, packed >> 8)


def build_chart(rows, ids):
    chart = [[None] * len(TYPES) for _ in TYPES]
    factors = {0: 0, 50: 1, 100: 2, 200: 3}
    for row in rows:
        attack, defense = int(row['damage_type_id']), int(row['target_type_id'])
        if attack >= 10000 or defense >= 10000:
            continue
        factor = int(row['damage_factor'])
        if attack not in ids or defense not in ids or factor not in factors:
            raise ValueError(f'type_efficacy.csv: entrada desconocida {row}')
        chart[ids[attack]][ids[defense]] = factors[factor]
    if any(None in row for row in chart):
        raise ValueError('type_efficacy.csv: tabla de eficacia incompleta')
    return chart


HEADER = """// GENERADO por tools/gen_battle.py - no editar
#pragma once
#include <stdint.h>

// Como dex.h: en el ESP32 las tablas static const ya van en flash, sin PROGMEM.
#define BATTLE_COUNT 1025

enum : uint8_t {
  EFF_HELPING_HAND = 0, EFF_COACHING, EFF_HEAL_PULSE, EFF_LIFE_DEW, EFF_REDIRECT,
  EFF_BARRIER, EFF_TAILWIND, EFF_TRICK_ROOM, EFF_FAKE_OUT, EFF_INTIMIDATE, EFF_STURDY,
  EFF_MOXIE, EFF_PROTECT = 12, EFF_RAIN, EFF_SUN, EFF_SNOW, EFF_SHARPEN, EFF_RECOVER, EFF_TAUNT,
  EFF_CHARM, EFF_WEATHER_ABILITY = 20, EFF_POWER, EFF_REGEN, EFF_ARMOR,
  EFF_POISON = 24, EFF_BURN, EFF_PARALYZE, EFF_SLEEP, EFF_FREEZE, EFF_CONTACT,
  EFF_ELECTRIC_TERRAIN = 31, EFF_GRASSY_TERRAIN, EFF_MISTY_TERRAIN, EFF_PSYCHIC_TERRAIN,  // 8.13: golpes de apoyo de terreno (30 libre)
  EFF_NONE = 255
};
enum : uint8_t { BATTLE_TYPE_NONE = 31 };
enum : uint8_t { BATTLE_HP, BATTLE_ATK, BATTLE_DEF, BATTLE_SPA, BATTLE_SPD, BATTLE_SPE };

struct BattleSpecies {
  uint8_t base[6];  // HP, Atq, Def, Atq Esp, Def Esp, Vel
  uint8_t lo, hi;   // 5 bits por tipo, 4 de soporte, 2 de pasiva
};

static const BattleSpecies BATTLE_TBL[BATTLE_COUNT + 1] = {
"""

ACCESSORS = """
static inline uint8_t battleBase(uint16_t dex, uint8_t stat) { return BATTLE_TBL[dex].base[stat]; }
static inline uint8_t battleType1(uint16_t dex) { return BATTLE_TBL[dex].lo & 31; }
static inline uint8_t battleType2(uint16_t dex) {
  return (BATTLE_TBL[dex].lo >> 5) | ((BATTLE_TBL[dex].hi & 3) << 3);
}
static inline uint8_t battleSupport(uint16_t dex) {  // EFF_NONE: usa battleDefaultSupport del tipo
  uint8_t code = (BATTLE_TBL[dex].hi >> 2) & 15;
  if (code == 15) return EFF_NONE;
  return code;
}
static inline uint8_t battlePassive(uint16_t dex) {
  uint8_t code = BATTLE_TBL[dex].hi >> 6;
  if (code == 3) return EFF_NONE;
  return EFF_INTIMIDATE + code;
}
static inline uint8_t battleTypeEffectiveness(uint8_t attacker, uint8_t defender) {
  return TYPE_CHART[attacker][defender];
}
static inline uint8_t battleDefaultSupport(uint8_t type) { return TYPE_DEFAULT_SUPPORT[type]; }
// 23 bits, uno por opcion de suporte (bit k: id k si k < 10, id k + 2 si k < 18, si no id k + 6)
static inline uint32_t battleSupportMask(uint16_t dex) {
  if (dex > BATTLE_COUNT) return 0;
  const uint32_t m = BATTLE_SKILL_MASK[dex];
  return (m & 0x3FFFFu) | ((m >> 25 & 0x1Fu) << 18);
}
// 8 bits, uno por opcion de pasiva (bit k: id 9 + k si k < 3, id 17 + k si k < 7, 29 si k = 7)
static inline uint8_t battlePassiveMask(uint16_t dex) {
  if (dex > BATTLE_COUNT) return 0;
  const uint32_t m = BATTLE_SKILL_MASK[dex];
  return (uint8_t)((m >> 18 & 0x7Fu) | ((m >> 30 & 1u) << 7));
}
// habilidad de clima (Drizzle/Drought/Snow Warning) de la especie: BW_RAIN/SUN/SNOW, 0 = ninguna
static inline uint8_t battleWxAbilityOf(uint16_t dex) {
  for (unsigned i = 0; i < sizeof(BATTLE_WX_DEX) / sizeof(BATTLE_WX_DEX[0]); ++i)
    if (BATTLE_WX_DEX[i] == dex) return BATTLE_WX_KIND[i];
  return 0;
}
"""

SKILL_HEADER = """#ifndef PROGMEM
#define PROGMEM
#endif
// bits 0..9   : suporte, ids 0..9      (bit = id)
// bits 10..17 : suporte, ids 12..19    (bit = id - 2)
// bits 18..20 : pasiva, ids 9..11      (bit = id + 9)
// bits 21..24 : pasiva, ids 20..23     (bit = id + 1)
// bits 25..29 : suporte, ids 24..28     (bit = id + 1)
// bit  30     : pasiva, id 29
static const uint16_t BATTLE_WX_DEX[%d] = { %s };  // especies con Drizzle/Drought/Snow Warning
static const uint8_t BATTLE_WX_KIND[%d] = { %s };  // BW_RAIN 1, BW_SUN 2, BW_SNOW 3 (battle_wx.h)
static const uint32_t BATTLE_SKILL_MASK[BATTLE_COUNT + 1] PROGMEM = {
"""


def resumen(masks):
    """Estadisticas de BATTLE_SKILL_MASK sobre las especies 1..COUNT (la 0 es un hueco)."""
    soportes = [bin((mask & 0x3FFFF) | (mask >> 25 & 0x1F) << 18).count('1') for mask in masks[1:]]
    pasivas = [bin((mask >> 18) & 0x7F | (mask >> 30 & 1) << 7).count('1') for mask in masks[1:]]
    hist = Counter(soportes)
    pocas = sum(1 for s, p in zip(soportes, pasivas) if s == 1 and p <= 1)
    return '\n'.join((
        f'BATTLE_SKILL_MASK: {4 * len(masks)} bytes (4*{len(masks)})',
        f'especies con exactamente 1 opcion de soporte: {soportes.count(1)}',
        f'especies con 2 o mas opciones de soporte: {sum(1 for s in soportes if s >= 2)}',
        f'especies con 1 opcion de soporte y 0 o 1 pasiva (pocas opciones): {pocas}',
        f'especies con 0 pasivas: {pasivas.count(0)}, 1 pasiva: {pasivas.count(1)}, '
        f'2+ pasivas: {sum(1 for p in pasivas if p >= 2)}',
        'opciones de soporte (n -> especies): ' + ', '.join(
            f'{n} -> {hist.get(n, 0)}' for n in range(min(hist), max(hist) + 1)),
        'especies por efecto de status (24..28 suporte, 29 pasiva): ' + ', '.join(
            f'{e} -> {sum(1 for m in masks[1:] if m >> (support_bit(e) if e < 29 else 30) & 1)}'
            for e in range(24, 30)),
    ))


def emit_text(entries, chart, masks, wx):
    def numbers(values):
        return ', '.join(map(str, values))

    lines = [HEADER.rstrip()]
    for dex, (*base, lo, hi) in enumerate(entries):
        lines.append(f'  {{ {{ {numbers(base)} }}, {lo}, {hi} }},  // {dex}')
    lines.extend(('};', '', '// Atacante, defensor: 0 = 0x, 1 = 0.5x, 2 = 1x, 3 = 2x.',
                  'static const uint8_t TYPE_CHART[18][18] = {'))
    lines.extend(f'  {{ {numbers(row)} }},' for row in chart)
    lines.extend(('};', '', 'static const uint8_t TYPE_DEFAULT_SUPPORT[18] = {',
                  f'  {numbers(DEFAULT_SUPPORT)}', '};', '',
                  (SKILL_HEADER % (len(wx), numbers(d for d, _ in wx), len(wx), numbers(k for _, k in wx))).rstrip()))
    lines.extend(f'  {mask},  // {dex}' for dex, mask in enumerate(masks))
    lines.extend(('};', ACCESSORS))
    return '\n'.join(lines)


def main():
    ids = type_ids(tabla('types', 'id', 'identifier'))
    stats = species_values(tabla('pokemon_stats', 'pokemon_id', 'stat_id', 'base_stat'), 'stat_id', base_stat)
    types = species_values(tabla('pokemon_types', 'pokemon_id', 'slot', 'type_id'), 'slot',
                           lambda row, dex: species_type(row, dex, ids))
    support = priority_effects(tabla('pokemon_moves', 'pokemon_id', 'move_id'), 'move_id',
                               tabla('moves', 'id', 'identifier'), SUPPORT)
    passive = priority_effects(tabla('pokemon_abilities', 'pokemon_id', 'ability_id'), 'ability_id',
                               tabla('abilities', 'id', 'identifier'), PASSIVE)
    learned_support = effect_sets(tabla('pokemon_moves', 'pokemon_id', 'move_id'), 'move_id',
                                  tabla('moves', 'id', 'identifier'), SUPPORT)
    learned_passive = effect_sets(tabla('pokemon_abilities', 'pokemon_id', 'ability_id'), 'ability_id',
                                  tabla('abilities', 'id', 'identifier'), PASSIVE)
    chart = build_chart(tabla('type_efficacy', 'damage_type_id', 'target_type_id', 'damage_factor'), ids)
    entries = [pack_species(0, dict.fromkeys(range(1, 7), 0), {1: TYPE_NONE})]
    entries.extend(pack_species(dex, stats.get(dex, {}), types.get(dex, {}),
                                support.get(dex, EFF_NONE), passive.get(dex, EFF_NONE))
                   for dex in range(1, COUNT + 1))
    new_support = effect_sets(tabla('pokemon_moves', 'pokemon_id', 'move_id'), 'move_id',
                              tabla('moves', 'id', 'identifier'), NEW_SUPPORT)
    new_passive = effect_sets(tabla('pokemon_abilities', 'pokemon_id', 'ability_id'), 'ability_id',
                              tabla('abilities', 'id', 'identifier'), NEW_PASSIVE)
    masks = [0] + [skill_mask(dex, learned_support, learned_passive, types[dex][1],
                              new_support, new_passive) for dex in range(1, COUNT + 1)]
    wx = wx_abilities(tabla('pokemon_abilities', 'pokemon_id', 'ability_id'),
                      tabla('abilities', 'id', 'identifier'))
    (ROOT / 'battle_data.h').write_bytes(emit_text(entries, chart, masks, wx).encode('ascii'))
    print(resumen(masks), file=sys.stderr)


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError) as exc:
        sys.exit(str(exc))
