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


# Cores dos indicadores de tipo. Os líderes e emblemas vêm dos atlas em fontes/.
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


def _kanto_type_icon(kind):
    size = 12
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


GYM_POSES = ("busto", "idle", "ataque", "dano")


def gym_sprites():
    result = {}
    for kind in GYM_LEADERS:
        name = f"atlas_{kind}"
        atlas = artwork("ginasios", name)
        if atlas.size != (192, 64):
            raise ValueError(f"ginasios/fontes/{name}.png: esperado atlas de 192×64")
        for column, pose in enumerate(GYM_POSES):
            x = 48 * column
            result[f"lider_{kind}_{pose}"] = atlas.crop((x, 0, x + 48, 48))
        result[f"emblema_{kind}"] = atlas.crop((0, 48, 16, 64))
        result[f"tipo_{kind}"] = gym_type_icon(kind)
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


# Os dez tipos restantes mantêm o contorno e a paleta dos sprites menores.
EXTRA_LEADERS = {
    "voador": ("#4C98B8", "#9CE8F0", "#347D4C", "#58B868", "#F8DCB3", "#FAB180", "#282638"),
    "inseto": ("#58B868", "#B7D878", "#347D4C", "#8F633C", "#F8DCB3", "#FAB180", "#282638"),
    "normal": ("#D8D2BD", "#F2EFE1", "#A69A91", "#6A7050", "#F8DCB3", "#FAB180", "#282638"),
    "fantasma": ("#8F63C4", "#C7A5E8", "#423D56", "#6A4C8A", "#F8DCB3", "#FAB180", "#282638"),
    "lutador": ("#E8503A", "#E8A23C", "#A34846", "#D76D32", "#F8DCB3", "#FAB180", "#282638"),
    "aco": ("#879C99", "#D8E0DF", "#4D5960", "#A6B8B4", "#F8DCB3", "#FAB180", "#282638"),
    "gelo": ("#4C98B8", "#9CE8F0", "#347D8C", "#D6F4F0", "#F8DCB3", "#FAB180", "#282638"),
    "dragao": ("#347D4C", "#58B868", "#423D56", "#8F63C4", "#F8DCB3", "#FAB180", "#282638"),
    "sombrio": ("#423D56", "#6A5878", "#282638", "#8F63C4", "#F8DCB3", "#FAB180", "#282638"),
    "fada": ("#D76D92", "#F2A8C4", "#8F63C4", "#F8DCB3", "#F8DCB3", "#FAB180", "#282638"),
}
GYM_LEADERS.update(EXTRA_LEADERS)
TYPE_SHAPES.update({kind:kind for kind in EXTRA_LEADERS})
REGIONS = ("johto", "hoenn", "sinnoh", "unova", "kalos", "alola", "galar", "paldea")

