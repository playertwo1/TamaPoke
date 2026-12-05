"""Desenha e valida a arte da fazenda e da Bolsa no tamanho nativo."""
import argparse
import math
import random
from pathlib import Path

from PIL import Image, ImageColor, ImageDraw, ImageOps

ROOT = Path(__file__).resolve().parents[1] / "docs/arte"
MARINHO = "#29465C"
AMBAR = "#E8A23C"
CREME = "#F2EFE1"
VERDE = "#58B868"

# Céu, horizonte, relva (3), contorno, madeira (2), terra (2),
# celeiro (2), água (2), luz e acento.
HORARIOS = {
    "dia": "AAD6E4 DFEDD4 9BC575 A7CD81 75A660 29465C A47055 D7AE75 CCAF77 E1C790 B96652 DE8B68 5797A5 9BD2D3 F8F0CD ED8AA8",
    "tarde": "E7A185 F9D5A0 B6AE66 C1B875 968B53 443B52 A56550 E1A667 C99965 E4B77E AA5352 E07B61 74839D C5AFBB FFF0C4 F3A585",
    "noite": "172B48 263E59 3D6565 466E6D 315457 20334D 626078 8B8393 64687B 777B8C 62516C 89708A 355B7B 759EAC F2DEAD C197A9",
}


