"""Gera a pixel art da Fase 8 na grade lógica de 240 × 240."""
import argparse
from math import cos, pi, sin
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1] / "docs/arte/fase8"
N = "#29465C"
O = "#D76D32"
A = "#E8A23C"
Y = "#FFF078"
W = "#FFFFFF"
G = "#58B868"
DG = "#347D4C"
B = "#4C98B8"
C = "#9CE8F0"
P = "#ED8AA8"
V = "#8F63C4"
R = "#E8503A"
K = "#F2EFE1"
S = "#D8D2BD"


def tela(w, h):
    im = Image.new("RGBA", (w, h))
    return im, ImageDraw.Draw(im)


def ponto(cx, cy, raio, angulo):
    return round(cx + raio*cos(angulo)), round(cy + raio*sin(angulo))


def brilho(d, x, y, r, cor, borda=None):
    d.polygon([(x, y-r), (x+1, y-1), (x+r, y), (x+1, y+1),
               (x, y+r), (x-1, y+1), (x-r, y), (x-1, y-1)], cor, outline=borda)


def quadros(nome, imagens, uso, ms=None):
    for i, im in enumerate(imagens):
        ritmo = f" {ms} ms por quadro." if ms else ""
        yield f"{nome}_f{i}", im, f"{uso} Quadro {i}.{ritmo}"


def faixa(w, principal, borda, aviso=False):
    im, d = tela(w, 32)
    d.polygon([(1, 8), (8, 2), (w-9, 2), (w-2, 8), (w-2, 23),
               (w-9, 29), (8, 29), (1, 23)], N)
    d.polygon([(3, 9), (9, 4), (w-10, 4), (w-4, 9), (w-4, 22),
               (w-10, 27), (9, 27), (3, 22)], principal)
    d.rectangle((18, 6, w-19, 25), borda)
    d.rectangle((21, 8, w-22, 23), "#673649" if aviso else K)
    d.line((22, 9, w-23, 9), "#A74D50" if aviso else W)
    for x in (26, w-27):
        lado = 1 if x < w//2 else -1
        d.line([(x, 12), (x+4*lado, 15), (x, 19)], borda)
        d.point((x+3*lado, 15), Y)
    for y in (5, 26):
        d.line((34, y, w-35, y), Y if aviso else C)
    for x, lado in [(1, 1), (w-2, -1)]:
        d.polygon([(x, 5), (x+17*lado, 5), (x+22*lado, 15),
                   (x+17*lado, 26), (x, 26), (x+5*lado, 15)], N)
        d.polygon([(x+3*lado, 7), (x+16*lado, 7), (x+19*lado, 15),
                   (x+16*lado, 24), (x+3*lado, 24), (x+7*lado, 15)], principal)
        d.line([(x+5*lado, 7), (x+15*lado, 7), (x+18*lado, 12)], borda)
        d.line([(x+5*lado, 24), (x+15*lado, 24), (x+18*lado, 19)], borda)
    for x in (11, w-12):
        brilho(d, x, 15, 7, borda, N)
        brilho(d, x, 15, 3, Y)
        d.point((x, 15), W)
        d.point((x-4, 22), borda)
        d.point((x+4, 8), borda)
    return im


def icone_evo(n, f):
    im, d = tela(n, n)
    m = n//2
    d.polygon([(m-4, 2), (m+3, 2), (n-3, m-3), (n-3, m+3),
               (m+3, n-3), (m-4, n-3), (2, m+3), (2, m-3)], B, outline=N)
    d.polygon([(m-4, 3), (m+3, 3), (n-4, m-3), (m, m), (3, m-2)], C)
    d.line((m-3, n-4, m+2, n-4), "#367795")
    d.line([(3, m+1), (m-4, n-4), (m-3, n-4)], "#367795")
    d.line([(m+3, n-4), (n-4, m+2), (n-4, m)], "#367795")
    d.line((m-3, 3, m+2, 3), W)
    d.line([(3, m-2), (m-4, 4), (m-2, 4)], "#E1FBFF")
    d.line([(m+3, n-4), (n-5, m+3), (n-4, m+1)], "#6264A0")
    if n == 24:
        d.line([(4, m), (7, m+2), (m-3, n-5)], C)
        d.line([(m+4, 5), (n-5, m-2), (n-6, m)], W)
        d.line((m-3, n-5, m+3, n-5), V)
    d.point((m-4, m+2), C)
    d.point((m+4, m+2), C)
    d.polygon([(m, 4), (m+4, m), (m+2, m), (m+2, n-5), (m-2, n-5),
               (m-2, m), (m-4, m)], Y, outline=N)
    d.line((m, m-2, m, n-6), W if f in (1, 2) else A)
    cintilacoes = ((), ((3, 3),), ((3, 3), (n-4, n-4)), ((n-4, n-4),))
    for x, y in cintilacoes[f]:
        brilho(d, x, y, 2 if f == 2 else 1, W if f == 2 else Y)
    return im