def gym_type_icon(kind):
    if kind not in EXTRA_LEADERS:
        return _kanto_type_icon(kind)
    im,d=canvas(12); s=im.width/16
    ink,main,light,secondary,*_=GYM_LEADERS[kind]
    def poly(points,fill,outline=None): d.polygon([(round(x*s),round(y*s)) for x,y in points],fill,outline)
    if kind=="voador":
        poly([(1,8),(5,6),(8,1),(9,6),(15,3),(11,9),(15,12),(9,11),(6,15),(5,10)],main,ink); d.line((3*s,8*s,8*s,8*s),light)
    elif kind=="inseto":
        d.ellipse((5*s,4*s,11*s,12*s),main,ink); poly([(6,6),(1,3),(4,8),(1,11),(6,9)],light,ink); poly([(10,6),(15,3),(12,8),(15,11),(10,9)],light,ink); d.line((7*s,2*s,6*s,0),ink); d.line((9*s,2*s,10*s,0),ink)
    elif kind=="normal":
        d.ellipse((2*s,2*s,14*s,14*s),main,ink); d.ellipse((5*s,5*s,11*s,11*s),secondary); d.ellipse((7*s,7*s,9*s,9*s),light)
    elif kind=="fantasma":
        poly([(3,13),(3,6),(5,2),(11,2),(13,6),(13,13),(10,11),(8,14),(6,11)],main,ink); d.point((6*s,7*s),light); d.point((10*s,7*s),light)
    elif kind=="lutador":
        poly([(2,5),(5,2),(8,5),(11,2),(14,5),(12,8),(14,11),(11,14),(8,11),(5,14),(2,11),(4,8)],main,ink); d.line((5*s,8*s,11*s,8*s),light)
    elif kind=="aco":
        poly([(5,0),(11,0),(16,8),(11,16),(5,16),(0,8)],main,ink); poly([(6,3),(10,3),(13,8),(10,13),(6,13),(3,8)],light); d.line((7*s,4*s,9*s,12*s),secondary)
    elif kind=="gelo":
        for a,b in [((8,1),(8,15)),((2,4),(14,12)),((2,12),(14,4))]: d.line(tuple(round(q*s) for q in (*a,*b)),main,max(1,round(2*s)))
        for x,y in [(8,1),(8,15),(2,4),(14,12),(2,12),(14,4)]: d.point((round(x*s),round(y*s)),ink)
    elif kind=="dragao":
        poly([(2,12),(4,6),(8,7),(11,2),(14,4),(12,9),(15,12),(10,11),(8,15),(6,11)],main,ink); d.point((11*s,6*s),light)
    elif kind=="sombrio":
        poly([(1,3),(7,4),(10,1),(15,3),(12,7),(14,13),(9,11),(6,15),(5,10),(1,8)],main,ink); d.line((4*s,6*s,9*s,8*s),light)
    else:
        poly([(8,1),(10,5),(14,4),(12,8),(15,11),(10,11),(8,15),(6,11),(1,11),(4,8),(2,4),(6,5)],main,ink); d.ellipse((7*s,7*s,9*s,9*s),light)
    return im

def _item_marker(state):
    im,d=canvas(8); fill={"pendente":W,"atual":Y,"feito":F}[state]
    d.rectangle((1,1,6,6),fill,D); d.rectangle((2,2,5,5),"#E8A23C" if state=="atual" else "#F2EFE1" if state=="pendente" else "#347D4C")
    d.line((3,3,3,5),D); d.line((4,3,4,5),D)
    if state=="atual": d.point((4,4),Y)
    elif state=="feito": d.line((2,4,3,5,6,2),W)
    return im

def _snow_route():
    im,d=canvas(16); d.polygon([(0,12),(3,7),(7,8),(10,2),(15,10),(14,14),(3,15)],"#9CE8F0",D); d.polygon([(7,8),(10,2),(13,8),(11,7),(10,8),(9,7)],W); d.line((3,13,8,11,12,12),"#4C98B8"); return im

def _snow_strip():
    im,d=canvas(240,32,"#F2EFE1"); d.rectangle((0,22,239,31),"#D6F4F0"); d.polygon([(0,22),(24,6),(42,23),(66,3),(93,23),(148,18),(183,22),(212,10),(239,22)],"#9CE8F0"); d.polygon([(24,6),(42,23),(34,18),(30,19)],W); d.polygon([(66,3),(93,23),(78,15),(72,17)],W); d.polygon([(212,10),(239,22),(225,18),(218,19)],W)
    for x,y in [(8,14),(52,10),(114,8),(163,13),(199,5),(229,15)]: d.point((x,y),"#4C98B8")
    d.polygon([(0,28),(45,25),(90,29),(140,25),(190,28),(239,25),(239,32),(0,32)],"#D6F4F0"); return im

_old_sprites_by_group=sprites_by_group
def sprites_by_group():
    groups=_old_sprites_by_group()
    for state in STATES: groups["rotas"][f"marc_item_{state}"]=_item_marker(state)
    groups["rotas"]["rota_neve"]=_snow_route(); groups["rotas"]["cenario_neve"]=_snow_strip()
    for region in REGIONS:
        name = f"fundo_{region}"
        background = artwork("rotas", name)
        if background.size != (240, 240) or background.getchannel("A").getextrema() != (255, 255):
            raise ValueError(f"rotas/fontes/{name}.png: esperado fundo opaco de 240×240")
        groups["rotas"][name] = background
    return groups