def fazenda(hora):
    im = Image.new("P", (240, 240))
    im.putpalette(bytes.fromhex(HORARIOS[hora]))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 37, 239, 64), 1)
    if hora == "noite":
        d.ellipse((155, 14, 168, 27), 14)
        d.ellipse((160, 11, 171, 23), 0)
        for x, y in [(64, 17), (82, 33), (119, 12), (183, 29), (195, 19)]:
            d.point((x, y), 14)
    else:
        d.ellipse((155, 14, 168, 27), 14)
        for x, y in [(58, 26), (180, 36)]:
            d.polygon([(x, y), (x+4, y-4), (x+10, y-4), (x+13, y-1),
                       (x+19, y-1), (x+22, y+2), (x, y+2)], 14)
    d.polygon([(0, 61), (18, 48), (32, 45), (49, 49), (73, 60),
               (95, 62), (155, 61), (177, 49), (195, 45), (217, 52),
               (239, 46), (239, 239), (0, 239)], 2)
    d.rectangle((0, 63, 239, 86), 3)

    # Caminho curto junto à borda inferior e gramado contínuo no miolo.
    caminho = [(93, 239), (103, 221), (110, 214), (121, 210), (134, 213),
               (139, 219), (128, 222), (126, 229), (131, 239)]
    d.polygon(caminho, 9, outline=8)
    d.line([(98, 238), (107, 224), (114, 217), (126, 215)], 8)
    for x, y in [(113, 228), (121, 220), (103, 235), (122, 235)]:
        d.line((x, y, x+2, y), 8)

    # Celeiro em três planos, com porta dupla e janela de feno.
    d.ellipse((101, 73, 150, 83), 4)
    d.polygon([(108, 55), (124, 39), (140, 55), (140, 76), (108, 76)], 11, outline=5)
    d.polygon([(140, 55), (151, 50), (151, 71), (140, 76)], 10, outline=5)
    d.polygon([(103, 56), (114, 41), (124, 35), (139, 33), (149, 39),
               (156, 51), (142, 58), (131, 44), (124, 40), (119, 44),
               (109, 57)], 10, outline=5)
    d.line([(115, 42), (124, 37), (139, 35), (148, 40), (154, 50)], 11)
    d.line((141, 54, 153, 49), 11)
    d.rectangle((119, 49, 128, 56), 7, outline=5)
    d.line((123, 50, 123, 55), 5)
    for x in (111, 115, 132, 136):
        d.line((x, 59, x, 74), 10)
    d.rectangle((118, 60, 131, 76), 6, outline=5)
    d.line((124, 61, 124, 75), 5)
    d.line((119, 62, 123, 66), 7)
    d.line((126, 66, 130, 62), 7)

    # Cerca em perspectiva nas laterais da clareira.
    for postes in (
        [(16, 108), (25, 92), (40, 82), (58, 76), (77, 75), (96, 75)],
        [(152, 78), (173, 78), (192, 82), (208, 92), (224, 109)],
    ):
        for altura in (0, 6):
            trilho = [(x, y+altura) for x, y in postes]
            d.line(trilho, 6, width=4)
            d.line([(x, y-1) for x, y in trilho], 7)
        for x, y in postes:
            d.polygon([(x-2, y+11), (x-2, y-4), (x, y-6), (x+2, y-4),
                       (x+2, y+11)], 7, outline=6)
            d.point((x, y+5), 5)

    # Lago raso com margem de terra e reflexos curtos.
    lago = [(211, 112), (223, 114), (229, 120), (228, 126), (222, 132),
            (209, 134), (196, 132), (190, 127), (191, 121), (200, 116)]
    d.polygon(lago, 8, outline=4)
    d.polygon([(211, 114), (223, 116), (227, 121), (226, 126), (220, 130),
               (210, 132), (198, 130), (193, 126), (194, 122)], 12)
    for x, y, largura in [(200, 121, 7), (213, 118, 5), (216, 125, 8), (201, 128, 4)]:
        d.line((x, y, x+largura, y), 13)
    for x, y in [(194, 128), (225, 119), (225, 129)]:
        d.line([(x-1, y-3), (x, y), (x+2, y-4)], 4)

    d.ellipse((23, 84, 66, 96), 4)
    arvore = arvore_sprite(False)
    mapa = {MARINHO: 5, "#A47055": 6, "#D7AE75": 7, "#527F56": 4,
            "#86AF61": 2, "#B8D781": 3}
    for y in range(48):
        for x in range(48):
            r, g, b, a = arvore.getpixel((x, y))
            if a:
                im.putpixel((20+x, 45+y), mapa[f"#{r:02X}{g:02X}{b:02X}"])
    for x, y in [(78, 68), (174, 72), (196, 71), (44, 169), (194, 174), (72, 206)]:
        d.polygon([(x-9, y), (x-7, y-5), (x-4, y-6), (x-1, y-5),
                   (x+2, y-9), (x+6, y-8), (x+10, y-3), (x+9, y+2),
                   (x-7, y+2)], 4)
        d.line([(x-6, y-3), (x-4, y-4), (x-1, y-3), (x+2, y-6), (x+5, y-6)], 3)
    for x, y in [(38, 106), (50, 112), (37, 150), (58, 188), (81, 217),
                 (155, 204), (180, 186), (204, 153), (198, 101), (163, 89)]:
        d.line((x, y, x, y+4), 4)
        d.point((x+1, y+3), 4)
        d.line((x-1, y, x+1, y), 15)
        d.point((x, y-1), 14)
    for x, y in [(43, 131), (199, 147), (58, 185), (174, 192)]:
        d.polygon([(x-3, y), (x-1, y-2), (x+2, y-2), (x+4, y), (x+2, y+1),
                   (x-2, y+1)], 8, outline=4)
    rng = random.Random(19)
    for _ in range(145):
        x, y = rng.randrange(7, 233), rng.randrange(88, 239)
        borda = x < 68 or x > 175 or y > 206 or y < 104
        if im.getpixel((x, y)) == 2:
            cor = 4 if borda else 3
            d.point((x, y), cor)
            if borda and im.getpixel((x+2, y+1)) == 2:
                d.point((x+2, y+1), cor)
    return detalhar_fazenda(im)


