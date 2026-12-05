#!/usr/bin/env python3
"""Genera farm_art.h desde docs/arte/fazenda/{fundos,props} y docs/arte/bolsa (arte de la fazenda y de la Bolsa, 8.17/8.19).

Fondos 480x480 (16 colores cada uno): RLE de todo el cuadro en pares (indice, largo-1), paleta RGB565 propia.
Sprites (alfa binario): mapas de indices (0 = transparente) sobre una paleta comun FARM_PAL, formato ArtImg de xp_art.h.
Uso: python tools/gen_farm_art.py
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'docs' / 'arte'


def c565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


L = ['// Generado por tools/gen_farm_art.py desde docs/arte/fazenda y docs/arte/bolsa. No editar a mano.',
     '#pragma once', '#include <stdint.h>', '#include "xp_art.h"', '']

# ---- fondos: RLE ----
for nome in ('dia', 'tarde', 'noite'):
    im = Image.open(ART / 'fazenda' / 'fundos' / f'fazenda_{nome}.png').convert('RGB')
    assert im.size == (480, 480)
    px = list(im.getdata())
    pal = []
    idx = []
    for p in px:
        c = c565(*p)
        if c not in pal:
            pal.append(c)
        idx.append(pal.index(c))
    assert len(pal) <= 16, (nome, len(pal))
    pal += [0] * (16 - len(pal))
    runs = []
    i = 0
    while i < len(idx):
        j = i
        while j < len(idx) and idx[j] == idx[i] and j - i < 256:
            j += 1
        runs += [idx[i], j - i - 1]
        i = j
    N = nome.upper()
    L.append(f'static const uint16_t FARM_BG_PAL_{N}[16] = {{' + ', '.join(f'0x{c:04X}' for c in pal) + '};')
    L.append(f'static const uint8_t FARM_BG_{N}[{len(runs)}] = {{')
    for k in range(0, len(runs), 24):
        L.append('  ' + ','.join(str(v) for v in runs[k:k + 24]) + ',')
    L.append('};')
    print(nome, len(runs), 'bytes')
L.append('')

# ---- sprites ----
SPR = {}
for pasta in ('fazenda/props', 'bolsa'):
    for p in sorted((ART / pasta).glob('*.png')):
        if p.stem != 'folha':
            SPR[p.stem] = Image.open(p).convert('RGBA')
pal = [0]
imgs = {}
for n, im in SPR.items():
    out = []
    for r, g, b, a in im.getdata():
        if a < 128:
            out.append(0)
            continue
        c = c565(r, g, b)
        if c not in pal:
            pal.append(c)
        out.append(pal.index(c))
    imgs[n] = (im.width, im.height, out)
assert len(pal) < 256 and all(w < 256 and h < 256 for w, h, _ in imgs.values())
L.append(f'static const uint16_t FARM_PAL[{len(pal)}] = {{' + ', '.join(f'0x{c:04X}' for c in pal) + '};')
for n, (w, h, out) in imgs.items():
    L.append(f'static const uint8_t FA_PX_{n.upper()}[{w * h}] = {{')
    for y in range(h):
        L.append('  ' + ','.join(str(v) for v in out[y * w:(y + 1) * w]) + ',')
    L.append('};')


def ref(n):
    w, h, _ = imgs[n]
    return f'{{ FA_PX_{n.upper()}, {w}, {h} }}'


def group(cname, names):
    L.append(f'static const ArtImg {cname}[{len(names)}] = {{')
    L.extend(f'  {ref(n)},  // {n}' for n in names)
    L.append('};')


L.append('')
group('FA_TREE', ['prop_arvore_f0', 'prop_arvore_f1'])
group('FA_FLOWER', ['prop_flor_a', 'prop_flor_b', 'prop_flor_c'])
group('FA_FEEDER', ['prop_comedouro'])
group('FA_BALL', ['prop_bola'])
group('FA_SHADOW', ['prop_sombra'])
group('FA_BTN_BAG', ['botao_bolsa', 'botao_bolsa_pressionado'])
cats = ['evolucao', 'treino', 'bagas', 'segurados', 'ovos', 'outros']
group('FA_TAB_ON', [f'aba_{c}_ativa' for c in cats])
group('FA_TAB_OFF', [f'aba_{c}_apagada' for c in cats])
group('FA_BAG_EMPTY', ['bolsa_vazia'])
group('FA_TARGET', ['alvo_selecao'])
group('FA_ARROW', ['alvo_setas_esq', 'alvo_setas_dir'])
(ROOT / 'farm_art.h').write_text('\n'.join(L) + '\n', encoding='utf-8')
print(f'farm_art.h: {len(pal)} cores, {len(imgs)} sprites')
