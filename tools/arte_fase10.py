"""Desenha e valida a pixel art da Fase 10 (Pillow)."""
import argparse
import json
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1] / "docs/arte/fase10"
N = Image.Resampling.NEAREST
D, O, A, Y, W = "#29465C", "#D76D32", "#E8A23C", "#FFF078", "#F2EFE1"
G, F, B, C, P, V, R, S = (
    "#58B868", "#347D4C", "#4C98B8", "#9CE8F0", "#ED8AA8", "#8F63C4",
    "#E8503A", "#D8D2BD",
)
TERRAINS = ("trilha", "bosque", "praia", "montanha", "vulcao", "campo")
STATES = ("pendente", "atual", "feito")
ENCOUNTERS = ("selvagem", "treinador", "chefe")
ACTIVITIES = ("quiz", "dojo", "cozinha", "safari", "indisponivel")
LICENSE = "Criação própria para o TamaPoke"


def canvas(w, h=None, color=None):
    im = Image.new("RGBA", (w, h or w), color)
    return im, ImageDraw.Draw(im)


def terrain(name):
    im, d = canvas(16)
    if name == "trilha":
        d.polygon([(0,12),(3,8),(9,7),(13,8),(15,11),(14,14),(3,15)], G, D)
        d.polygon([(4,14),(5,12),(9,11),(7,9),(9,8),(12,9),(11,12),(8,14)], A)
        d.line([(4,10),(4,5)], D)
        d.polygon([(4,4),(8,5),(8,7),(4,7)], Y, D)
        d.point((12,13), F)
    elif name == "bosque":
        d.rectangle((6,8,9,14), O, D)
        d.polygon([(1,9),(1,6),(4,5),(5,2),(10,1),(12,4),(14,5),
                   (15,9),(12,11),(9,10),(5,12),(2,11)], F, D)
        d.polygon([(2,7),(5,6),(6,3),(10,2),(11,5),(13,6),(12,8),(8,7),(5,10),(2,9)], G)
        d.point([(6,5),(9,4),(3,8)], Y)
    elif name == "praia":
        d.polygon([(0,8),(4,7),(7,8),(10,5),(14,4),(15,7),(15,12),(11,15),(2,14)], B, D)
        d.polygon([(1,9),(4,8),(7,9),(11,6),(14,5),(14,7),(10,8),(8,11),(2,12)], A)
        d.line([(2,12),(6,11),(8,12),(11,9),(14,8)], W)
        d.line([(9,13),(12,12),(13,10)], C)
        d.point([(3,10),(12,6)], Y)
    elif name == "montanha":
        d.polygon([(0,13),(5,5),(7,7),(10,1),(15,12),(13,14),(2,14)], S, D)
        d.polygon([(7,9),(10,2),(13,8),(11,7),(10,8),(9,7)], W)
        d.polygon([(10,8),(12,9),(13,8),(14,12),(11,13)], B)
        d.line([(2,12),(5,8),(7,10)], B)
    elif name == "vulcao":
        d.polygon([(0,13),(4,9),(6,5),(10,5),(12,9),(15,13),(13,14),(2,14)], O, D)
        d.polygon([(6,6),(10,6),(10,9),(12,12),(10,12),(8,10),(8,8),(6,8)], R)
        d.line([(7,6),(9,6),(9,9),(10,10)], Y)
        d.line([(8,4),(8,3),(11,3),(12,1)], S)
        d.point([(4,12),(12,13)], A)
    else:
        d.polygon([(0,10),(4,8),(8,8),(10,6),(15,8),(15,12),(12,14),(3,14)], G, D)
        d.line([(1,10),(4,9),(7,10),(10,8),(14,9)], Y)
        for x,y in [(4,12),(10,11),(13,12)]:
            d.line([(x-1,y-1),(x,y),(x+1,y-2)], F)
        d.point((8,12), W)
    return im