def detalhar_fazenda(base):
    """Acrescenta traços de 1 px sobre a composição ampliada."""
    im = base.resize((480, 480), Image.Resampling.NEAREST)
    d = ImageDraw.Draw(im)

    # Fileiras desencontradas de telhas e frisos de madeira.
    for y, inicio, fim in [(75, 249, 288), (81, 258, 298), (88, 267, 304),
                           (95, 272, 308), (102, 279, 303)]:
        for x in range(inicio, fim, 8):
            if im.getpixel((x, y)) == 10 and im.getpixel((x+3, y)) == 10:
                d.line((x, y, x+3, y), 11)
    for x, y in [(222, 125), (225, 139), (231, 131), (269, 129), (274, 139),
                 (284, 120), (291, 133), (297, 115)]:
        if all(im.getpixel((x, y+k)) in (10, 11) for k in range(4)):
            d.line((x, y, x, y+3), 6)
    d.point((244, 140), 14)
    d.point((255, 140), 14)
    d.line((241, 104, 246, 104), 14)

    # Veios e pregos nas travessas, seguindo a madeira existente.
    rng = random.Random(28)
    for x0, x1 in [(31, 196), (305, 447)]:
        for x in range(x0, x1, 6):
            for y in range(146, 237):
                if im.getpixel((x, y)) == 6 and im.getpixel((x+3, y)) == 6:
                    if rng.randrange(4) == 0:
                        d.line((x, y, x+3, y), 7)
        for x in range(x0+1, x1, 11):
            for y in range(148, 236):
                if im.getpixel((x, y)) == 7 and im.getpixel((x, y-2)) == 7:
                    if rng.randrange(12) == 0:
                        d.point((x, y), 5)

    # Ondulações, nenúfares e junco dentro da margem do lago.
    for x, y, largura in [(398, 246, 9), (414, 240, 5), (433, 253, 10),
                          (408, 259, 7), (443, 245, 3), (390, 252, 4)]:
        d.line((x, y, x+largura, y), 13)
    for x, y in [(409, 250), (432, 244)]:
        d.polygon([(x-4, y), (x-2, y-2), (x+3, y-2), (x+5, y),
                   (x+2, y+2), (x-3, y+2)], 4)
        d.line((x-2, y-1, x+1, y-1), 3)
        d.point((x+2, y-2), 15)

    # Tufos miúdos ao longo das bordas e cascalho no caminho.
    for _ in range(220):
        x, y = rng.randrange(18, 462), rng.randrange(191, 477)
        if x < 129 or x > 350 or y > 415:
            if im.getpixel((x, y)) == 2 and im.getpixel((x+3, y)) == 2:
                d.line([(x, y), (x+1, y+2), (x+3, y-1)], 3)
            elif im.getpixel((x, y)) == 9:
                d.point((x, y), 8)
    # Cancela aberta e pedras na entrada, com o caminho livre.
    for x, largura, direcao in [(166, 29, 1), (282, 29, -1)]:
        fim = x + largura * direcao
        for y in (433, 446):
            d.line([(x, y), (fim, y+4)], 6, width=5)
            d.line([(x, y-1), (fim, y+3)], 7)
        d.line([(x, 430), (fim, 451)], 6, width=3)
        for px, dy in [(x, 0), (fim, 4)]:
            d.polygon([(px-3, 453+dy), (px-3, 425+dy), (px, 422+dy),
                       (px+3, 425+dy), (px+3, 453+dy)], 7, outline=6)
            d.line((px-1, 427+dy, px-1, 443+dy), 9)
            d.point((px+1, 435+dy), 5)
    for x, y in [(201, 470), (247, 469), (232, 440), (213, 456), (253, 434)]:
        d.polygon([(x-3, y), (x-1, y-2), (x+2, y-2), (x+4, y),
                   (x+1, y+2), (x-2, y+1)], 8)
        d.line((x-1, y-1, x+1, y-1), 7)

    # Canteiros baixos, pedras e folhas junto aos limites da clareira.
    for x, y in [(57, 251), (83, 297), (104, 373), (148, 409),
                 (339, 411), (381, 354), (415, 302), (367, 195)]:
        d.ellipse((x-12, y+1, x+13, y+7), 3)
        for dx, dy in [(-8, 2), (-2, -1), (5, 1), (9, 3)]:
            px, py = x+dx, y+dy
            d.line([(px-2, py+3), (px, py+5), (px+2, py+2)], 4)
        for dx, dy in [(-6, 0), (0, -3), (6, -1)]:
            d.line((x+dx, y+dy, x+dx, y+dy+4), 4)
            d.line((x+dx-1, y+dy, x+dx+1, y+dy), 15)
            d.point((x+dx, y+dy-1), 14)
    for x, y in [(90, 157), (111, 181), (397, 280), (404, 276),
                 (117, 337), (370, 376)]:
        d.polygon([(x-4, y+1), (x-2, y-2), (x+2, y-2), (x+5, y),
                   (x+2, y+2)], 8, outline=4)
        d.line((x-1, y-1, x+2, y-1), 7)

    # Mezanino do celeiro com caixilho e luz quente ao anoitecer.
    d.rectangle((239, 99, 255, 112), 5)
    d.rectangle((241, 101, 253, 110), 7)
    d.rectangle((242, 102, 252, 109), 14)
    d.line((247, 101, 247, 110), 6)
    d.line((241, 106, 253, 106), 6)
    d.line((238, 112, 256, 112), 11)
    return im


