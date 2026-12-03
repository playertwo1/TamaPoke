#!/usr/bin/env python3
"""Converte os fundos de luta aprovados (docs/arte/fundos/fundo_*.png, 240x240, indexados)
nos ficheiros de runtime tools/sdcard/mons/fightN.bin, que vao para a SD.

  python3 tools/make_fightbg.py

N e o BBG_* de battle_bg.h: 0 pradera, 1 playa, 2 bosque, 3 volcan, 4 montana, 5 nieve,
6 ginasio, 7 copa. RGB888 -> RGB565 por truncado (sem dithering): as cores chapadas ficam
iguais em cada execucao. Os PNG nao se editam. Nao toca nos bgN.bin (fundos regionais da
tela principal, tools/make_regions.py).

Formato TPFB (little-endian, 42 + 240*240 bytes), le-se em battle_fb.h:
  char[4] "TPFB", u16 w, u16 h, u8 colores (1..16), u8 0, u16 pal[16] RGB565, u8 idx[w*h]
A ampliacao 2x (nearest-neighbor) a faz o firmware ao desenhar, linha a linha.
"""
import os
import struct

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_DIR = os.path.join(HERE, '..', 'docs', 'arte', 'fundos')
OUT_DIR = os.path.join(HERE, 'sdcard', 'mons')
NAMES = ['pradera', 'playa', 'bosque', 'volcan', 'montana', 'nieve', 'ginasio', 'copa']  # = BBG_*
W = H = 240
MAX_COLORS = 16


def rgb565(r, g, b):
    return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)


def encode(png_path):
    """Bytes do ficheiro TPFB de um PNG indexado."""
    im = Image.open(png_path)
    if im.mode != 'P' or im.size != (W, H):
        raise ValueError(f'{png_path}: precisa ser PNG indexado {W}x{H} (e {im.mode} {im.size})')
    pal = im.getpalette() or []
    idx = im.tobytes()
    n = max(idx) + 1
    if n > MAX_COLORS or len(pal) < 3 * n:
        raise ValueError(f'{png_path}: mais de {MAX_COLORS} cores ou paleta curta')
    cores = [rgb565(*pal[3 * i:3 * i + 3]) for i in range(n)] + [0] * (MAX_COLORS - n)
    return (b'TPFB' + struct.pack('<HHBB', W, H, n, 0) + struct.pack(f'<{MAX_COLORS}H', *cores) + idx)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    for i, name in enumerate(NAMES):
        data = encode(os.path.join(SRC_DIR, f'fundo_{name}.png'))
        with open(os.path.join(OUT_DIR, f'fight{i}.bin'), 'wb') as f:
            f.write(data)
        print(f'fight{i}.bin  {name}  {len(data)} bytes')


if __name__ == '__main__':
    main()
