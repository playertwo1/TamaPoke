#!/usr/bin/env python3
"""Empaqueta la arte de docs/arte/fase10 (F10-H.3).

  fase10_art.h                  iconos y franjas (indices + paleta comun RGB565), como xp_art.h
  tools/sdcard/mons/fight8..18 fondos regionales TPFB 240x240 (battle_fb.h)
"""
from pathlib import Path
from PIL import Image

from make_fightbg import encode

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'docs' / 'arte' / 'fase10'
TERRAINS = ['trilha', 'bosque', 'praia', 'montanha', 'vulcao', 'campo', 'neve']
STATES = ['pendente', 'atual', 'feito']
GROUPS = [
    ('F10_TERRAIN', [f'rotas/rota_{t}' for t in TERRAINS]),
    ('F10_STRIP', [f'rotas/cenario_{t}' for t in TERRAINS]),
    ('F10_ITEM_MARK', [f'rotas/marc_item_{s}' for s in STATES]),
    ('F10_MARK', [f'rotas/marc_{k}_{s}' for k in ('selvagem', 'treinador', 'chefe') for s in STATES]),
    ('F10_LOCK', ['rotas/cadeado']),
    ('F10_ENERGY', ['rotas/energia_raio_vazio', 'rotas/energia_raio_cheio']),
    ('F10_TEAM', ['rotas/time_auto', 'rotas/time_meu']),
    ('F10_LAZER', [f'lazer/lazer_{a}' for a in ('dojo', 'quiz', 'cozinha', 'safari', 'indisponivel')]),
    ('F10_RESULT', [f'lazer/lazer_resultado_f{i}' for i in range(4)]),
    ('F10_LEADER', [f"ginasios/lider_{t}_{p}" for t in ('pedra', 'agua', 'eletrico', 'planta', 'veneno', 'psiquico', 'fogo', 'terra') for p in ('idle', 'ataque', 'dano', 'busto')]),
    ('F10_GYM_BADGE', [f'ginasios/emblema_{t}' for t in ('pedra', 'agua', 'eletrico', 'planta', 'veneno', 'psiquico', 'fogo', 'terra')]),
    ('F10_GYM_TYPE', [f'ginasios/tipo_{t}' for t in ('pedra', 'agua', 'eletrico', 'planta', 'veneno', 'psiquico', 'fogo', 'terra')]),
]
BACKGROUNDS = {11: 'rotas/fundo_johto', 12: 'rotas/fundo_hoenn', 13: 'rotas/fundo_sinnoh',
               14: 'rotas/fundo_unova', 15: 'rotas/fundo_kalos', 16: 'rotas/fundo_alola',
               17: 'rotas/fundo_galar', 18: 'rotas/fundo_paldea'}

pal, idx, body, refs = [0], {}, [], []
for group, names in GROUPS:
    entries = []
    for name in names:
        im = Image.open(SRC / f'{name}.png').convert('RGBA')
        out = []
        for r, g, b, a in im.getdata():
            c = (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)
            if a >= 128 and c not in idx:
                idx[c] = len(pal)
                pal.append(c)
            out.append(idx[c] if a >= 128 else 0)
        sym = 'F10_PX_' + name.split('/')[1].upper()
        body.append(f'static const uint8_t {sym}[{len(out)}] = {{')
        body += ['  ' + ','.join(map(str, out[y * im.width:(y + 1) * im.width])) + ',' for y in range(im.height)]
        body.append('};')
        entries.append(f'  {{ {sym}, {im.width}, {im.height} }},')
    refs += [f'static const ArtImg {group}[{len(names)}] = {{', *entries, '};']
assert len(pal) < 256

lines = ['// Generado por tools/gen_fase10_art.py desde docs/arte/fase10. No editar a mano.',
         '#pragma once', '#include "xp_art.h"  // ArtImg', '',
         f'static const uint16_t F10_PAL[{len(pal)}] = {{' + ', '.join(f'0x{c:04X}' for c in pal) + '};', '']
with (ROOT / 'fase10_art.h').open('w', encoding='utf-8', newline='\n') as header:
    header.write('\n'.join(lines + body + [''] + refs) + '\n')

for n, name in BACKGROUNDS.items():
    big = Image.open(SRC / f'{name}.png')
    if big.mode == 'P' and big.size == (240, 240):
        source = SRC / f'{name}.png'
    else:
        small = big.resize((240, 240), Image.Resampling.NEAREST)
        assert small.resize((480, 480), Image.Resampling.NEAREST).tobytes() == big.tobytes(), name
        source = ROOT / 'tools' / 'sdcard' / f'_fight{n}.png'
        small.save(source)
    (ROOT / 'tools' / 'sdcard' / 'mons' / f'fight{n}.bin').write_bytes(encode(source))
    if source.parent == ROOT / 'tools' / 'sdcard':
        source.unlink()
print(f'fase10_art.h: {len(pal)} cores; fight8..18.bin')