def sprite(w, h):
    im = Image.new("RGBA", (w, h))
    return im, ImageDraw.Draw(im)


def arvore_sprite(vento):
    im, d = sprite(48, 48)
    d.polygon([(15, 44), (20, 40), (21, 28), (29, 28), (28, 40),
               (33, 44), (28, 45), (24, 43), (20, 45)], "#A47055", outline=MARINHO)
    d.line([(22, 41), (24, 37), (24, 32)], "#D7AE75")
    copa, c = sprite(48, 48)
    c.polygon([(4, 22), (5, 17), (10, 13), (12, 7), (17, 4), (24, 4),
               (28, 6), (34, 6), (39, 10), (40, 15), (44, 18), (45, 24),
               (43, 29), (38, 32), (31, 32), (27, 35), (20, 35), (15, 32),
               (10, 32), (5, 29)], "#527F56", outline=MARINHO)
    c.polygon([(6, 21), (10, 17), (13, 16), (14, 10), (18, 6), (23, 6),
               (29, 9), (34, 8), (38, 12), (38, 17), (43, 21), (42, 25),
               (36, 28), (31, 26), (26, 31), (19, 31), (15, 27), (9, 28),
               (6, 25)], "#86AF61")
    for x, y in [(16, 12), (24, 10), (31, 15), (11, 21), (24, 22), (36, 21)]:
        c.line([(x, y+1), (x+1, y), (x+3, y)], "#B8D781")
        c.point((x+4, y+3), "#527F56")
        c.line([(x-1, y+4), (x, y+5), (x+2, y+5)], "#527F56")
    for x, y in [(11, 17), (19, 8), (26, 14), (35, 13), (16, 24), (29, 29)]:
        c.line([(x, y), (x+2, y-1), (x+4, y)], "#B8D781")
        c.point((x+2, y+1), "#527F56")
    d.point((25, 39), "#D7AE75")
    d.line((23, 40, 22, 43), MARINHO)
    im.alpha_composite(copa, (int(vento), 0))
    return im