def strip(name):
    im, d = canvas(240, 32, "#F2EFE1")
    base, mid, light = {
        "trilha": ("#DCC9A8","#E7D9BA","#D6DFBA"),
        "bosque": ("#BBC8A8","#D4DFC1","#E4E9CF"),
        "praia": ("#B7D8D9","#D6E7DF","#E9D9BA"),
        "montanha": ("#BABDCD","#D1CCD3","#E6DCDD"),
        "vulcao": ("#D2B5A9","#EAC7AD","#EDE0D7"),
        "campo": ("#C8D8A7","#D9DFB8","#E5E9CF"),
    }[name]
    rng = random.Random(name)
    d.polygon([(0,23),(32,25),(72,29),(165,29),(201,24),(239,23),
               (239,31),(0,31)], light)
    for side in (0, 1):
        layer, pen = canvas(66, 32)
        pen.polygon([(0,19),(18,17),(33,21),(54,25),(65,31),(0,31)], mid)
        if name in ("montanha", "vulcao"):
            pen.polygon([(0,28),(13,19),(23,6),(31,7),(47,24),(58,31),(0,31)], base)
            pen.polygon([(13,20),(24,7),(29,8),(35,15),(28,13),(23,16),(21,15)], light)
            if name == "vulcao":
                pen.line([(25,9),(28,16),(25,20),(29,25),(28,29)], mid, 3)
                pen.line([(26,9),(30,9),(31,6),(38,4)], light, 2)
        elif name == "praia":
            pen.polygon([(0,22),(16,23),(31,20),(49,23),(57,31),(0,31)], base)
            for x,y in [(1,29),(12,25),(24,28),(36,24),(46,29)]:
                pen.line((x,y,x+7,y), W)
        elif name in ("bosque","trilha"):
            for x,y in [(5,8),(20,4),(33,13),(47,17)]:
                pen.rectangle((x+4,y+6,x+6,y+16), base)
                pen.polygon([(x,y+9),(x+2,y+4),(x+5,y),(x+9,y+4),(x+12,y+10),
                             (x+8,y+12),(x+2,y+12)], base if name == "bosque" else light)
                pen.line((x+3,y+7,x+5,y+3), mid, 2)
            if name == "trilha":
                pen.polygon([(2,31),(13,25),(26,24),(33,25),(22,27),(19,31)], base)
        else:
            for x,y in [(2,18),(13,16),(26,22),(37,21),(49,25)]:
                pen.line([(x,y),(x+3,y+4),(x+4,y-2),(x+6,y+3),(x+9,y)], base)
        for _ in range(26):
            x, y = rng.randrange(49), rng.randrange(27,32)
            pen.line((x,y,x+rng.randrange(1,4),y), rng.choice((W,mid,light)))
        if side:
            layer = layer.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        im.alpha_composite(layer, (174 if side else 0, 0))
    return im


def marker(kind, state):
    im, d = canvas(8)
    fill = dict(pendente=W, atual=Y, feito=F)[state]
    if kind == "selvagem":
        d.ellipse((0,0,7,7), fill, D)
    elif kind == "treinador":
        d.polygon([(3,0),(4,0),(7,6),(7,7),(0,7),(0,6)], fill, D)
    else:
        d.polygon([(3,0),(4,0),(7,3),(7,4),(4,7),(3,7),(0,4),(0,3)], fill, D)
    if state == "atual":
        d.rectangle((3,3,4,4), D)
    elif state == "feito":
        d.line([(2,4),(3,5),(5,3)], W)
    else:
        d.point((3,4), S)
    return im


def utility(name):
    im, d = canvas(12)
    if name == "cadeado":
        d.rounded_rectangle((3,0,8,8), 2, D)
        d.rectangle((4,2,7,5), (0,0,0,0))
        d.rounded_rectangle((1,5,10,11), 1, A, D)
        d.line((3,6,8,6), Y)
        d.line((5,8,5,9), D)
    elif name.startswith("energia"):
        d.polygon([(6,0),(2,6),(5,6),(4,11),(10,4),(7,4),(8,0)],
                  Y if name.endswith("cheio") else W, D)
        if name.endswith("cheio"):
            d.line([(6,2),(4,5),(7,5),(6,7)], A)
    elif name == "time_auto":
        d.polygon([(4,0),(7,0),(8,2),(10,2),(11,5),(10,7),(10,9),
                   (7,9),(6,11),(3,10),(3,9),(1,8),(0,5),(2,3),(2,2),(4,2)], B, D)
        d.ellipse((3,3,8,8), C, D)
        d.point((5,5), W)
    else:
        d.ellipse((3,0,8,5), A, D)
        d.polygon([(0,11),(1,8),(3,6),(8,6),(10,8),(11,11)], G, D)
        d.line([(4,7),(5,8),(6,8),(7,7)], W)
    return im


def rotas():
    sprites = {f"rota_{n}": terrain(n) for n in TERRAINS}
    sprites.update({f"cenario_{n}": strip(n) for n in TERRAINS})
    sprites.update({f"marc_{kind}_{state}": marker(kind, state)
                    for kind in ENCOUNTERS for state in STATES})
    sprites.update({name: utility(name) for name in (
        "cadeado","energia_raio_cheio","energia_raio_vazio","time_auto","time_meu")})
    return sprites