def raios(f):
    im, d = tela(96, 96)
    for i in range(12):
        a = (i+f/6)*pi/6
        inicio = (i*30+f*5+8)%360
        d.arc((18, 18, 78, 78), inicio, inicio+10, (C, B, Y)[i%3])
        d.arc((11, 11, 85, 85), inicio+12, inicio+18, C)
        r = (44, 39, 46)[i % 3]
        d.polygon([ponto(48, 48, 25, a), ponto(48, 48, r, a-0.095),
                   ponto(48, 48, r-3, a+0.075)], (W, Y, C)[i % 3])
        d.line([ponto(48, 48, 29, a), ponto(48, 48, r-4, a-0.05)], W)
        d.line([ponto(48, 48, 35, a+0.16), ponto(48, 48, min(r+4, 46), a+0.21)], C)
        if i % 3 == 0:
            brilho(d, *ponto(48, 48, 33, a+0.17), 2, W)
            d.point(ponto(48, 48, 42, a+0.22), Y)
    return im


def clarao(f):
    im, d = tela(120, 120)
    r = (5, 13, 24, 38, 51, 56)[f]
    if f == 5:
        for i in range(16):
            a = i*pi/8
            d.line([ponto(59, 59, 31+i%3*5, a), ponto(59, 59, r, a)], (W, Y, C)[i%3], 2)
        d.ellipse((19, 19, 99, 99), outline=C)
        for i in range(8):
            d.arc((12, 12, 106, 106), i*45+6, i*45+22, (C, Y)[i%2], width=2)
            d.arc((25, 25, 93, 93), i*45+22, i*45+35, W)
        for i in range(12):
            x, y = ponto(59, 59, 46+i%2*4, (i+0.5)*pi/6)
            brilho(d, x, y, 2+i%2, (W, Y, C)[i%3])
        brilho(d, 59, 59, 18, W, C)
        d.ellipse((53, 53, 65, 65), outline=Y)
        return im
    d.polygon([ponto(59, 59, r if i%2 == 0 else round(r*0.73), i*pi/8)
               for i in range(16)], C)
    brilho(d, 59, 59, round(r*0.9), Y)
    if f == 0:
        d.point((54, 56), Y)
        d.point((64, 62), C)
    if f >= 1:
        margem = min(r+4, 56)
        for i in range(8):
            x, y = ponto(59, 59, margem-2*(i%2), (i+0.5)*pi/4)
            brilho(d, x, y, 1+f//3, (C, W)[i%2])
        if f >= 3:
            d.ellipse((59-r+5, 59-r+5, 59+r-5, 59+r-5), outline=W)
    d.ellipse((59-r//2, 59-r//2, 59+r//2, 59+r//2), W)
    for i in range(4):
        a = pi/4+i*pi/2+f*pi/24
        d.line([ponto(59, 59, round(r*0.55), a),
                ponto(59, 59, round(r*0.85), a)], W if f%2 else "#F9FDDB")
    if f >= 2:
        for i in range(6):
            a = i*pi/3+f*pi/16
            d.point(ponto(59, 59, r+3, a), Y)
    return im


def confete(f):
    im, d = tela(8, 8)
    cor = (P, C, G, A, V, Y)[f]
    y = 2 + f//2
    if f%2:
        d.polygon([(3, y-1), (5, y+1), (3, y+2), (2, y+1)], cor, outline=N)
        d.point((3, y+1), W)
        d.point((5, y+1), cor)
        d.point((1, y-1), cor)
        d.point((4, y), "#B9EAF3")
    else:
        brilho(d, 3, y, 2, cor, N)
        d.point((3, y), cor)
        d.point((3, y-1), W)
        d.point((6, y+2), cor)
        d.point((2, y+1), "#FFFFBD")
    return im


def cintilar(f):
    im, d = tela(64, 64)
    for i in range(8):
        a = i*pi/4 + f*pi/24
        x, y = ponto(31, 31, 19 + f*2 + i%2*2, a)
        r = 3 if (i+f)%3 else 5
        brilho(d, x, y, r, (Y, C, W)[(i+f)%3])
        d.point((x, y), W)
        sx, sy = ponto(31, 31, 15+f*2, a+0.17)
        brilho(d, sx, sy, 1+(i+f)%2, (C, Y)[i%2])
        d.point(ponto(31, 31, 25+f, a-0.19), W)
        d.line([ponto(31, 31, 15+f, a-0.22), ponto(31, 31, 18+f, a-0.12)], B)
        if i%2 == 0:
            inicio = (i*45+f*7+10)%360
            d.arc((9+f, 9+f, 53-f, 53-f), inicio, inicio+13, Y)
    return im


def coroa(n, f=None):
    im, d = tela(n, n)
    x = n//2
    y = 8 if f is None else 4 + f*2
    d.polygon([(x-10, y), (x-5, y+4), (x, y-3), (x+5, y+4), (x+10, y),
               (x+8, y+10), (x-8, y+10)], A, outline=N)
    d.line([(x-8, y+2), (x-5, y+5), (x, y-2), (x+5, y+5), (x+8, y+2)], Y)
    d.line((x-7, y+8, x+7, y+8), O)
    d.line((x-6, y+9, x+6, y+9), Y)
    d.polygon([(x, y+2), (x+2, y+5), (x, y+7), (x-2, y+5)], B, outline=N)
    d.point((x-7, y+6), Y)
    d.point((x+7, y+6), Y)
    d.point((x-5, y+6), C)
    d.point((x, y+5), W)
    d.point((x+5, y+6), P)
    d.line([(x-9, y+3), (x-7, y+6), (x-7, y+9)], "#9F5439")
    d.line([(x+9, y+3), (x+7, y+6), (x+7, y+9)], "#9F5439")
    d.point((x, y-1), W)
    d.point((x-5, y+5), W)
    d.point((x+5, y+5), W)
    if f is not None:
        for px, py in [(4, y+7), (27, y+4)]:
            brilho(d, px, py, 1+f%2, W)
            d.point((px+1, py-4), C)
            d.point((px-1, py-2), Y)
    return im


def evolucao():
    yield from quadros("evo_icone", [icone_evo(24, f) for f in range(4)], "Insígnia de evolução manual.", 150)
    yield from quadros("evo_icone_pequeno", [icone_evo(16, f) for f in range(4)], "Insígnia de evolução na fazenda.", 150)
    yield from quadros("evo_raios", [raios(f) for f in range(6)], "Raios giratórios atrás da silhueta.", 100)
    yield from quadros("evo_clarao_grande", [clarao(f) for f in range(6)], "Clarão central crescente e estouro.", 100)
    yield "evo_parabens_faixa", faixa(200, B, A), "Faixa festiva com espaço para texto."
    yield from quadros("evo_confete", [confete(f) for f in range(6)], "Confete em queda.", 80)
    yield from quadros("evo_final_cintilar", [cintilar(f) for f in range(4)], "Cintilação da última forma.", 120)
    yield from quadros("coroa_evolucao", [coroa(32, f) for f in range(6)], "Coroa de luz descendente.", 140)


SIMBOLOS = {
    "fogo": [(0, -5), (2, -2), (3, -3), (4, 1), (3, 4), (0, 5), (-3, 4), (-4, 1), (-2, -2), (-1, 0)],
    "agua": [(0, -5), (4, 0), (4, 3), (2, 5), (-2, 5), (-4, 3), (-4, 0)],
    "raio": [(0, -5), (4, -5), (1, -1), (4, -1), (-2, 5), (-1, 1), (-4, 1)],
    "terra": [(-5, 3), (-1, -4), (1, -1), (3, -3), (5, 3)],
    "folha": [(-4, 3), (-4, -1), (-1, -4), (5, -5), (4, 1), (1, 4), (-2, 4)],
    "escudo": [(-4, -4), (0, -5), (4, -4), (4, 1), (2, 4), (0, 5), (-2, 4), (-4, 1)],
    "coracao": [(0, -1), (-2, -3), (-4, -3), (-5, -1), (-4, 1), (0, 5),
                (4, 1), (5, -1), (4, -3), (2, -3)],
}


def simbolo(d, tipo, x, y, cor, luz=W):
    d.polygon([(x+dx, y+dy) for dx, dy in SIMBOLOS[tipo]], cor, outline=N)
    d.line((x-1, y, x, y-1), luz)


def placa(tipo, cor, luz):
    im, d = tela(16, 16)
    d.polygon([(4, 1), (11, 1), (14, 4), (14, 12), (11, 14), (4, 14),
               (1, 11), (1, 4)], cor, outline=N)
    d.line([(2, 10), (2, 5), (5, 2), (10, 2)], luz)
    d.line((5, 13, 10, 13), luz)
    d.line([(13, 5), (13, 10), (11, 12)], N)
    d.point((4, 12), W)
    d.point((11, 3), W)
    simbolo(d, tipo, 7, 7, luz)
    d.point((3, 5), W)
    d.point((11, 11), W)
    d.point((12, 4), cor)
    d.point((4, 12), luz)
    return im


def baga(tipo, cor, luz):
    im, d = tela(16, 16)
    d.polygon([(6, 6), (5, 3), (7, 1), (12, 1), (10, 4), (8, 6)], G, outline=N)
    desenho = {
        "fogo": [(3, 7), (6, 4), (10, 5), (12, 8), (10, 11), (7, 14), (4, 13), (2, 10)],
        "agua": [(7, 4), (10, 6), (13, 10), (12, 12), (9, 14), (5, 14), (2, 12), (2, 9)],
        "folha": [(4, 6), (7, 5), (10, 6), (13, 6), (14, 9), (12, 12), (8, 13), (4, 12), (1, 9)],
    }
    d.polygon(desenho[tipo], cor, outline=N)
    d.line([(4, 8), (5, 7), (7, 7)], luz)
    d.point((8, 8), W)
    d.line((7, 11, 9, 11), N)
    d.line([(4, 10), (5, 11), (6, 11)], luz)
    d.point((10, 8), luz)
    d.point((9, 2), Y)
    d.point((6, 4), DG)
    d.point((8, 2), G)
    d.line([(11, 9), (10, 10)], {"fogo": "#A43E53", "agua": "#367795", "folha": DG}[tipo])
    d.point((5, 9), cor)
    d.point((10, 7), luz)
    return im


def colete(especial):
    im, d = tela(16, 16)
    cor, luz = (V, P) if especial else (B, C)
    d.polygon([(3, 2), (6, 1), (7, 4), (9, 4), (10, 1), (13, 2),
               (13, 5), (14, 7), (14, 14), (1, 14), (1, 7), (3, 5)], cor, outline=N)
    d.line((3, 8, 3, 12), luz)
    d.line((8, 5, 8, 13), N)
    d.line((2, 13, 6, 13), luz)
    d.line((10, 13, 13, 13), luz)
    d.point((4, 3), W)
    d.point((11, 3), W)
    if especial:
        brilho(d, 11, 8, 2, Y, N)
        d.point((11, 8), W)
    else:
        d.rectangle((4, 6, 7, 9), C, outline=N)
        d.rectangle((9, 6, 12, 9), C, outline=N)
        d.line((4, 11, 11, 11), N)
    d.line((2, 9, 2, 12), "#45566D")
    d.point((13, 11), luz)
    d.point((7, 11), W)
    return im


def itens():
    im, d = tela(16, 16)
    d.polygon([(2, 5), (11, 4), (14, 6), (14, 11), (11, 13), (2, 12),
               (1, 10), (1, 7)], R, outline=N)
    d.line((3, 6, 11, 5), P)
    d.rectangle((4, 6, 10, 11), A, outline=N)
    d.rectangle((6, 7, 8, 10), Y)
    d.point((7, 7), W)
    d.line((2, 8, 2, 10), O)
    d.line((12, 7, 12, 10), O)
    d.point((10, 10), O)
    d.line((4, 12, 9, 12), "#A43E53")
    d.point((9, 7), "#815E4D")
    yield "item_power_band", im, "Pulseira reforçada com fivela dourada."

    im, d = tela(16, 16)
    d.polygon([(1, 10), (4, 6), (9, 6), (12, 2), (14, 4), (13, 7),
               (10, 10), (6, 10), (5, 14), (3, 11)], C, outline=N)
    d.line([(3, 9), (5, 7), (10, 7), (12, 4)], W)
    d.line((7, 7, 8, 9), B)
    d.point((5, 10), B)
    d.point((11, 6), B)
    d.point((4, 11), K)
    d.line([(6, 9), (8, 8), (10, 8)], "#367795")
    d.point((12, 5), "#E1FBFF")
    yield "item_focus_sash", im, "Faixa comprida com pontas soltas."

    im, d = tela(16, 16)
    d.polygon([(3, 4), (5, 2), (10, 2), (12, 4), (12, 8), (10, 11),
               (9, 14), (6, 14), (5, 11), (3, 8)], R, outline=N)
    d.polygon([(4, 5), (7, 7), (9, 7), (11, 5), (11, 8),
               (9, 10), (8, 13), (7, 13), (6, 10), (4, 8)], K)
    d.line((7, 4, 9, 5), S)
    d.point((6, 8), O)
    d.point((9, 8), O)
    d.line((7, 11, 8, 11), S)
    d.point((5, 4), P)
    d.line((8, 2, 9, 0), N)
    d.line((3, 5, 3, 7), "#A43E53")
    d.point((9, 12), "#A47055")
    d.point((7, 9), "#E7BA83")
    yield "item_leftovers", im, "Miolo de maçã mordida."
    for nome, tipo, cor, luz in [
        ("chama", "fogo", R, A), ("gota", "agua", B, C),
        ("prisma", "raio", V, Y), ("terra", "terra", O, K),
    ]:
        yield f"item_placa_{nome}", placa(tipo, cor, luz), f"Placa elemental de {nome}."
    yield "item_colete_fisico", colete(False), "Colete físico com duas placas."
    yield "item_colete_especial", colete(True), "Colete especial com broche."
    for nome, tipo, cor, luz in [
        ("fogo", "fogo", R, A), ("agua", "agua", B, C), ("planta", "folha", G, Y),
    ]:
        yield f"baga_{nome}", baga(tipo, cor, luz), f"Baga de proteção de {nome}."


def selo_terreno(tipo, cor, luz):
    im, d = tela(16, 16)
    d.ellipse((1, 1, 14, 14), cor, outline=N)
    d.arc((2, 2, 13, 13), 185, 285, luz)
    d.arc((2, 2, 13, 13), 10, 115, N)
    d.point((4, 4), W)
    d.point((11, 11), luz)
    d.point((7, 2), "#E1FBFF")
    d.point((8, 13), "#A47055")
    if tipo in ("raio", "folha"):
        simbolo(d, tipo, 7, 7, luz)
    elif tipo == "nevoa":
        for x, y, comprimento in [(4, 5, 6), (3, 8, 9), (5, 10, 5)]:
            d.line((x, y, x+comprimento, y), luz)
    else:
        d.arc((3, 3, 12, 12), 15, 345, luz)
        d.arc((5, 5, 10, 10), 175, 450, luz)
        d.point((8, 7), W)
    return im


def faixa_terreno(tipo, cor, luz, f):
    im, d = tela(240, 48)
    for i, (x, y) in enumerate([(8, 28), (22, 15), (38, 35), (57, 27),
                                (77, 42), (106, 42), (136, 42), (161, 39),
                                (185, 26), (207, 35), (222, 17), (225, 31)]):
        pulso = (f+i)%4
        if tipo == "raio":
            d.line([(x-5, y-1), (x-3, y-2), (x, y-2)], B)
            d.point((x+5, y-1), W)
            d.line([(x-4, y+3), (x-1, y), (x+1, y+1), (x+4, y-3)], cor)
            d.line([(x-5, y+4), (x-3, y+4)], Y)
            d.point((x+6, y-3), cor)
            if pulso in (1, 2):
                brilho(d, x+4, y-3, min(1+pulso, 2) if y >= 40 else 1+pulso, luz)
        elif tipo == "folha":
            d.polygon([(x-6, y+1), (x-5, y-2), (x-2, y-3), (x-3, y)],
                      "#77A96C")
            d.line((x-4, y, x-1, y-2), "#AFE480")
            d.line([(x-4, y), (x-1, y+3), (x+pulso-1, y-4)], cor)
            d.line([(x-1, y+3), (x+3, y-1)], luz)
            d.point((x+5, y+3), cor)
            d.line([(x-4, y+3), (x-3, y+1)], luz)
            d.point((x+3, y-2), Y if pulso == 2 else cor)
        elif tipo == "nevoa":
            d.line([(x-8+f, y+2), (x-5+f, y+4), (x-2+f, y+4)], "#608696")
            d.point((x+7+f, y+1), "#CFE4EE")
            d.line((x-7+f, y, x+5+f, y), luz)
            d.line((x-5+f, y+2, x+9+f, y+2), cor)
            d.line((x+f, y+4, x+8+f, y+4), cor)
            d.line([(x-6+f, y-1), (x-2+f, y-3), (x+5+f, y-3)], C)
            d.line((x-3+f, y+1, x+3+f, y+1), W)
            d.point((x+9+f, y-2), luz)
        else:
            largura = 4+pulso
            d.line([(x-7, y+2), (x-5, y+4), (x-2, y+4)], "#A64AD1")
            d.line([(x+2, y-2), (x+4, y-4), (x+6, y-4)], B)
            d.arc((x-largura, y-3, x+largura, y+3), 5, 345, cor)
            d.line((x-2, y-3, x+2, y-3), luz)
            d.point((x, y), luz)
            d.arc((x-largura+2, y-2, x+largura-2, y+2), 185, 355, C)
            d.point((x+largura+1, y-2), P)
            if pulso == 2:
                d.point((x-3, y-4), W)
    return im


def terrenos():
    for nome, tipo, cor, luz in [
        ("eletrico", "raio", A, Y), ("relvado", "folha", DG, G),
        ("nevoa", "nevoa", B, C), ("psiquico", "onda", V, P),
    ]:
        prefixo = f"terreno_{nome}"
        yield f"{prefixo}_icone", selo_terreno(tipo, cor, luz), "Selo de terreno ativo."
        yield from quadros(f"{prefixo}_faixa", [faixa_terreno(tipo, cor, luz, f) for f in range(4)],
                           "Efeito de chão com área central livre.", 160)


def recarga_icone():
    im, d = tela(16, 16)
    d.polygon([(3, 2), (12, 2), (12, 5), (9, 8), (12, 11), (12, 13),
               (3, 13), (3, 11), (6, 8), (3, 5)], C, outline=N)
    d.rectangle((2, 1, 13, 3), B, outline=N)
    d.rectangle((2, 12, 13, 14), B, outline=N)
    d.polygon([(5, 5), (10, 5), (7, 7)], A)
    d.polygon([(5, 11), (7, 9), (10, 11)], Y)
    d.point((7, 8), W)
    d.line((4, 4, 4, 5), W)
    d.line((11, 10, 11, 11), B)
    d.point((3, 2), C)
    d.point((12, 13), C)
    d.point((5, 5), "#D76D32")
    d.point((9, 11), W)
    d.line((5, 2, 10, 2), "#367795")
    return im


def recarga_aura(f):
    im, d = tela(48, 48)
    for i, (x, y) in enumerate([(8, 32), (36, 35), (13, 22), (30, 17)]):
        y -= (i+f)%4 * 3
        d.polygon([(x-5, y+1), (x-5, y-2), (x-2, y-3), (x, y-5), (x+4, y-4),
                   (x+6, y), (x+3, y+2), (x-2, y+2)], "#7694AA", outline=N)
        d.line([(x-3, y-1), (x-1, y-2), (x+2, y-3)], "#B8D1DB")
        d.point((x+4, y-5), S)
        d.line([(x-3, y+1), (x-1, y), (x+1, y)], B)
        d.point((x+3, y-2), C)
        d.point((x+5, y-6), C)
        d.line((x-5, y+3, x-3, y+3), "#7694AA")
        d.arc((x-6, y-7, x+2, y+1), 174, 277, "#ABC4D7")
        d.arc((x+2, y-4, x+8, y+4), 310, 105, B)
        d.point((x-5, y+5), "#B8D1DB")
    return im


def efeito16(tipo, f):
    im, d = tela(16, 16)
    if tipo == "cura":
        simbolo(d, "coracao", 7, 9-f*2, G, "#B2E98C")
        x, y = 12, 5-f
        d.line((x-1, y, x+1, y), DG)
        d.line((x, y-1, x, y+1), DG)
        d.point((x, y), Y)
        d.point((4, 12-f*2), DG)
        d.point((7, 11-f*2), "#B2E98C")
        d.point((2+f, 3+f), C)
        d.point((10, 10-f*2), "#7FCDA6")
        d.point((5, 2+f), "#B2E98C")
    else:
        brilho(d, 7, 8, (3, 6, 4)[f], (A, Y, C)[f], N)
        brilho(d, 7, 8, 2, W)
        d.point((2+f, 4-f), A)
        d.point((12+f, 12), C)
        d.point((3, 11-f), Y)
        d.point((5+f, 12), V)
        d.point((9-f, 4), P)
        d.point((11+f, 3), W)
        if f == 1:
            d.point((5, 6), C)
            d.point((9, 10), C)
    return im


def combate():
    yield "recarga_icone", recarga_icone(), "Ampulheta de turno de recarga."
    yield from quadros("recarga_aura", [recarga_aura(f) for f in range(4)], "Fumaça de recarga subindo.", 120)
    im, d = tela(24, 24)
    d.polygon([ponto(11, 11, 11 if i%2 == 0 else 7, -pi/2+i*pi/5)
               for i in range(10)], A, outline=N)
    d.polygon([ponto(11, 11, 9 if i%2 == 0 else 6, -pi/2+i*pi/5)
               for i in range(10)], Y)
    d.rectangle((10, 6, 12, 12), N)
    d.rectangle((10, 14, 12, 16), N)
    d.point((13, 6), W)
    d.line([(4, 10), (8, 9), (10, 5)], W)
    d.line([(14, 17), (16, 18), (16, 14)], O)
    d.point((17, 10), W)
    d.point((7, 14), A)
    d.line([(4, 11), (6, 14), (5, 18)], "#FFD18D")
    d.point((16, 11), "#FFF7D2")
    d.point((11, 4), A)
    yield "golpe_novo", im, "Estrela com exclamação de golpe aprendido."
    yield from quadros("item_ativado", [efeito16("item", f) for f in range(3)], "Brilho breve de item.", 100)
    yield from quadros("cura_sobras", [efeito16("cura", f) for f in range(3)], "Coração de cura subindo.")


def aura_campeao(f):
    im, d = tela(96, 96)
    for i in range(14):
        a = i*pi/7 + f*pi/42
        x, y = ponto(48, 51, 39, a)
        y = round(51+(y-51)*0.79)
        h = 8+(i+f*2)%8
        if i%2 == 0:
            d.line([(x-5, y+2), (x-2, y+4), (x+2, y+4), (x+5, y+2)], "#983F54")
        if (i+f)%3 == 1:
            brilho(d, x+1, y-h-4, 2, Y)
        curva = (i+f)%3-1
        d.polygon([(x-4, y), (x-4, y-4), (x-2, y-6), (x-1+curva, y-h),
                   (x+2, y-6), (x+4, y-7), (x+4, y-2), (x+2, y+2)], R, outline=N)
        d.polygon([(x-2, y), (x-2, y-4), (x+curva, y-h+4), (x+1, y-4),
                   (x+3, y-5), (x+2, y)], A)
        d.line((x, y-2, x, y-4), W)
        d.line([(x-3, y-1), (x-3, y-3), (x-2, y-5)], O)
        d.point((x+2, y-5), Y)
        d.line([(x+3, y+1), (x+4, y-2), (x+4, y-4)], "#F0A787")
        d.point((x-5, y-3), "#CB5670")
        d.point((x-3, y-h-1), A)
        if (i+f)%2 == 0:
            d.point((x+3, y-h-3), W)
        if (i+f)%3 == 0:
            d.point((x+2, y-h-2), Y)
    return im


def campeoes():
    yield from quadros("fase2_aura", [aura_campeao(f) for f in range(6)], "Anel ascendente de chamas.", 120)
    yield "fase2_banner", faixa(240, R, A, aviso=True), "Faixa de aviso com espaço para texto."
    yield "coroa_campeao", coroa(24), "Coroa dourada de campeão."


def ovo(shiny):
    im, d = tela(24, 24)
    cor, luz = (A, Y) if shiny else (G, C)
    d.polygon([(10, 2), (13, 2), (16, 4), (19, 9), (20, 14), (19, 18),
               (16, 21), (8, 21), (5, 19), (3, 15), (4, 10), (7, 5)], K, outline=N)
    d.line([(6, 15), (7, 18), (10, 19), (15, 19), (17, 17)], S)
    d.polygon([(7, 12), (9, 9), (12, 10), (13, 12), (12, 15), (8, 16)], cor)
    d.point((10, 11), luz)
    d.ellipse((13, 6, 15, 8), cor)
    d.point((16, 15), cor)
    d.line([(6, 10), (7, 7), (9, 5)], W)
    d.line([(14, 20), (17, 19), (18, 16)], A if shiny else "#B1B597")
    d.point((9, 14), DG if not shiny else O)
    d.point((15, 10), luz)
    d.point((6, 16), luz)
    d.line([(8, 17), (10, 18), (13, 18)], "#E8D8A7")
    d.point((11, 6), W)
    d.point((14, 13), A if shiny else "#7FCDA6")
    d.point((17, 12), S)
    for x, y, r in [(4, 5, 2), (19, 6, 3), (21, 17, 2)]:
        brilho(d, x, y, r, A if shiny else B)
        d.point((x, y), Y if shiny else W)
    return im


def criacao():
    yield "ovo_herdado", ovo(False), "Ovo com golpe ou passiva herdados."
    yield "ovo_shiny", ovo(True), "Ovo raro com brilhos dourados."
    for nome, tipo, cor, luz in [
        ("golpe", "raio", A, Y), ("passiva", "escudo", B, C),
    ]:
        im, d = tela(12, 12)
        simbolo(d, tipo, 5, 5, cor, luz)
        d.point((10, 2), Y)
        d.point((9, 1), A)
        d.point((5, 3), W)
        d.point((5, 7), A if tipo == "golpe" else B)
        d.point((4, 9), O if tipo == "golpe" else "#367795")
        d.point((8, 5), Y if tipo == "golpe" else C)
        yield f"heranca_{nome}", im, f"Indicador de {nome} herdado."


# Contrato de dimensões independente das rotinas de desenho.
GRUPOS = [
    ("evolucao", evolucao, [(24, 24)]*4 + [(16, 16)]*4 + [(96, 96)]*6 +
     [(120, 120)]*6 + [(200, 32)] + [(8, 8)]*6 + [(64, 64)]*4 + [(32, 32)]*6),
    ("itens", itens, [(16, 16)]*12),
    ("combate", combate, [(16, 16)] + [(48, 48)]*4 + [(24, 24)] + [(16, 16)]*6),
    ("campeoes", campeoes, [(96, 96)]*6 + [(240, 32), (24, 24)]),
    ("terrenos", terrenos, ([(16, 16)] + [(240, 48)]*4)*4),
    ("criacao", criacao, [(24, 24)]*2 + [(12, 12)]*2),
]


def indexar(im):
    pixels = list(im.get_flattened_data())
    if {p[3] for p in pixels} != {0, 255}:
        raise ValueError("Sprite deve conter somente alfa 0 e 255 e usar ambos.")
    cores = [(0, 0, 0, 0)] + sorted({p for p in pixels if p[3]})
    if len(cores) > 16:
        raise ValueError("Paleta do sprite excede 16 entradas.")
    indice = {p: i for i, p in enumerate(cores)}
    paleta = Image.new("P", im.size)
    paleta.putpalette([c for p in cores for c in p[:3]])
    paleta.putdata([indice[p] for p in pixels])
    paleta.info["transparency"] = 0
    return paleta


def folha(assets):
    max_w = 1536
    linhas = []
    linha = []
    largura = 0
    for nome, im, _ in assets:
        w = max(3*im.width+16, len(nome)*7+16)
        if largura+w > max_w:
            linhas.append(linha)
            linha, largura = [], 0
        linha.append((nome, im, w))
        largura += w
    linhas.append(linha)
    alturas = [max(im.height for _, im, _ in l)*3+30 for l in linhas]
    resultado = Image.new("RGB", (max(sum(w for _, _, w in l) for l in linhas),
                                 sum(alturas)), "#E4E3DB")
    d = ImageDraw.Draw(resultado)
    y = 0
    for linha, altura in zip(linhas, alturas):
        x = 0
        for nome, im, w in linha:
            d.text((x+8, y+4), nome, fill=N)
            imagem = im.convert("RGBA").resize((im.width*3, im.height*3), Image.Resampling.NEAREST)
            d.rectangle((x+8, y+22, x+7+imagem.width, y+21+imagem.height), "#C8C7BE")
            resultado.paste(imagem, (x+8, y+22), imagem)
            x += w
        y += altura
    return resultado


def leia_me(grupo, assets):
    titulo = {"evolucao": "Evolução", "itens": "Itens e bagas", "terrenos": "Terrenos",
              "combate": "Combate", "campeoes": "Campeões", "criacao": "Criação"}
    linhas = [f"# Arte da Fase 8 — {titulo[grupo]}", "",
              "PNG indexados com transparência binária. A folha usa ampliação 3× por nearest-neighbor.",
              "", "| Arquivo | Tamanho | Uso | Paleta RGB565 / RGB888 |", "|---|---:|---|---|"]
    for nome, im, uso in assets:
        paleta = im.getpalette()
        cores = []
        for i in range(3, len(paleta), 3):
            r, g, b = paleta[i:i+3]
            rgb565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            cores.append(f"`0x{rgb565:04X}` / `#{r:02X}{g:02X}{b:02X}`")
        linhas.append(f"| `{nome}.png` | {im.width}×{im.height} | {uso} | {', '.join(cores)} |")
    linhas += ["", "Índice 0 transparente. Gere com `python tools/arte_fase8.py` e confira com `--validar`.", ""]
    return "\n".join(linhas)


def validar(caminho, esperado):
    with Image.open(caminho) as im:
        if (im.mode, im.size, im.tobytes()) != (esperado.mode, esperado.size, esperado.tobytes()):
            raise ValueError(f"Modo, dimensões ou pixels divergentes: {caminho}")
        if im.mode == "P":
            paleta = im.getpalette()
            alfas = {v for _, v in im.convert("RGBA").getchannel("A").getcolors()}
            if (paleta != esperado.getpalette() or len(paleta) > 48
                    or im.info.get("transparency") != 0 or alfas != {0, 255}):
                raise ValueError(f"Paleta física ou transparência inválida: {caminho}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--validar", action="store_true", help="Confere a arte em disco sem gravar.")
    args = parser.parse_args()
    total = 0
    for grupo, produzir, dimensoes in GRUPOS:
        assets = [(nome, indexar(im), uso) for nome, im, uso in produzir()]
        if ([im.size for _, im, _ in assets] != dimensoes
                or len({nome for nome, _, _ in assets}) != len(dimensoes)):
            raise ValueError(f"Dimensões, contagem ou nomes inválidos em {grupo}.")
        pasta = ROOT / grupo
        imagens = [(nome, im) for nome, im, _ in assets] + [("folha", folha(assets))]
        documento = leia_me(grupo, assets)
        if not args.validar:
            pasta.mkdir(parents=True, exist_ok=True)
            for nome, im in imagens:
                im.save(pasta / f"{nome}.png")
            (pasta / "LEIAME.md").write_text(documento, encoding="utf-8", newline="\n")
        for nome, im in imagens:
            validar(pasta / f"{nome}.png", im)
        if (pasta / "LEIAME.md").read_text(encoding="utf-8") != documento:
            raise ValueError(f"Inventário divergente em {grupo}.")
        total += len(assets)
        print(f"{grupo}: {len(assets)} recursos e 1 folha validados.")
    print(f"Total: {total} recursos e {len(GRUPOS)} folhas validados.")


if __name__ == "__main__":
    main()