def aderecos():
    for quadro in range(2):
        yield f"prop_arvore_f{quadro}", arvore_sprite(quadro), "Árvore com tronco fixo e copa que balança 1 px."
    for variante, cor in zip("abc", ("#ED8AA8", "#FFF078", "#9CE8F0")):
        im, d = sprite(16, 16)
        d.polygon([(7, 14), (7, 10), (4, 9), (3, 10), (4, 12), (7, 13),
                   (7, 8), (9, 8), (9, 11), (12, 9), (13, 10),
                   (12, 12), (9, 13), (9, 14)], VERDE, outline=MARINHO)
        d.polygon([(6, 2), (9, 2), (10, 4), (12, 5), (12, 7), (10, 8),
                   (9, 10), (6, 10), (5, 8), (3, 7), (3, 5), (5, 4)],
                  cor, outline=MARINHO)
        d.rectangle((7, 5, 8, 6), AMBAR)
        d.point((6, 4), CREME)
        d.point((8, 5), "#FFF0A5")
        d.point((10, 7), CREME)
        d.line((5, 10, 6, 11), "#A3D982")
        d.point((11, 11), "#A3D982")
        yield f"prop_flor_{variante}", im, "Flor decorativa."
    im, d = sprite(16, 16)
    d.ellipse((2, 2, 13, 13), "#E8503A", outline=MARINHO)
    d.arc((2, 2, 13, 13), 18, 155, "#AA4A58", width=2)
    d.line([(3, 10), (6, 10), (10, 6), (11, 4)], "#FFF078", width=2)
    d.line((5, 5, 7, 4), CREME)
    d.line([(7, 11), (9, 10), (11, 8)], "#AA4A58")
    d.point((10, 11), "#F47B63")
    d.point((8, 3), "#F47B63")
    d.ellipse((2, 2, 13, 13), outline=MARINHO)
    yield "prop_bola", im, "Brinquedo de chão."
    im, d = sprite(32, 24)
    d.polygon([(2, 10), (6, 6), (25, 6), (29, 10), (26, 19), (23, 21),
               (8, 21), (5, 19)], "#4C98B8", outline=MARINHO)
    d.polygon([(5, 13), (9, 15), (25, 15), (27, 13), (25, 19),
               (23, 20), (8, 20)], "#367795")
    d.polygon([(3, 10), (7, 6), (24, 6), (28, 10), (25, 13), (6, 13)],
              "#9CE8F0", outline=MARINHO)
    d.polygon([(7, 10), (9, 8), (22, 8), (24, 10), (22, 11), (9, 11)], "#A47055")
    for p in [(9, 9), (13, 10), (16, 9), (20, 10), (22, 9)]:
        d.point(p, "#D7AE75")
    d.line((10, 17, 16, 17), "#9CE8F0")
    d.line((11, 18, 15, 18), "#9CE8F0")
    d.line((22, 16, 21, 19), "#4C98B8")
    d.point((24, 17), CREME)
    d.point((7, 15), "#9CE8F0")
    d.point((10, 10), "#F0CA83")
    d.point((18, 9), "#F0CA83")
    yield "prop_comedouro", im, "Tigela com ração."
    im, d = sprite(32, 12)
    for y in range(1, 11):
        for x in range(1, 31):
            if (x+y) % 2 == 0 and ((x-15.5)/15)**2 + ((y-5.5)/5)**2 <= 1:
                cor = MARINHO if ((x-15.5)/12)**2 + ((y-5.5)/3)**2 <= 1 else "#3D626E"
                d.point((x, y), cor)
    yield "prop_sombra", im, "Sombra elíptica em xadrez de pixels."


def mochila(aberta=False, pressionada=False):
    tamanho = 48 if aberta else 24
    im, d = sprite(tamanho, tamanho)

    def forma(pontos, cor):
        d.polygon(pontos, cor, outline=MARINHO)

    couro = "#D38D52" if pressionada else "#E5AA66"
    sombra = "#A4624C"
    luz = "#FFD39A"
    if aberta:
        forma([(8, 23), (5, 16), (6, 10), (11, 6), (28, 4), (36, 6),
               (39, 10), (38, 17), (33, 23)], couro)
        forma([(8, 13), (12, 9), (28, 7), (35, 8), (37, 12),
               (34, 17), (12, 19)], sombra)
        d.line([(11, 12), (15, 10), (27, 9), (33, 10)], luz)
        forma([(6, 24), (11, 19), (31, 17), (40, 21), (43, 26),
               (41, 37), (37, 42), (14, 44), (8, 40)], couro)
        forma([(8, 24), (13, 20), (31, 19), (39, 22), (40, 26),
               (35, 31), (15, 33), (10, 30)], luz)
        forma([(11, 25), (16, 22), (31, 21), (36, 23), (37, 26),
               (32, 29), (16, 30), (12, 28)], MARINHO)
        d.line([(15, 28), (22, 26), (32, 25), (35, 26)], "#75645F", width=2)
        forma([(15, 35), (31, 33), (36, 34), (35, 39), (17, 41),
               (15, 39)], sombra)
        d.line((18, 36, 29, 35), luz)
        for x, y in [(9, 32), (10, 35), (11, 38), (18, 42), (22, 41), (30, 40), (34, 39)]:
            d.point((x, y), luz)
        d.line((11, 14, 13, 13), "#75645F")
        d.line((26, 11, 32, 10), "#75645F")
        d.rectangle((24, 35, 27, 37), AMBAR, outline=MARINHO)
        d.line([(38, 31), (37, 37), (35, 40)], sombra)
        d.line([(11, 17), (17, 16), (30, 14), (34, 12)], luz)
        for ponto in [(15, 14), (18, 13), (21, 13), (24, 12), (27, 12)]:
            d.point(ponto, "#FFDCAE")
        d.line([(16, 29), (24, 27), (31, 27)], "#92756A")
        d.point((25, 36), CREME)
        d.line((20, 38, 23, 38), luz)
        return im

    forma([(8, 6), (8, 3), (10, 2), (13, 2), (15, 3), (15, 6),
           (13, 6), (13, 4), (10, 4), (10, 6)], sombra)
    forma([(4, 12), (7, 11), (17, 11), (20, 12), (21, 19), (18, 20),
           (6, 20), (3, 19)], sombra)
    forma([(5, 9), (8, 5), (15, 5), (18, 7), (19, 11), (18, 20),
           (16, 21), (7, 21), (5, 19)], couro)
    forma([(5, 9), (8, 5), (15, 5), (18, 7), (18, 10), (15, 13),
           (8, 13), (5, 11)], luz if not pressionada else couro)
    d.line((8, 7, 13, 7), CREME if not pressionada else luz)
    forma([(8, 16), (15, 16), (16, 17), (16, 19), (8, 19)], sombra)
    d.line((9, 17, 13, 17), luz)
    d.rectangle((10, 11, 13, 14), AMBAR, outline=MARINHO)
    d.line((6, 13, 6, 17), luz)
    d.line((17, 13, 17, 18), sombra)
    d.point((11, 12), CREME)
    d.point((8, 15), luz)
    d.point((15, 15), luz)
    d.point((16, 18), AMBAR)
    if pressionada:
        deslocada, _ = sprite(24, 24)
        deslocada.alpha_composite(im, (0, 1))
        return deslocada
    return im


