#!/usr/bin/env python3
"""Genera battle_weight.h desde tools/downloads/pokeapi/pokemon.csv."""
import csv
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV_DIR = ROOT / 'tools' / 'downloads' / 'pokeapi'
CSV_URL = 'https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/{}.csv'
COUNT = 1025


def load_pokemon_csv():
    path = CSV_DIR / 'pokemon.csv'
    if not path.exists():
        CSV_DIR.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix('.csv.tmp')
        try:
            subprocess.run(['curl', '-fsSL', '--max-time', '120', '-o', str(tmp),
                            CSV_URL.format('pokemon')], check=True)
            tmp.replace(path)
        finally:
            tmp.unlink(missing_ok=True)
    with path.open(encoding='utf-8', newline='') as fh:
        rows = csv.DictReader(fh)
        for col in ('id', 'weight'):
            if col not in (rows.fieldnames or ()):
                raise ValueError(f'pokemon.csv: falta columna {col}')
        yield from rows


def main():
    weights = [0] * (COUNT + 1)
    seen = set()
    for row in load_pokemon_csv():
        dex = int(row['id'])
        if 1 <= dex <= COUNT:
            w = int(row['weight'])
            if not 0 <= w <= 65535:
                raise ValueError(f'pokemon.csv: especie {dex} peso fuera de uint16_t: {w}')
            weights[dex] = w
            seen.add(dex)

    missing = [d for d in range(1, COUNT + 1) if d not in seen]
    if missing:
        raise ValueError(f'pokemon.csv: faltan especies: {missing[:10]} (total {len(missing)})')

    out = ROOT / 'battle_weight.h'
    lines = [
        '// GENERADO por tools/gen_weights.py - no editar',
        '#pragma once',
        '#include <stdint.h>',
        '',
        '#ifndef DEX_COUNT',
        f'#define DEX_COUNT {COUNT}',
        '#endif',
        '',
        '// Peso de cada especie en hectogramas (PokeAPI pokemon.csv, 1 hg = 0.1 kg).',
        'static const uint16_t BATTLE_WEIGHT_HG[DEX_COUNT + 1] = {',
    ]
    for i in range(0, COUNT + 1, 16):
        chunk = ', '.join(str(weights[j]) for j in range(i, min(i + 16, COUNT + 1)))
        comma = ',' if i + 16 <= COUNT else ''
        lines.append(f'  {chunk}{comma}')
    lines.append('};')
    lines.append('')
    out.write_text('\n'.join(lines), encoding='utf-8')
    print(f'OK: {out} ({COUNT + 1} entradas, max={max(weights)} hg)')


if __name__ == '__main__':
    try:
        main()
    except Exception as exc:
        print(f'ERROR: {exc}', file=sys.stderr)
        sys.exit(1)