def _write_gym_sheets(sprites):
    labels = ("Busto", "Espera", "Ataque", "Dano")
    display_names = {"aco": "Aço", "agua": "Água", "dragao": "Dragão",
                     "eletrico": "Elétrico", "psiquico": "Psíquico"}
    try:
        heading_font = ImageFont.truetype("arial.ttf", 14)
    except OSError:
        heading_font = ImageFont.load_default()
        display_names = {}
    batches = {
        "folha_kanto": [kind for kind in GYM_LEADERS if kind not in EXTRA_LEADERS],
        "folha_tipos_restantes": list(EXTRA_LEADERS),
    }
    for filename, kinds in batches.items():
        sheet, draw = canvas(1040, 156 * ((len(kinds) + 1) // 2), W)
        for i, kind in enumerate(kinds):
            x, y = 14 + (i % 2) * 520, 12 + (i // 2) * 156
            name = display_names.get(kind, kind.capitalize())
            draw.text((x, y), name, font=heading_font, fill=D)
            for j, (pose, label) in enumerate(zip(GYM_POSES, labels)):
                column = x + j * 100
                place(sheet, sprites[f"lider_{kind}_{pose}"], column, y + 21, 2)
                draw.text((column + 30, y + 124), label, fill=D)
            place(sheet, sprites[f"emblema_{kind}"], x + 422, y + 49, 3)
            draw.text((x + 424, y + 124), "Emblema", fill=D)
        sheet.convert("RGB").save(ROOT / "ginasios" / f"{filename}.png", optimize=True)


def _write_region_sheet(routes):
    sheet, d = canvas(3 * 252, 3 * 268, W)
    for i, region in enumerate(("kanto", *REGIONS)):
        col, row = i % 3, i // 3
        x, y = 6 + col * 252, 6 + row * 268
        label = "Kanto (referência)" if region == "kanto" else region.capitalize()
        d.text((x, y), label, fill=D)
        background = routes[f"fundo_{region}"]
        sheet.paste(background.resize((240, 240), N), (x, y + 17))
    sheet.convert("RGB").save(ROOT/"rotas"/"folha_regioes.png",optimize=True)

def generate(groups, gym_only=False):
    manifest_path = ROOT / "manifesto.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    gym = groups["ginasios"]
    targets = {"ginasios": [name for kind in GYM_LEADERS for name in (
        *(f"lider_{kind}_{pose}" for pose in GYM_POSES),
        f"emblema_{kind}",
    )]}
    if not gym_only:
        targets["ginasios"] += [f"tipo_{kind}" for kind in EXTRA_LEADERS]
        targets["rotas"] = ["rota_neve", "cenario_neve",
                            *(f"marc_item_{state}" for state in STATES),
                            *(f"fundo_{region}" for region in REGIONS)]
    entries = {entry["arquivo"]: entry for entry in manifest["sprites"]}
    for group, names in targets.items():
        for name in names:
            image = groups[group][name]
            rel = f"{group}/{name}.png"
            indexed(image).save(ROOT / rel, bits=4, optimize=True)
            entries[rel] = metadata(group, name, image)
    manifest["sprites"] = list(entries.values())
    for kind in GYM_LEADERS:
        manifest["animacoes"][f"lider_{kind}"] = {
            "poses": [f"ginasios/lider_{kind}_{pose}.png" for pose in GYM_POSES[1:]],
            "duracao_por_quadro_ms": None,
        }
    manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
                             encoding="utf-8", newline="\n")
    _write_gym_sheets(gym)
    if not gym_only:
        _write_region_sheet(groups["rotas"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--validar", action="store_true", help="Valida a arte gravada")
    mode.add_argument("--gerar-ginasios", action="store_true", help="Gera os líderes, emblemas e folhas")
    args = parser.parse_args()
    groups = sprites_by_group()
    if not args.validar:
        generate(groups, gym_only=args.gerar_ginasios)
    validate(groups)