def simbolo_aba(tipo):
    im, d = sprite(16, 16)
    if tipo == "evolucao":
        d.polygon([(8, 3), (12, 6), (11, 11), (7, 13), (4, 8), (5, 5)],
                  "#4C98B8", outline=MARINHO)
        d.polygon([(8, 4), (11, 6), (8, 8), (5, 7)], "#9CE8F0")
        d.line((8, 8, 7, 11), "#9CE8F0")
        d.point((7, 5), CREME)
        d.line((10, 8, 9, 10), "#367795")
    elif tipo == "treino":
        d.line((4, 11, 11, 4), MARINHO, width=4)
        d.line((5, 10, 10, 5), AMBAR)
        for x, y in [(3, 9), (9, 3)]:
            d.polygon([(x, y+1), (x+1, y), (x+4, y+3), (x+3, y+4)],
                      "#8F63C4", outline=MARINHO)
            d.point((x+2, y+2), "#D7BDF2")
        d.point((8, 8), CREME)
    elif tipo == "bagas":
        d.polygon([(7, 6), (7, 4), (9, 3), (12, 3), (11, 5), (9, 6)],
                  VERDE, outline=MARINHO)
        d.ellipse((3, 6, 12, 13), "#E8503A", outline=MARINHO)
        d.line((5, 8, 7, 8), "#FFC0AC")
        d.line((8, 11, 10, 11), "#B94055")
        d.point((9, 4), "#A3D982")
        d.point((7, 9), "#FFC0AC")
    elif tipo == "segurados":
        d.polygon([(3, 5), (6, 5), (8, 8), (12, 5), (11, 9), (12, 12),
                   (8, 11), (6, 12), (3, 11)], "#ED8AA8", outline=MARINHO)
        d.line((4, 7, 6, 7), CREME)
        d.line((4, 10, 6, 10), "#BD5E83")
        d.rectangle((7, 8, 9, 10), AMBAR, outline=MARINHO)
        d.point((10, 7), CREME)
    elif tipo == "ovos":
        d.polygon([(7, 3), (9, 3), (11, 6), (12, 9), (11, 12), (9, 13),
                   (6, 13), (4, 11), (4, 8), (5, 5)], CREME, outline=MARINHO)
        d.polygon([(5, 8), (6, 7), (7, 8), (7, 9), (5, 9)], VERDE)
        d.point((8, 5), VERDE)
        d.line((9, 11, 10, 10), "#9AC483")
        d.point((10, 8), "#C5DDB1")
    else:
        d.polygon([(8, 3), (9, 6), (13, 6), (10, 9), (11, 12),
                   (8, 10), (5, 12), (6, 9), (3, 6), (7, 6)],
                  AMBAR, outline=MARINHO)
        d.line((6, 7, 10, 7), "#FFF078")
        d.point((8, 6), "#FFF078")
        d.point((8, 8), CREME)
    return im


