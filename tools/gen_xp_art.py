#!/usr/bin/env python3
"""Genera xp_art.h desde docs/arte/xp/*.png (arte del XP y la comemoracion de nivel).

Cada imagen es un mapa de indices (0 = transparente) sobre una paleta comun RGB565;
un cuadro totalmente transparente se guarda como nullptr. Uso: tools/gen_xp_art.py
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'docs' / 'arte' / 'xp'


def c565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def load(name):
    im = Image.open(SRC / f'{name}.png').convert('RGBA')
    return im.width, im.height, [im.getpixel((x, y)) for y in range(im.height) for x in range(im.width)]


files = sorted(p.stem for p in SRC.glob('*.png') if p.stem != 'folha')
pal = [0]
idx = {}
imgs = {}
for n in files:
    w, h, px = load(n)
    out = []
    for r, g, b, a in px:
        if a < 128:
            out.append(0)
            continue
        c = c565(r, g, b)
        if c not in idx:
            idx[c] = len(pal)
            pal.append(c)
        out.append(idx[c])
    imgs[n] = (w, h, out)
assert len(pal) < 256

lines = ['// Generado por tools/gen_xp_art.py desde docs/arte/xp/*.png. No editar a mano.',
         '#pragma once', '#include <stdint.h>', '',
         'struct ArtImg { const uint8_t *px; uint8_t w, h; };  // px: indices de ART_PAL, 0 = transparente; nullptr = vacio', '',
         f'static const uint16_t ART_PAL[{len(pal)}] = {{' + ', '.join(f'0x{c:04X}' for c in pal) + '};', '']
for n, (w, h, out) in imgs.items():
    if not any(out):
        continue
    rows = []
    for y in range(h):
        rows.append('  ' + ','.join(str(v) for v in out[y * w:(y + 1) * w]) + ',')
    lines.append(f'static const uint8_t ART_PX_{n.upper()}[{w * h}] = {{')
    lines += rows
    lines.append('};')


def ref(n):
    w, h, out = imgs[n]
    return f'{{ {("ART_PX_" + n.upper()) if any(out) else "nullptr"}, {w}, {h} }}'


def group(cname, names):
    lines.append(f'static const ArtImg {cname}[{len(names)}] = {{')
    for n in names:
        lines.append(f'  {ref(n)},  // {n}')
    lines.append('};')


lines.append('')
group('ART_ATTR', ['atributo_hp', 'atributo_ataque', 'atributo_defesa', 'atributo_ataque_especial',
                   'atributo_defesa_especial', 'atributo_velocidade'])
group('ART_ARROW', ['seta_igual', 'seta_subida', 'seta_descida'])
group('ART_BANNER', ['banner_normal', 'banner_redondo', 'banner_evolucao'])
group('ART_BAR', ['barra_moldura', 'barra_normal', 'barra_quase_cheia', 'barra_subiu'])
group('ART_SPARK', ['brilho_00', 'brilho_01', 'brilho_02', 'brilho_03'])
group('ART_CONFETTI', [f'confetti_{i:02d}' for i in range(8)])
group('ART_STAR', ['estrela_apagada', 'estrela_acesa'])
group('ART_RING', [f'evo_anel_{i:02d}' for i in range(6)])
group('ART_FLASH', [f'evo_clarao_{i:02d}' for i in range(6)])
group('ART_MEDAL', ['medalha_nv25', 'medalha_nv50', 'medalha_nv100'])
group('ART_PART', [f'particula_{i:02d}' for i in range(1, 7)])
(ROOT / 'xp_art.h').write_text('\n'.join(lines) + '\n', encoding='utf-8')
print(f'xp_art.h: {len(pal)} cores, {len(imgs)} imagens')