def arena():
    im, d = canvas(240, 240, "#D9CFBD")
    d.rectangle((0, 0, 239, 62), "#DFD7CA")
    d.polygon([(0,73),(56,68),(90,73),(155,73),(184,68),(239,73),
               (239,129),(0,129)], "#C5B9A6")
    d.rectangle((0,122,239,239), "#D2C3A9")
    for y, color in [(117,"#B5A48E"), (120,"#ECE0C5"), (127,"#C5B397")]:
        d.rectangle((0,y,239,y+3),color)
    d.ellipse((37,128,202,221), "#C5B397", "#B5A48E", 2)
    d.ellipse((42,128,197,213), "#E0D2B6", "#ECE0C5", 2)
    d.ellipse((52,135,187,203), outline="#D2C3A9")
    for x in (24, 209):
        d.line((x,142,x,160), "#B5A48E", 2)
        d.line((x-4,153,x+4,153), "#B5A48E")
    for side in (0, 1):
        layer, pen = canvas(55, 240)
        pen.polygon([(0,0),(45,0),(41,37),(49,57),(39,66),(42,94),
                     (32,113),(35,132),(25,155),(19,172),(0,183)],
                    "#A69A91")
        for x,y,w,h in [(0,2,44,22),(0,26,39,20),(0,47,45,15),(0,65,37,23),
                        (0,90,39,14),(0,107,30,23),(0,133,30,18),(0,154,21,17)]:
            pen.polygon([(x,y),(x+w-5,y),(x+w,y+4),(x+w-4,y+h),
                         (x+4,y+h),(x,y+h-3)], "#B5A89B", "#94867E")
            pen.line((x+3,y+2,x+w-7,y+2), "#D9CFBD")
            pen.line([(x+w//2,y+3),(x+w//2-4,y+7),(x+w//2-2,y+h-2)], "#A69A91")
        for x,y in [(4,193),(18,210),(33,224),(0,230)]:
            pen.polygon([(x,y+8),(x+3,y+4),(x+9,y),(x+15,y+4),(x+19,y+9),
                         (x+17,y+12),(x+2,y+13)], "#B5A89B", "#94867E")
            pen.line([(x+2,y+8),(x+9,y+2),(x+14,y+4)], "#D9CFBD")
        if side:
            layer = layer.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        im.alpha_composite(layer, (185 if side else 0,0))
    rng = random.Random(10)
    for _ in range(125):
        x, y = rng.randrange(2,237), rng.randrange(133,238)
        if x < 35 or x > 205 or y > 222:
            d.line((x,y,x+rng.randrange(1,4),y), rng.choice(("#C5B397","#ECE0C5")))
    return im.resize((480,480), N)


def stone_icon(badge):
    im, d = canvas(16 if badge else 12)
    if badge:
        d.polygon([(4,1),(11,1),(15,5),(15,10),(11,14),(4,14),(0,10),(0,5)], A, D)
        d.line([(1,6),(5,2),(10,2),(13,5)], Y)
        d.polygon([(2,9),(5,5),(9,4),(13,8),(11,11),(5,12)], S, D)
        d.polygon([(4,8),(6,6),(9,5),(10,7),(7,8),(6,9)], W)
        d.line([(7,11),(9,9),(11,9)], B)
    else:
        d.polygon([(0,8),(2,4),(6,1),(9,3),(11,8),(8,10),(2,10)], S, D)
        d.polygon([(2,7),(3,5),(6,2),(8,4),(5,7)], W)
        d.line([(5,9),(7,6),(9,6)], B)
    return im


# Líderes originais inspirados nos arquétipos de ginásio de Kanto. Cada
# treinador conserva a silhueta 48x48 e a linha dos pés do piloto Pedra.
GYM_LEADERS = {
    "agua": ("#4C98B8", "#9CE8F0", "#347D4C", "#58B868", "#F8DCB3", "#FAB180", "#282638"),
    "eletrico": ("#ED07A3", "#FFF078", "#282638", "#4D543B", "#F8DCB3", "#FAB180", "#282638"),
    "planta": ("#347D4C", "#58B868", "#347D4C", "#58B868", "#F8DCB3", "#FAB180", "#282638"),
    "veneno": ("#8F63C4", "#C7A5E8", "#423D56", "#8F63C4", "#F8DCB3", "#FAB180", "#282638"),
    "psiquico": ("#D76D32", "#E8A23C", "#423D56", "#8F63C4", "#F8DCB3", "#FAB180", "#282638"),
    "fogo": ("#E8503A", "#E8A23C", "#423D56", "#D76D32", "#F8DCB3", "#FAB180", "#282638"),
    "terra": ("#A69A91", "#D8D2BD", "#4D543B", "#6A7050", "#F8DCB3", "#FAB180", "#282638"),
}

TYPE_SHAPES = {
    "agua": "water", "eletrico": "bolt", "planta": "leaf",
    "veneno": "drop", "psiquico": "eye", "fogo": "flame", "terra": "mountain",
}


def gym_badge(kind, small=False):
    size = 12 if small else 16
    im, d = canvas(size)
    ink, main, light, secondary, _, _, _ = GYM_LEADERS[kind]
    scale = size / 16
    def pts(coords): return [(round(x*scale), round(y*scale)) for x,y in coords]
    if kind == "agua":
        d.polygon(pts([(8,0),(14,7),(14,10),(12,13),(8,15),(4,13),(2,10),(2,7)]), main, D)
        d.polygon(pts([(8,3),(12,8),(12,10),(10,12),(7,12),(5,10)]), light)
        d.line(pts([(4,10),(7,11),(9,10),(12,8)]), C)
    elif kind == "eletrico":
        d.polygon(pts([(9,0),(3,9),(7,9),(6,16),(13,6),(9,6)]), main, D)
        d.line(pts([(8,2),(6,7),(9,7)]), light)
    elif kind == "planta":
        d.polygon(pts([(8,15),(7,10),(3,11),(1,7),(2,3),(7,4),(9,8),(11,3),(15,2),(14,8),(11,11),(9,11)]), main, D)
        d.line(pts([(3,5),(6,8),(8,14),(12,5)]), light)
    elif kind == "veneno":
        d.polygon(pts([(8,0),(14,5),(13,10),(10,14),(6,14),(3,10),(2,6)]), main, D)
        d.ellipse((round(6*scale),round(6*scale),round(10*scale),round(10*scale)), light)
        d.point((round(8*scale),round(8*scale)), secondary)
    elif kind == "psiquico":
        d.ellipse((round(1*scale),round(2*scale),round(14*scale),round(14*scale)), main, D)
        d.ellipse((round(4*scale),round(5*scale),round(11*scale),round(11*scale)), light, secondary)
        d.ellipse((round(6*scale),round(6*scale),round(9*scale),round(10*scale)), secondary)
    elif kind == "fogo":
        d.polygon(pts([(8,0),(11,5),(10,7),(14,5),(15,10),(13,13),(9,15),(4,14),(1,10),(3,6),(5,9),(6,5)]), main, D)
        d.polygon(pts([(8,8),(10,10),(9,13),(6,13),(5,11)]), light)
    else:
        d.polygon(pts([(0,13),(5,4),(7,7),(10,1),(16,13)]), main, D)
        d.polygon(pts([(7,7),(10,2),(13,9),(10,7),(9,9)]), light)
        d.line(pts([(2,12),(6,6)]), secondary)
    return im


def gym_leader_base(kind):
    ink, main, secondary, light, skin, shade, _ = GYM_LEADERS[kind]
    im, d = canvas(48)
    clear = (0,0,0,0)
    # Cabeça, cabelo/chapéu e gola mantêm o desenho compacto do piloto.
    d.polygon([(13,5),(17,2),(28,2),(34,6),(35,15),(32,19),(31,24),(17,24),(15,20),(12,15)], skin, D)
    d.polygon([(13,11),(11,7),(15,3),(19,2),(24,4),(29,2),(34,6),(35,11),(31,9),(29,7),(25,9),(20,8),(17,11),(16,15),(13,15)], main, D)
    # Rosto com nariz, sobrancelha e expressão legíveis em escala nativa.
    d.line((18,13,21,13), ink)
    d.line((27,13,30,13), ink)
    d.point((20,15), D); d.point((28,15), D)
    d.line((24,15,23,18,25,18), shade)
    d.line((21,21,24,22,27,21), ink)
    # Silhueta e acessório próprios para que os líderes não sejam apenas
    # recolorações do mesmo retrato.
    if kind == "agua":
        d.polygon([(11,6),(15,2),(31,2),(36,6),(34,8),(13,8)], B, D)
        d.rectangle((17,3,28,4), C)
        d.line((15,7,33,7), W)
    elif kind == "eletrico":
        d.polygon([(11,8),(14,3),(19,1),(23,5),(27,1),(33,4),(36,9),(31,7),(28,8),(24,6),(20,8),(16,6)], Y, D)
        d.rectangle((17,11,22,15), D); d.rectangle((26,11,31,15), D)
        d.line((22,12,26,12), D)
    elif kind == "planta":
        d.polygon([(13,9),(12,5),(15,3),(18,5),(20,1),(24,5),(28,1),(30,5),(34,4),(36,8),(31,7),(28,9),(24,7),(20,9),(16,7)], G, D)
        d.polygon([(22,4),(24,1),(26,4),(24,6)], Y)
    elif kind == "veneno":
        d.polygon([(12,10),(11,6),(15,4),(14,1),(19,3),(23,0),(25,4),(30,1),(31,5),(35,5),(34,10),(30,7),(27,9),(23,6),(20,9),(16,7)], V, D)
    elif kind == "psiquico":
        d.polygon([(12,8),(14,3),(18,2),(22,5),(26,2),(31,3),(35,8),(30,7),(26,8),(22,6),(18,8)], O, D)
        d.line((15,10,33,10), Y, 2); d.point((24,10), V)
    elif kind == "fogo":
        d.polygon([(11,10),(12,5),(16,3),(18,0),(21,5),(25,1),(27,5),(33,3),(36,8),(31,7),(27,9),(23,7),(18,9),(14,7)], R, D)
        d.line((17,4,20,6), Y)
    else:
        d.polygon([(12,9),(12,4),(16,2),(31,2),(35,5),(34,10),(30,7),(28,9),(24,6),(20,9),(16,7)], S, D)
        d.rectangle((16,1,32,3), S, D); d.line((17,2,30,2), W)
    d.polygon([(17,23),(30,23),(33,29),(39,32),(42,43),(38,46),(10,46),(6,43),(9,33),(15,29)], secondary, D)
    d.polygon([(19,23),(28,23),(31,29),(24,34),(17,29)], W, D)
    d.line((24,34,24,44), main)
    d.rectangle((8,42,40,46), ink)
    d.line((13,44,19,44), light)
    d.line((29,44,35,44), light)
    # Insígnia temática sobre o peito.
    emblem = gym_badge(kind, True)
    im.alpha_composite(emblem.convert("RGBA"), (30,33))
    return im


def gym_pose(kind, base, pose):
    im = base.copy(); d = ImageDraw.Draw(im)
    ink, main, secondary, light, skin, shade, _ = GYM_LEADERS[kind]
    clear = (0,0,0,0)
    if pose == "ataque":
        d.polygon([(28,29),(38,30),(41,35),(39,39),(31,37),(27,34)], clear)
        d.polygon([(29,29),(34,29),(38,25),(41,25),(43,28),(40,32),(35,34),(30,33)], main, D)
        d.polygon([(40,24),(44,23),(47,25),(47,28),(44,30),(41,29)], skin, D)
        d.line((43,27,45,27), shade)
        # Pequeno clarão/rajada próprio do tipo, com poucos pixels opacos.
        if kind in ("agua","fogo"):
            d.polygon([(45,20),(47,17),(46,22),(48,24),(44,23)], light)
        elif kind == "eletrico": d.line((46,18,44,22,47,22,45,26), light)
        elif kind == "planta": d.polygon([(45,20),(48,19),(46,23),(43,24)], light)
        elif kind == "veneno": d.ellipse((45,18,47,20), light)
        elif kind == "psiquico": d.ellipse((44,18,47,21), light)
        else: d.polygon([(44,24),(47,20),(48,24)], light)
    else:
        d.polygon([(6,29),(17,29),(19,34),(16,39),(8,38),(5,34)], clear)
        d.polygon([(8,30),(13,29),(17,25),(20,26),(20,30),(17,34),(12,35),(8,34)], main, D)
        d.polygon([(17,24),(20,23),(23,25),(23,29),(20,31),(17,29)], skin, D)
        d.point((20,27), shade)
        d.line((9,33,13,34), light)
    return im


def gym_sprites():
    result = {}
    for kind in GYM_LEADERS:
        base = gym_leader_base(kind)
        result[f"lider_{kind}_busto"] = base.copy()
        result[f"lider_{kind}_idle"] = base.copy()
        result[f"lider_{kind}_ataque"] = gym_pose(kind, base, "ataque")
        result[f"lider_{kind}_dano"] = gym_pose(kind, base, "dano")
        result[f"emblema_{kind}"] = gym_badge(kind)
        result[f"tipo_{kind}"] = gym_badge(kind, True)
    return result


def leader_pose(idle, pose):
    im = idle.copy()
    d = ImageDraw.Draw(im)
    ink, dark, moss, light = "#282638", "#4D543B", "#6A7050", "#899266"
    cream, skin, shade = "#F8DCB3", "#FAB180", "#CC7858"
    clear = (0, 0, 0, 0)
    if pose == "ataque":
        # Redesenha somente a manga e a mão direitas; rosto e apoio fixos.
        d.polygon([(32,16),(40,16),(40,30),(31,30),(31,26),
                   (32,23),(32,19)], clear)
        d.polygon([(30,17),(33,17),(36,18),(40,16),(42,17),
                   (42,21),(39,23),(35,23),(31,21)], moss, ink)
        d.line([(32,18),(35,20),(38,19)], light)
        d.line([(32,21),(35,22),(38,22)], dark)
        d.polygon([(38,17),(40,16),(42,17),(42,20),(40,21),(39,20)], cream, ink)
        d.polygon([(41,16),(43,15),(46,15),(47,17),(46,19),
                   (42,19),(41,18)], skin, ink)
        d.line((43,18,45,18), shade)
    else:
        # Troca o braço esquerdo pelo antebraço levantado em guarda.
        d.polygon([(0,17),(18,17),(18,21),(19,24),(21,28),(0,28)], clear)
        d.polygon([(19,17),(16,18),(15,20),(11,18),(9,19),(9,22),
                   (13,25),(17,26),(20,24),(21,21)], moss, ink)
        d.line([(18,19),(16,22),(13,22)], light)
        d.line([(14,24),(17,25),(19,23)], dark)
        d.polygon([(9,18),(11,17),(13,19),(13,22),(11,23),(9,22)], cream, ink)
        d.polygon([(7,15),(9,14),(11,15),(12,17),(11,19),(8,19),
                   (6,17)], skin, ink)
        d.point((8,17), shade)
    return im


def ginasios(bust, idle):
    return {"lider_pedra_busto": bust, "emblema_pedra": stone_icon(True),
            "tipo_pedra": stone_icon(False), "arena_pedra": arena(),
            "lider_pedra_idle": idle,
            "lider_pedra_ataque": leader_pose(idle,"ataque"),
            "lider_pedra_dano": leader_pose(idle,"dano"), **gym_sprites()}


def activity(name):
    im, d = canvas(24)
    if name == "quiz":
        d.rounded_rectangle((4,4,19,21),2,V,D)
        d.rounded_rectangle((2,2,17,19),2,W,D)
        d.rectangle((5,5,14,15),V,D)
        d.line([(7,8),(7,7),(11,7),(12,8),(12,9),(9,11),(9,12)], Y, 1)
        d.point((9,14),Y)
        d.line((6,17,12,17),S)
    elif name == "dojo":
        d.polygon([(8,14),(5,20),(6,22),(8,22),(12,15),(15,22),
                   (17,22),(18,20),(15,14)], O,D)
        d.ellipse((2,1,21,19),R,D)
        d.ellipse((5,4,18,16),W,D)
        d.ellipse((8,6,15,14),R,D)
        d.ellipse((10,8,13,12),Y,D)
        d.line((12,10,21,3),D)
        d.polygon([(17,3),(21,2),(21,6),(18,6)],A,D)
    elif name == "cozinha":
        for x,y in [(7,4),(11,2),(15,4)]:
            d.line([(x,y),(x+1,y+1),(x,y+3)],B)
        d.rounded_rectangle((1,13,22,17),2,A,D)
        d.polygon([(4,12),(19,12),(18,19),(16,21),(7,21),(5,19)],B,D)
        d.polygon([(5,14),(7,14),(8,19),(12,20),(7,20),(6,19)],C)
        d.rounded_rectangle((9,7,14,10),1,O,D)
        d.polygon([(3,12),(6,9),(17,9),(20,12),(20,13),(3,13)],W,D)
        d.line((7,11,15,11),S)
    elif name == "safari":
        d.rounded_rectangle((4,3,9,9),1,F,D)
        d.rounded_rectangle((14,3,19,9),1,F,D)
        d.rectangle((8,8,15,14),A,D)
        for x in (1,13):
            d.polygon([(x+1,9),(x+3,6),(x+7,6),(x+8,9),(x+9,14),
                       (x+9,18),(x+7,20),(x+2,20),(x,18),(x,14)],G,D)
            d.ellipse((x+1,12,x+8,19),B,D)
            d.line((x+3,14,x+5,14),C)
            d.point((x+2,15),W)
    else:
        d.polygon([(6,2),(17,2),(21,6),(21,17),(17,21),(6,21),(2,17),(2,6)], S,D)
        d.polygon([(6,4),(17,4),(19,6),(19,17),(17,19),(6,19),(4,17),(4,6)], W)
        d.polygon([(12,5),(7,12),(11,12),(10,18),(17,10),(13,10),(14,5)], B,D)
        d.line((5,17,18,5),D,3)
        d.line((5,17,18,5),R)
    return im


def sparkle(d, x, y, radius, color):
    d.polygon([(x,y-radius),(x+1,y-1),(x+radius,y),(x+1,y+1),
               (x,y+radius),(x-1,y+1),(x-radius,y),(x-1,y-1)],color,D)
    if radius >= 3:
        d.point((x,y),W)


def result(frame):
    im, d = canvas(48)
    points = (
        [(12,14,2,Y),(34,10,3,C),(36,35,2,P)],
        [(8,12,4,Y),(23,7,4,W),(38,10,4,C),(41,27,3,P),(8,34,3,C)],
        [(5,8,3,C),(20,3,2,Y),(37,6,3,Y),(43,23,3,P),(36,40,3,G),(6,41,2,P)],
        [(7,6,2,P),(32,4,2,Y),(43,13,2,C),(43,34,2,Y),(11,43,2,G)],
    )
    for x,y,r,c in points[frame]:
        sparkle(d,x,y,r,c)
    for x,y,c in [(15-frame*2,22+frame*3,P),(32+frame*2,18+frame*4,G),
                  (15+frame*2,36+frame,Y),(28-frame,11-frame*2,C)]:
        d.line((x,y,x+1,y+1),c)
    return im


def lazer():
    sprites = {f"lazer_{n}":activity(n) for n in ACTIVITIES}
    sprites.update({f"lazer_resultado_f{i}":result(i) for i in range(4)})
    return sprites



def pixels(im):
    if hasattr(im, "get_flattened_data"):
        return im.get_flattened_data()
    return im.getdata()


def indexed(im):
    used = sorted({pixel[:3] for pixel in pixels(im) if pixel[3]})
    transparent = im.getchannel("A").getextrema()[0] == 0
    palette = ([(0,0,0)] if transparent else []) + used
    if len(palette) > 16:
        raise ValueError(f"Paleta excede 16 entradas: {len(palette)}")
    lookup = {rgb: index for index, rgb in enumerate(palette)}
    out = Image.new("P", im.size)
    out.putpalette([channel for rgb in palette for channel in rgb])
    out.putdata([lookup[p[:3]] if p[3] else 0 for p in pixels(im)])
    if transparent:
        out.info["transparency"] = 0
    return out


def rgb565(rgb):
    r,g,b = rgb
    return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)


def artwork(group, name):
    with Image.open(ROOT / group / "fontes" / f"{name}.png") as im:
        return im.convert("RGBA")


def sprites_by_group():
    bust = artwork("ginasios", "lider_pedra_busto")
    idle = artwork("ginasios", "lider_pedra_idle")
    groups = {"rotas":rotas(), "ginasios":ginasios(bust,idle), "lazer":lazer()}
    for group,name in (("rotas","fundo_kanto"),("lazer","fundo_lazer")):
        groups[group][name] = artwork(group,name).resize((480,480),N)
    return groups


def metadata(group, name, im):
    w,h = im.size
    background = im.getchannel("A").getextrema() == (255,255)
    anchor = [0,0] if background else [w//2,h//2]
    use = {
        "rota":"Ícone de terreno do cartão",
        "cenario":"Faixa ilustrada de cartão",
        "marc":"Marcador de encontro na trilha",
        "energia":"Indicador da reserva de energia",
        "time":"Seletor de time",
        "fundo":"Plano de fundo da lista",
        "lider":"Arte do líder de ginásio",
        "emblema":"Recompensa do ginásio",
        "tipo":"Indicador do tipo do ginásio",
        "arena":"Cenário de entrada e replay",
        "lazer":"Ícone de atividade ou disponibilidade",
        "cadeado":"Indicador de rota bloqueada",
    }[name.split("_")[0]]
    leader_kind = next((kind for kind in GYM_LEADERS if name.startswith(f"lider_{kind}_")), None)
    if name.startswith("lider_") and name.endswith(("_idle", "_ataque", "_dano")):
        anchor = [24,46]
    elif name.startswith("lider_") and name.endswith("_busto"):
        anchor = [24,47]
    elif name.startswith("lider_pedra_") and name.endswith(("_idle", "_ataque", "_dano")):
        anchor = [24,46]
    elif name == "lider_pedra_busto":
        anchor = [24,47]
    if name.startswith("tipo_") and name != "tipo_pedra":
        use = f"Indicador do tipo {name[5:]}"
    elif name.startswith("emblema_") and name != "emblema_pedra":
        use = f"Recompensa do ginásio {name[8:]}"
    elif leader_kind:
        use = f"Arte do líder de ginásio {leader_kind}"
    duration = None
    frame = None
    if name.startswith("lazer_resultado"):
        use = "Brilho e confetes de resultado"
        duration = 140
        frame = int(name[-1])
    colors = sorted({p[:3] for p in pixels(im) if p[3]})
    return {
        "arquivo":f"{group}/{name}.png", "tamanho":[w,h], "uso":use,
        "ancora":anchor, "quadro":frame, "duracao_ms":duration,
        "licenca":LICENSE,
        "paleta":[{"rgb565":f"0x{rgb565(c):04X}",
                   "rgb888":"#" + "".join(f"{v:02X}" for v in c)}
                  for c in colors],
    }


def place(sheet, im, x, y, scale=1):
    sheet.paste(im.resize((im.width*scale, im.height*scale),N), (x,y),
                im.getchannel("A").resize((im.width*scale, im.height*scale),N))


def group_sheet(group, sprites):
    regular = [(n,i) for n,i in sprites.items() if i.width < 100]
    strips = [(n,i) for n,i in sprites.items() if i.width == 240]
    scenes = [(n,i) for n,i in sprites.items() if i.width == 480]
    height = 14 + ((len(regular)+3)//4)*176 + len(strips)*120 + len(scenes)*1468
    sheet, d = canvas(744,height,W)
    for index,(name, im) in enumerate(regular):
        x,y = 12+index%4*182,12+index//4*176
        d.text((x,y),name,fill=D)
        place(sheet,im,x,y+20,3)
    y = 12 + ((len(regular)+3)//4)*176
    for name,im in strips:
        d.text((12,y),name,fill=D)
        place(sheet,im,12,y+20,3)
        y += 120
    if scenes:
        wider, pen = canvas(1464,height,W)
        wider.paste(sheet,(0,0))
        for name,im in scenes:
            pen.text((12,y),name,fill=D)
            place(wider,im,12,y+20,3)
            y += 1468
        sheet = wider
    sheet.convert("RGB").save(ROOT/group/"folha.png",optimize=True)


def study(groups):
    sheet,d = canvas(254,260,"#F5EEE5")
    font = ImageFont.load_default()
    for i,(terrain_name,title) in enumerate([
        ("trilha","Trilha de Kanto"),("bosque","Trilha do Bosque"),("praia","Caminho da Praia")
    ]):
        y=8+i*38
        place(sheet,groups["rotas"][f"cenario_{terrain_name}"],7,y)
        d.rounded_rectangle((7,y,246,y+31),5,outline="#C2B69D")
        place(sheet,groups["rotas"][f"rota_{terrain_name}"],14,y+8)
        d.text((38,y+9),title,font=font,fill=D)
        for j,(kind,state) in enumerate(zip(ENCOUNTERS,STATES)):
            place(sheet,groups["rotas"][f"marc_{kind}_{state}"],203+j*12,y+12)
    for i,name in enumerate(ACTIVITIES):
        place(sheet,groups["lazer"][f"lazer_{name}"],12+i*50,132)
    for i,pose in enumerate(("idle","ataque","dano")):
        place(sheet,groups["ginasios"][f"lider_pedra_{pose}"],12+i*52,158)
    for i in range(4):
        place(sheet,groups["lazer"][f"lazer_resultado_f{i}"],12+i*56,206)
    for scale in (1,3):
        sheet.convert("RGB").resize((254*scale,260*scale),N).save(
            ROOT/f"estudo_{scale}x.png")


def generate(groups):
    # A geração deste lote é deliberadamente limitada aos PNGs dos sete novos
    # líderes, à folha de revisão autorizada e ao manifesto. Os demais artefatos
    # da Fase 10 pertencem a outros lotes e não são regravados.
    new_gym = gym_sprites()
    entries = []
    for name, im in new_gym.items():
        indexed(im).save(ROOT/"ginasios"/f"{name}.png",bits=4,optimize=True)
        entries.append(metadata("ginasios",name,im))
    manifest_path = ROOT/"manifesto.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    manifest["sprites"] = [item for item in manifest["sprites"]
                           if not any(item["arquivo"] == f"ginasios/{name}.png" for name in new_gym)] + entries
    for kind in GYM_LEADERS:
        manifest["animacoes"][f"lider_{kind}"] = {
            "poses":[f"ginasios/lider_{kind}_{pose}.png" for pose in ("idle","ataque","dano")],
            "duracao_por_quadro_ms":None,
        }
    manifest["animacoes"]["lider_pedra"]["poses"] = [
        f"ginasios/lider_pedra_{pose}.png" for pose in ("idle","ataque","dano")]
    manifest_path.write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+"\n",encoding="utf-8",newline="\n")

    # Folha de revisão dos 7 novos líderes, em nearest-neighbor 3x.
    sheet, d = canvas(860, 4*132, W)
    for idx, (kind, _) in enumerate(GYM_LEADERS.items()):
        col, row = idx % 2, idx // 2
        x, y = 12 + col*420, 12 + row*132
        d.text((x,y),f"Ginásio {kind.capitalize()}",fill=D)
        for j, suffix in enumerate(("busto","idle","ataque","dano")):
            place(sheet,new_gym[f"lider_{kind}_{suffix}"],x+j*100,y+24,2)
        place(sheet,new_gym[f"emblema_{kind}"],x+302,y+88,2)
        place(sheet,new_gym[f"tipo_{kind}"],x+336,y+92,2)
    sheet.convert("RGB").save(ROOT/"ginasios"/"folha_kanto.png",optimize=True)

    # Atualiza a ficha do grupo sem reescrever imagens ou documentação de outros grupos.
    readme = (ROOT/"ginasios"/"LEIAME.md").read_text(encoding="utf-8").rstrip()
    readme += "\n\n## Novos líderes de Kanto\n\n"
    readme += "Os sete líderes adicionais usam sprites indexados 48×48, emblemas 16×16 e indicadores 12×12. "
    readme += "Confira a composição em `folha_kanto.png`; poses usam âncoras alinhadas ao piloto Pedra.\n\n"
    for item in entries:
        colors = ", ".join(f'`{c["rgb565"]}` / `{c["rgb888"]}`' for c in item["paleta"])
        file = Path(item["arquivo"]).name
        readme += f'| `{file}` | {item["tamanho"][0]}×{item["tamanho"][1]} | {item["uso"]} | {tuple(item["ancora"])} | {colors} |\n'
    (ROOT/"ginasios"/"LEIAME.md").write_text(readme+"\n",encoding="utf-8",newline="\n")

    # Validar inclui o conjunto inteiro por meio de sprites_by_group abaixo.
    return

    # Geração histórica completa mantida como referência de implementação.
    for group,sprites in groups.items():
        readme = [
            f"# {group.capitalize()} · Fase 10", "",
            "PNG indexado. Âncoras em pixels a partir do canto superior esquerdo.",
            f"Fonte e licença de uso dos arquivos: {LICENSE}.",
            "A folha mostra as peças em 3× com nearest-neighbor.", "",
            "| Arquivo | Dimensão | Uso | Âncora | RGB565 / RGB888 |",
            "|---|---|---|---|---|",
        ]
        for name,im in sprites.items():
            indexed(im).save(ROOT/group/f"{name}.png",bits=4,optimize=True)
            item = metadata(group,name,im)
            entries.append(item)
            palette = ", ".join(f'`{c["rgb565"]}` / `{c["rgb888"]}`'
                                for c in item["paleta"])
            readme.append(f'| `{name}.png` | {im.width}×{im.height} | {item["uso"]} | '
                          f'{tuple(item["ancora"])} | {palette} |')
        (ROOT/group/"LEIAME.md").write_text("\n".join(readme)+"\n",encoding="utf-8",newline="\n")
        group_sheet(group,sprites)
    manifest = {"sprites": entries, "animacoes": {
        "lazer_resultado": {"quadros": [f"lazer/lazer_resultado_f{i}.png" for i in range(4)],
                            "duracao_por_quadro_ms":140, "duracao_total_ms":560},
        "lider_pedra": {"poses":["idle","ataque","dano"], "duracao_por_quadro_ms":None},
    }}
    (ROOT/"manifesto.json").write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+"\n",
                                       encoding="utf-8",newline="\n")
    study(groups)


def validate(groups):
    errors = []
    count = 0
    for group,sprites in groups.items():
        for name,expected in sprites.items():
            path = ROOT/group/f"{name}.png"
            try:
                with Image.open(path) as im:
                    alpha = im.convert("RGBA").getchannel("A")
                    if (im.format != "PNG" or im.mode != "P" or im.size != expected.size
                            or len(im.getcolors() or ()) > 16 or im.getpalette() is None
                            or len(im.getpalette()) > 48
                            or set(pixels(alpha)) - {0,255}):
                        errors.append(f"{group}/{name}: formato, dimensão, paleta ou alfa inválido")
                    elif im.convert("RGBA").tobytes() != expected.tobytes():
                        errors.append(f"{group}/{name}: pixels divergem da fonte")
                    count += 1
            except OSError as error:
                errors.append(f"{group}/{name}: {error}")
        if len(errors) == 0:
            print(f"{group}: {len(sprites)} PNGs válidos")
    if errors:
        raise SystemExit("\n".join(errors))
    print(f"OK: {count} PNGs indexados, até 16 entradas, dimensões corretas e alfa binário.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--validar",action="store_true",help="Valida a arte gravada")
    args = parser.parse_args()
    groups = sprites_by_group()
    if not args.validar:
        generate(groups)
    validate(groups)