def bolsa():
    yield "botao_bolsa", mochila(), "Atalho da Bolsa na tela principal."
    yield "botao_bolsa_pressionado", mochila(pressionada=True), "Atalho durante o toque."
    nomes = {"evolucao": "Pedra de evolução", "treino": "Halter",
             "bagas": "Baga", "segurados": "Faixa", "ovos": "Ovo", "outros": "Estrela"}
    for tipo, nome in nomes.items():
        icone = simbolo_aba(tipo)
        for ativa in (True, False):
            im, d = sprite(16, 16)
            d.rounded_rectangle((0, 0, 15, 15), radius=3,
                                fill="#FFF4CC" if ativa else "#D2D4D5", outline=MARINHO)
            if ativa:
                d.rounded_rectangle((1, 1, 14, 14), radius=2, outline=AMBAR)
                d.line((5, 14, 10, 14), "#FFE5A2")
                im.alpha_composite(icone)
            else:
                cinza = ImageOps.grayscale(icone).point(
                    [int(round((64 + v * 0.63) / 24)) * 24 for v in range(256)]
                ).convert("RGBA")
                cinza.putalpha(icone.getchannel("A"))
                im.alpha_composite(cinza)
            estado = "ativa" if ativa else "apagada"
            yield f"aba_{tipo}_{estado}", im, f"{nome} na aba {estado}."
    yield "bolsa_vazia", mochila(aberta=True), "Mochila aberta no estado sem itens."
    canto, d = sprite(48, 48)
    d.polygon([(1, 4), (4, 1), (14, 1), (14, 4), (5, 4), (4, 5),
               (4, 14), (1, 14)], AMBAR, outline=MARINHO)
    d.line((5, 2, 12, 2), "#FFF078")
    d.line((2, 5, 2, 12), "#FFF078")
    d.point((3, 3), CREME)
    im, _ = sprite(48, 48)
    for giro in (0, 90, 180, 270):
        im.alpha_composite(canto.rotate(giro))
    yield "alvo_selecao", im, "Quatro cantos para destacar o Pokémon alvo."
    seta, d = sprite(16, 16)
    d.polygon([(2, 7), (8, 2), (8, 5), (13, 5), (13, 10), (8, 10),
               (8, 13), (2, 8)], AMBAR, outline=MARINHO)
    d.line([(4, 7), (7, 4), (7, 6), (11, 6)], "#FFF078")
    d.line((9, 9, 12, 9), "#BE783D")
    d.point((6, 7), CREME)
    yield "alvo_setas_esq", seta, "Alvo anterior."
    yield "alvo_setas_dir", ImageOps.mirror(seta), "Próximo alvo."


def indexar(im):
    if im.mode == "P":
        return im
    pixels = list(im.get_flattened_data())
    cores = [(0, 0, 0, 0)] + sorted({p for p in pixels if p[3]})
    indices = {p: i for i, p in enumerate(cores)}
    paleta = Image.new("P", im.size)
    paleta.putpalette([c for p in cores for c in p[:3]])
    paleta.putdata([indices[p] for p in pixels])
    paleta.info["transparency"] = 0
    return paleta


def folha(assets, colunas):
    w = max(max(im.width for _, im, _ in assets) * 3 + 12, 156)
    h = max(im.height for _, im, _ in assets) * 3 + 28
    im = Image.new("RGB", (w * colunas, h * math.ceil(len(assets)/colunas)), "#E4E3DB")
    d = ImageDraw.Draw(im)
    for i, (nome, mini, _) in enumerate(assets):
        x, y = (i % colunas)*w, (i // colunas)*h
        d.text((x+6, y+4), nome, fill=MARINHO)
        escala = mini.convert("RGBA").resize((mini.width*3, mini.height*3), Image.Resampling.NEAREST)
        for yy in range(0, escala.height, 6):
            for xx in range(0, escala.width, 6):
                if (xx//6+yy//6) % 2 == 0:
                    d.rectangle((x+6+xx, y+21+yy, x+5+min(xx+6, escala.width),
                                 y+20+min(yy+6, escala.height)), "#C8C7BE")
        im.paste(escala, (x+6, y+21), escala)
    return im


def leia_me(titulo, assets):
    linhas = [f"# {titulo}", "", "PNG indexados em resolução nativa. A folha de referência usa ampliação 3× por nearest-neighbor.",
              "", "| Arquivo | Tamanho | Uso | Paleta RGB565 / RGB888 |",
              "|---|---:|---|---|"]
    for nome, im, uso in assets:
        paleta = im.getpalette()
        cores = []
        for i in sorted(set(im.get_flattened_data()) - {im.info.get("transparency")}):
            r, g, b = paleta[i*3:i*3+3]
            rgb565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            cores.append(f"`0x{rgb565:04X}` / `#{r:02X}{g:02X}{b:02X}`")
        linhas.append(f"| `{nome}.png` | {im.width}×{im.height} | {uso} | {', '.join(cores)} |")
    linhas += ["", "Para gerar, execute `python tools/arte_fazenda.py`. Para validar os arquivos existentes, acrescente `--validar`.", ""]
    return "\n".join(linhas)


def validar(caminho, esperado):
    with Image.open(caminho) as im:
        assert im.mode == esperado.mode, caminho
        assert im.size == esperado.size, caminho
        assert im.getpalette() == esperado.getpalette(), caminho
        assert im.tobytes() == esperado.tobytes(), caminho
        assert im.info.get("transparency") == esperado.info.get("transparency"), caminho
        if im.mode == "P":
            # Pillow expõe a PLTE física, inclusive entradas não utilizadas.
            assert len(im.getpalette()) <= 16 * 3, caminho
            alfa = im.convert("RGBA").getchannel("A").getcolors()
            alfas = {valor for _, valor in alfa}
            assert alfas == ({0, 255} if "transparency" in im.info else {255}), caminho


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--validar", action="store_true", help="Confere os arquivos sem gravar.")
    args = parser.parse_args()
    fundos = [(f"fazenda_{hora}", fazenda(hora), f"Cenário da fazenda no período {hora}.")
              for hora in HORARIOS]
    grupos = [
        ("fazenda/fundos", "Cenários da fazenda", fundos, 3),
        ("fazenda/props", "Adereços da fazenda", list(aderecos()), 4),
        ("bolsa", "Ícones e sprites da Bolsa", list(bolsa()), 4),
    ]
    dimensoes = {
        "fazenda/fundos": [(480, 480)] * 3,
        "fazenda/props": [(48, 48)] * 2 + [(16, 16)] * 4 + [(32, 24), (32, 12)],
        "bolsa": [(24, 24)] * 2 + [(16, 16)] * 12 + [(48, 48)] * 2 + [(16, 16)] * 2,
    }
    total = 0
    for pasta, titulo, fontes, colunas in grupos:
        assets = [(nome, indexar(im), uso) for nome, im, uso in fontes]
        assert [im.size for _, im, _ in assets] == dimensoes[pasta], pasta
        destino = ROOT / pasta
        documentos = leia_me(titulo, assets)
        imagens = [(nome, im) for nome, im, _ in assets] + [("folha", folha(assets, colunas))]
        if not args.validar:
            destino.mkdir(parents=True, exist_ok=True)
            for nome, im in imagens:
                im.save(destino / f"{nome}.png")
            (destino / "LEIAME.md").write_text(documentos, encoding="utf-8", newline="\n")
        for nome, im in imagens:
            validar(destino / f"{nome}.png", im)
        assert (destino / "LEIAME.md").read_text(encoding="utf-8") == documentos, destino
        total += len(assets)
    print(f"{total} recursos e {len(grupos)} folhas validados.")


if __name__ == "__main__":
    main()
