"""Gera e valida os 60 efeitos VFX da Fase 11 em pixel art indexada."""
from __future__ import annotations

import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs/arte/fase11/vfx"
INK = "#182030"
WHITE = "#FFF4D6"
TYPES = [
    ("Normal", "#D8D4C8", "#FFF1B5", "#B99F73"), ("Fogo", "#E94B26", "#FFB52E", "#FFE66D"),
    ("Água", "#2678C8", "#36D8E8", "#EAFBFF"), ("Planta", "#287447", "#67C94A", "#C8F05A"),
    ("Elétrico", "#E9B91C", "#FFF04B", "#FFFFFF"), ("Gelo", "#489BC5", "#A3F3FF", "#F2FFFF"),
    ("Lutador", "#AE392B", "#F06A32", "#FFC34A"), ("Veneno", "#792D9D", "#CC43B6", "#F68BE5"),
    ("Terra", "#81502D", "#C58A3B", "#EBC56B"), ("Voador", "#7897B4", "#C8F5FF", "#FFFFFF"),
    ("Psíquico", "#B533A9", "#F36AD7", "#82E8EF"), ("Inseto", "#568A24", "#B6E52D", "#E7FF8B"),
    ("Pedra", "#666970", "#A8A9A5", "#E0D6B8"), ("Fantasma", "#4A397D", "#8865D9", "#CFA7FF"),
    ("Dragão", "#167A79", "#E04451", "#F8C65C"), ("Sombrio", "#292738", "#6D3C72", "#D34564"),
    ("Aço", "#596C7A", "#ADC6D1", "#F1FFFF"), ("Fada", "#D65C98", "#F5A6C5", "#FFE596"),
]
SPECIALS = ["Energia", "Lança-Chamas", "Hidrobomba", "Orbe Folha", "Esfera Elétrica", "Lança de Gelo", "Aura Sphere", "Bomba de Lodo", "Redemoinho de Areia", "Foice de Ar", "Psybeam", "Zumbido", "Power Gem", "Chama Espectral", "Sopro Dracônico", "Pulso Sombrio", "Flash Cannon", "Moonblast"]
STATES = ["Cura", "Buff", "Debuff", "Escudo", "Campo de Velocidade", "Veneno", "Queimadura", "Paralisia", "Sono", "Congelamento", "Clima", "Terreno"]
FAMOUS = ["Lança-Chamas", "Raio / Trovão", "Hidrobomba / Surf", "Raio de Gelo / Nevasca", "Raio Solar", "Folha Navalha", "Terremoto", "Psíquico", "Hiper Raio", "Bola Sombria / Pulso Sombrio", "Deslizamento de Pedras", "Meteoro do Dragão / Garra do Dragão"]

# Ordem contratual do pack: usada pelo catálogo e conferida explicitamente na validação.
EXPECTED_NAMES = [
    "Normal", "Fogo", "Água", "Planta", "Elétrico", "Gelo", "Lutador", "Veneno", "Terra", "Voador", "Psíquico", "Inseto", "Pedra", "Fantasma", "Dragão", "Sombrio", "Aço", "Fada",
    "Energia", "Lança-Chamas", "Hidrobomba", "Orbe Folha", "Esfera Elétrica", "Lança de Gelo", "Aura Sphere", "Bomba de Lodo", "Redemoinho de Areia", "Foice de Ar", "Psybeam", "Zumbido", "Power Gem", "Chama Espectral", "Sopro Dracônico", "Pulso Sombrio", "Flash Cannon", "Moonblast",
    "Cura", "Buff", "Debuff", "Escudo", "Campo de Velocidade", "Veneno", "Queimadura", "Paralisia", "Sono", "Congelamento", "Clima", "Terreno",
    "Lança-Chamas", "Raio / Trovão", "Hidrobomba / Surf", "Raio de Gelo / Nevasca", "Raio Solar", "Folha Navalha", "Terremoto", "Psíquico", "Hiper Raio", "Bola Sombria / Pulso Sombrio", "Deslizamento de Pedras", "Meteoro do Dragão / Garra do Dragão",
]

def catalog(i):
    if i < 18:
        name, *c = TYPES[i]
        return name, "impact", c
    if i < 36:
        name, *c = TYPES[i-18]
        if i == 33:
            c = ["#512E78", "#C34DFF", "#F2C8FF"]
        return SPECIALS[i-18], "projectile", c
    if i < 48:
        j = i - 36
        return STATES[j], "aura", ["#50A65B", "#83D850", "#B8E7EA", "#FFF1B5", "#9ADCF2", "#993FC1", "#EF6538", "#FFE735", "#B99CE8", "#84DDF2", "#75A9DE", "#9ADD62"][j:j+1] + [["#C8F5D0","#F5E8A4","#8996EB","#D3FFFF","#CF8AFF","#D995EE","#FFC04C","#FFF9A1","#BDEFFF","#EDFFFF","#FFE486","#F0EB9A"][j]] + ["#FFF8D8"]
    j = i - 48
    return FAMOUS[j], "projectile" if j in (0,2,3,4,5,8,9) else "impact", [
        ["#E94B26","#FFB52E","#FFE66D"], ["#D8B52C","#FFF04B","#FFFFFF"], ["#2678C8","#36D8E8","#EAFBFF"],
        ["#489BC5","#A3F3FF","#F2FFFF"], ["#C99724","#5DBA42","#FFFFFF"], ["#287447","#B6E52D","#E7FF8B"],
        ["#81502D","#C58A3B","#EBC56B"], ["#B533A9","#82E8EF","#FFFFFF"], ["#D97822","#FFC34A","#FFFFFF"],
        ["#512E78","#C34DFF","#F2C8FF"], ["#666970","#A8A9A5","#E0D6B8"], ["#167A79","#E04451","#F8C65C"]][j]

def frame(i, f):
    name, mode, colors = catalog(i)
    dark, mid, light = INK, colors[0], colors[1]
    hi = colors[2] if len(colors) > 2 else WHITE
    im = Image.new("RGBA", (32,32), (0,0,0,0)); d=ImageDraw.Draw(im)
    def poly(p, fill=mid, outline=dark): d.polygon(p, fill=fill, outline=outline)
    def line(p, fill=light, w=1): d.line(p, fill=fill, width=w)
    def dot(x,y,col=hi): d.point((x,y),fill=col)
    phase = (f-1.5)
    # Each type gets its own recognizable silhouette. Phase changes are integer-pixel only.
    if mode == "impact":
        extent = (5,8,12,10)[f]
        if i in (49,54,55,58,59):
            # Golpes famosos de impacto, com desenhos dedicados e progressão visível.
            if i == 49:  # coluna vertical de raio e explosão de faíscas
                h=(9,23,28,13)[f]; top=29-h
                poly([(13,29),(11,top+4),(15,top+1),(13,top),(20,top),(18,top+5),(22,29)],dark,light)
                poly([(15,28),(14,top+4),(17,top+2),(16,top),(18,top),(17,top+6),(19,28)],hi,dark)
                for x,y in [(6,12),(25,8),(7,24),(26,22),(10,6),(22,27)][:2+f*1]:
                    line([(x-2,y),(x+2,y)],light); line([(x,y-2),(x,y+2)],hi)
            elif i == 54:  # terremoto: fissura e três placas de rocha para cima
                line([(1,26),(7,22),(11,27),(16,21),(20,26),(25,20),(31,24)],dark,5)
                line([(2,25),(7,21),(11,26),(16,20),(20,25),(25,19),(30,23)],light,2)
                poly([(3,25),(5,14-f),(11,11-f),(15,23),(10,27)],dark,mid)
                poly([(4,22),(7,15-f),(10,13-f),(12,23),(9,25)],mid,dark)
                poly([(11,24),(14,7-f),(20,8-f),(23,25),(17,28)],dark,light)
                poly([(14,21),(16,10-f),(19,11-f),(21,23),(17,25)],mid,dark)
                poly([(20,25),(23,11-f),(29,14-f),(30,25),(25,28)],dark,mid)
                poly([(24,23),(26,15-f),(28,16-f),(28,24),(25,26)],light,dark)
                for x,y in [(6,13-f),(15,6-f),(24,10-f)]: line([(x,y),(x+2,y-2)],hi)
            elif i == 55:  # anéis psíquicos magenta/ciano concêntricos
                radii=((5,8),(8,12),(11,15),(7,10))[f]
                for r,col,w in [(radii[1],dark,3),(radii[1]-1,mid,2),(radii[0],light,2)]:
                    d.ellipse((16-r,16-r,16+r,16+r),outline=col,width=w)
                d.ellipse((13,13,19,19),fill=hi,outline=dark)
                for x,y in [(5,8),(25,9),(7,24),(24,23)]: dot(x,y,light if f%2 else hi)
            elif i == 58:  # quatro pedregulhos caindo e se partindo
                rocks=[(1,4),(7,1),(13,3),(19,6)]
                for k,(x,y) in enumerate(rocks):
                    fall=(3,7,11,14)[f]
                    xx=x+(k%2)*(f-1)*2
                    yy=min(22,y+fall)
                    poly([(xx,yy+5),(xx+1,yy+1),(xx+5,yy-1),(xx+9,yy+2),(xx+10,yy+7),(xx+6,yy+10),(xx+1,yy+9)],dark,light)
                    poly([(xx+2,yy+4),(xx+5,yy+1),(xx+8,yy+4),(xx+7,yy+7),(xx+3,yy+7)],mid,dark)
                    line([(xx+2,yy+3),(xx+5,yy+1),(xx+7,yy+4)],hi)
                if f>=2:
                    for x,y in [(6,26),(13,28),(20,25),(27,27)]: poly([(x,y-2),(x+2,y),(x,y+2),(x-1,y)],mid,light)
            else:  # meteoro carmesim-dourado em ondas dracônicas
                r=(4,7,10,6)[f]
                # Duas ondas em forma de asas/mandíbulas enquadram o meteoro central.
                poly([(2,18),(6,10),(12,8),(10,13),(15,15),(10,17),(7,24),(4,21)],dark,mid)
                poly([(30,18),(26,10),(20,8),(22,13),(17,15),(22,17),(25,24),(28,21)],dark,light)
                line([(3,17),(7,12),(11,11),(9,15),(14,16)],hi,1)
                line([(29,17),(25,12),(21,11),(23,15),(18,16)],hi,1)
                d.ellipse((16-r-2,13-r,16+r+2,13+r+2),fill=dark,outline=light,width=2)
                d.ellipse((12,9,20,17),fill=mid,outline=dark)
                d.ellipse((14,10,18,14),fill=hi,outline=dark)
                d.arc((1,7,31,30),190,350,fill=mid,width=3)
                d.arc((3,4,29,28),10,170,fill=light,width=2)
                for x,y in [(4,6),(27,6),(4,26),(27,25)]: line([(x-1,y),(x+2,y-2),(x+1,y+2)],hi)
        elif i == 0: # bright starburst
            poly([(16,16-extent),(19,12),(22,13),(21,16),(27,15),(22,18),(24,22),(18,20),(16,27),(14,20),(9,22),(12,17),(6,15),(13,14)],mid)
            d.polygon([(16,13),(18,15),(21,15),(18,17),(19,20),(16,18),(13,20),(14,17),(11,16),(14,15)],fill=hi)
        elif i == 13:
            # Garra espectral com recorte lavanda, violeta e brilho branco-violeta.
            for k in range(3):
                x=7+k*7; y=23-k*2+int(phase)
                line([(x,y),(x+1,y-5),(x+4,y-8),(x+5,y-13)],dark,4)
                line([(x,y),(x+1,y-5),(x+4,y-8),(x+5,y-13)],mid,2)
                line([(x+3,y-7),(x+5,y-11)],light,1)
            line([(8,25),(13,21),(18,22),(25,15)],hi,1)
            for x,y in [(8,8),(24,7),(26,24)]: dot(x,y,light)
        elif i in (1,6,14,15,17):
            # flame-claw, fist rings, ghost talon, dragon slash, bite, fairy star spray
            if i==6:
                for r,col in [(extent,dark),(extent-2,mid),(max(2,extent-5),light)]: d.ellipse((16-r,16-r,16+r,16+r),outline=col,width=1)
                poly([(12,16),(14,12),(17,11),(20,13),(19,15),(16,14),(14,18),(17,21),(14,22),(11,19)])
            elif i==15:
                poly([(4,11),(9,13),(13,9),(16,13),(19,9),(23,13),(28,10),(27,20),(22,23),(19,19),(16,24),(13,19),(8,23),(5,19)],dark,light)
                poly([(6,12),(10,14),(13,11),(16,15),(19,11),(22,14),(26,12),(25,18),(21,20),(18,17),(16,21),(13,17),(10,20),(7,18)],mid,dark)
                for x in (11,19): poly([(x,15),(x+3,15),(x+1,20)],hi,dark)
                line([(7,12),(10,13),(13,10),(16,14),(19,10),(22,13),(26,11)],light)
            elif i==17:
                for x,y in [(9,10),(22,8),(24,19),(8,23),(17,6)]:
                    poly([(x,y-3),(x+1,y-1),(x+4,y),(x+1,y+1),(x,y+4),(x-1,y+1),(x-4,y),(x-1,y-1)],mid)
                    dot(x,y,hi)
            else:
                for k in range(3):
                    x=9+k*6; y=21-k*2+int(phase)
                    line([(x,y),(x+2,y-4),(x+3,y-2),(x+5,y-8)],dark,3)
                    line([(x,y),(x+2,y-4),(x+3,y-2),(x+5,y-8)],mid,1)
                if i in (1,14): line([(12,17),(15,12),(17,14),(21,8)],hi)
        elif i in (2,9):
            # water splash / paired wind crescents
            if i==2:
                poly([(4,18),(8,13),(10,16),(13,10),(16,16),(19,8),(23,15),(27,13),(25,21),(20,24),(10,23)])
                line([(7,19),(12,19),(15,21),(20,20),(24,17)],hi,2)
                for x,y in [(7,9),(24,7),(27,11)]: d.ellipse((x,y,x+2,y+3),fill=hi,outline=dark)
            else:
                for shift in (0,5):
                    line([(5,22-shift),(11,16-shift),(17,14-shift),(24,8-shift)],dark,4)
                    line([(5,22-shift),(11,16-shift),(17,14-shift),(24,8-shift)],mid,2)
                dot(7,8,hi); dot(25,23,hi)
        elif i in (3,11):
            line([(5,25),(9,20),(12,21),(15,15),(19,17),(24,8)],dark,4); line([(5,25),(9,20),(12,21),(15,15),(19,17),(24,8)],mid,2)
            for x,y in [(9,17),(14,12),(20,9),(21,19)]: poly([(x,y),(x+3,y-2),(x+2,y+2),(x,y+3)],light)
        elif i in (4,10):
            line([(7,6),(12,12),(10,15),(17,17),(13,20),(23,27)],dark,3); line([(25,5),(20,11),(22,15),(15,17),(19,21),(9,27)],dark,3)
            line([(7,6),(12,12),(10,15),(17,17),(13,20),(23,27)],mid,1); line([(25,5),(20,11),(22,15),(15,17),(19,21),(9,27)],mid,1); d.rectangle((14,14,18,18),fill=hi,outline=dark)
        elif i==5:
            poly([(16,4),(20,12),(18,15),(25,12),(21,19),(25,24),(17,21),(14,27),(12,20),(7,21),(12,15),(9,11),(15,13)])
            line([(16,7),(15,15),(18,17),(15,20)],hi)
            for x,y in [(6,8),(24,7),(26,24)]: line([(x,y),(x+2,y-2),(x+1,y+2)],light)
        elif i==7:
            poly([(14,5),(18,10),(15,14),(20,11),(23,15),(19,17),(24,21),(18,23),(15,28),(13,22),(8,24),(11,18),(7,14),(12,13)])
            for x,y in [(5,10),(25,10),(26,25)]: d.ellipse((x,y,x+2,y+3),fill=light,outline=dark)
        elif i==8 or i==12 or i==16:
            if i==8:
                poly([(2,22),(8,16),(12,18),(16,10),(20,14),(27,12),(30,23),(25,28),(7,27)])
                line([(8,22),(13,19),(15,15),(17,20),(22,17),(25,20)],light,2)
            elif i==12:
                poly([(4,19),(8,12),(14,14),(17,5),(24,8),(28,18),(22,25),(9,26)])
                line([(17,7),(15,13),(19,16),(14,20),(17,24)],dark,2); dot(10,17,hi)
            else:
                poly([(4,18),(11,14),(19,14),(28,10),(24,17),(29,21),(18,19),(11,22)])
                line([(7,16),(14,16),(21,15),(26,12)],hi,2); dot(24,23,hi)
        else:
            # Type-specific slash/pulse
            line([(6,24),(11,19),(14,19),(17,13),(20,14),(26,7)],dark,5)
            line([(6,24),(11,19),(14,19),(17,13),(20,14),(26,7)],mid,2)
            for x,y in [(8,9),(24,22),(12,7)]: dot(x,y,light)
        # dissipating chips
        if f>=2:
            for x,y in [(4,7),(27,7),(6,27),(25,25)][:2+f]: dot(x+(f%2),y,light)
    elif mode == "projectile":
        if f==3:
            d.ellipse((9,9,23,23),fill=dark,outline=mid); d.ellipse((11,11,21,21),fill=light,outline=dark); d.ellipse((14,14,18,18),fill=hi)
            for x,y in [(5,10),(25,8),(6,24),(26,22)]: line([(x,y),(x+2,y-2),(x+1,y+2)],mid)
        else:
            shift = (9,5,1)[f]
            if i == 18:
                # Feixe/estrela multifásica, ocupa quase todo o quadro.
                poly([(16,3-shift),(19,11-shift),(27,7-shift),(22,14-shift),(29,17-shift),(21,19-shift),(25,27-shift),(17,22-shift),(12,29-shift),(13,20-shift),(4,22-shift),(11,16-shift),(5,10-shift),(14,12-shift)],mid, dark)
                poly([(16,8-shift),(18,14-shift),(23,13-shift),(19,17-shift),(21,22-shift),(16,19-shift),(12,23-shift),(14,17-shift),(10,14-shift),(15,14-shift)],light,dark)
                dot(16,15-shift,hi)
            elif i == 22:
                # Raio elétrico serrilhado com bifurcações laterais.
                line([(17,29-shift),(11,22-shift),(16,19-shift),(9,14-shift),(16,13-shift),(13,5-shift),(23,12-shift),(18,15-shift),(24,20-shift),(18,22-shift),(20,28-shift)],dark,5)
                line([(17,29-shift),(11,22-shift),(16,19-shift),(9,14-shift),(16,13-shift),(13,5-shift),(23,12-shift),(18,15-shift),(24,20-shift),(18,22-shift),(20,28-shift)],light,2)
                line([(14,18-shift),(7,17-shift),(11,22-shift)],mid,2); dot(16,15-shift,hi)
            elif i == 24:
                d.ellipse((5,7-shift,27,29-shift),fill=dark,outline=light,width=2)
                d.ellipse((8,10-shift,24,26-shift),fill=mid,outline=dark,width=1)
                d.arc((7,8-shift,26,27-shift),195,330,fill=hi,width=2)
                d.arc((9,11-shift,23,25-shift),15,190,fill=light,width=2)
                d.ellipse((14,14-shift,19,19-shift),fill=hi,outline=dark)
            elif i == 30:
                # Aglomerado de diamantes/cristais facetados, sem leitura de esfera.
                poly([(16,3-shift),(20,11-shift),(17,14-shift),(24,10-shift),(28,17-shift),(21,20-shift),(24,27-shift),(16,23-shift),(10,28-shift),(11,20-shift),(4,17-shift),(11,13-shift),(9,8-shift)],dark,light)
                poly([(16,5-shift),(19,12-shift),(16,16-shift),(13,12-shift)],hi,dark)
                poly([(6,17-shift),(12,14-shift),(14,19-shift),(11,23-shift)],mid,dark)
                poly([(19,17-shift),(26,16-shift),(21,22-shift),(17,20-shift)],light,dark)
            elif i == 34:
                # Flash Cannon: feixe espesso prateado, com cruzes de brilho.
                poly([(4,25-shift),(9,21-shift),(18,7-shift),(25,4-shift),(23,12-shift),(13,25-shift),(8,28-shift)],dark,light)
                line([(7,24-shift),(13,20-shift),(21,9-shift),(24,7-shift)],hi,3)
                for x,y in [(10,10-shift),(23,19-shift),(27,8-shift)]:
                    line([(x-2,y),(x+2,y)],hi,1); line([(x,y-2),(x,y+2)],hi,1)
            elif i == 51:
                # Raio de Gelo: feixe largo serrilhado com cristais laterais.
                poly([(3,27-shift),(8,20-shift),(12,19-shift),(14,13-shift),(18,14-shift),(22,6-shift),(27,4-shift),(25,11-shift),(21,16-shift),(19,22-shift),(14,23-shift),(10,29-shift)],dark,mid)
                poly([(7,24-shift),(12,20-shift),(15,16-shift),(18,17-shift),(22,10-shift),(25,8-shift),(21,16-shift),(18,21-shift),(13,24-shift)],light,dark)
                line([(8,23-shift),(14,19-shift),(17,17-shift),(22,11-shift)],hi,2)
                poly([(5,13-shift),(9,8-shift),(10,15-shift)],mid,light)
                poly([(22,25-shift),(25,19-shift),(27,26-shift)],mid,light)
            elif i == 35:
                # Lua crescente rosa-dourada com estrelas periféricas.
                d.ellipse((6,5-shift,27,27-shift),fill=mid,outline=dark,width=2)
                d.ellipse((13,2-shift,29,21-shift),fill=dark,outline=dark)
                d.arc((7,6-shift,26,26-shift),80,285,fill=light,width=2)
                for x,y in [(7,9-shift),(24,23-shift),(20,5-shift)]:
                    poly([(x,y-3),(x+1,y-1),(x+3,y),(x+1,y+1),(x,y+3),(x-1,y+1),(x-3,y),(x-1,y-1)],light,dark); dot(x,y,hi)
            elif i == 48:
                # Rajada de fogo em camadas: núcleo branco, amarelo, laranja, vermelho.
                poly([(16,29-shift),(9,25-shift),(11,20-shift),(6,16-shift),(12,14-shift),(10,9-shift),(16,12-shift),(19,4-shift),(22,11-shift),(27,15-shift),(22,19-shift),(25,24-shift)],dark,mid)
                poly([(16,27-shift),(11,23-shift),(14,19-shift),(10,16-shift),(15,15-shift),(14,11-shift),(18,14-shift),(20,8-shift),(23,14-shift),(25,16-shift),(21,20-shift),(22,24-shift)],mid,light)
                line([(16,26-shift),(15,21-shift),(17,18-shift),(16,15-shift),(20,12-shift),(20,18-shift),(18,22-shift)],hi,2)
            elif i == 50:
                # Torrente larga com espinha ciano e espuma branca segmentada.
                poly([(6,29-shift),(3,24-shift),(8,20-shift),(5,16-shift),(11,13-shift),(9,8-shift),(16,5-shift),(20,10-shift),(25,12-shift),(22,17-shift),(29,21-shift),(25,27-shift),(19,24-shift),(13,29-shift)],dark,mid)
                poly([(8,26-shift),(7,22-shift),(12,19-shift),(10,15-shift),(16,11-shift),(18,16-shift),(23,15-shift),(20,20-shift),(25,22-shift),(22,24-shift),(16,21-shift),(12,26-shift)],light,dark)
                for x,y in [(8,16),(13,8),(22,12),(25,20)]: d.ellipse((x-1,y-1-shift,x+2,y+1-shift),fill=hi,outline=dark)
            elif i == 52:
                # Raio Solar maciço, dourado-esmeralda com núcleo branco.
                poly([(3,30-shift),(7,21-shift),(14,7-shift),(22,2-shift),(27,4-shift),(24,13-shift),(17,27-shift),(10,31-shift)],dark,mid)
                poly([(7,27-shift),(11,21-shift),(17,9-shift),(22,6-shift),(21,13-shift),(15,25-shift),(10,29-shift)],light,dark)
                line([(8,26-shift),(13,20-shift),(18,10-shift),(21,8-shift)],hi,3)
                for x,y in [(7,12-shift),(25,15-shift),(13,5-shift)]: line([(x-2,y),(x+2,y)],hi); line([(x,y-2),(x,y+2)],hi)
            elif i == 53:
                # Quatro folhas cortantes abrindo em leque e girando por quadro.
                fan=[[(6,24-shift),(7,12-shift),(14,7-shift),(12,18-shift)],[(9,27-shift),(12,13-shift),(18,5-shift),(16,20-shift)],[(14,27-shift),(18,14-shift),(25,9-shift),(21,23-shift)],[(18,27-shift),(22,17-shift),(28,16-shift),(24,27-shift)]]
                for k,pts in enumerate(fan):
                    pts=[(max(2,min(29,x+(f%2)*(1 if k%2 else -1))),y) for x,y in pts]
                    poly(pts,dark,light); line([pts[0],pts[2]],hi,1)
            elif i == 56:
                # Hiper Raio: feixe largo diagonal com aro de energia e núcleo branco.
                poly([(3,28-shift),(8,21-shift),(17,8-shift),(24,3-shift),(28,4-shift),(25,12-shift),(15,25-shift),(8,30-shift)],dark,mid)
                line([(7,25-shift),(13,20-shift),(21,9-shift),(25,6-shift)],light,5)
                line([(9,24-shift),(15,18-shift),(22,9-shift)],hi,2)
                line([(7,20-shift),(11,16-shift)],mid,2); line([(20,25-shift),(25,19-shift)],hi,1)
            elif i == 57 or i == 33:
                # Orbe sombrio pulsante com anéis violeta-neon bem destacados.
                r=(9,11,8)[f]
                d.ellipse((16-r,16-shift-r,16+r,16-shift+r),fill=dark,outline=light,width=2)
                d.ellipse((16-r+3,16-shift-r+3,16+r-3,16-shift+r-3),outline=mid,width=2)
                d.arc((5,7-shift,28,27-shift),205,345,fill=light,width=2)
                d.arc((7,4-shift,26,25-shift),20,165,fill=hi,width=2)
                d.ellipse((14,13-shift,18,17-shift),fill=dark,outline=hi)
                for x,y in [(5,13-shift),(27,18-shift),(11,5-shift)]: dot(x,y,hi)
            elif i in (20,32,50):
                poly([(7,27-shift),(10,20-shift),(12,14-shift),(16,7-shift),(20,14-shift),(24,20-shift),(25,27-shift),(19,24-shift),(13,24-shift)])
                line([(14,24-shift),(16,17-shift),(18,13-shift),(20,21-shift)],hi,2)
            elif i in (23,51):
                poly([(16,3-shift),(21,12-shift),(18,12-shift),(24,24-shift),(16,21-shift),(9,26-shift),(13,15-shift),(10,15-shift)])
                line([(16,7-shift),(15,18-shift),(17,21-shift)],hi)
            elif i in (18,22,24,30,34,35,48,52,56,57):
                r=5 if i not in (56,57) else 7
                d.ellipse((16-r,15-shift-r,16+r,15-shift+r),fill=dark,outline=mid)
                d.ellipse((17-r//2,14-shift-r//2,17+r//2,14-shift+r//2),fill=light,outline=dark)
                d.ellipse((15,12-shift,17,14-shift),fill=hi)
                if i in (48,52,56):
                    for k in range(3): line([(16,20-shift+k*2),(13-k,25-shift+k*2),(16,29-shift+k*2)],mid)
                elif i==57:
                    d.arc((9,7-shift,24,23-shift),30,260,fill=light,width=2)
            elif i in (19,31):
                poly([(16,5-shift),(22,14-shift),(21,20-shift),(16,27-shift),(12,21-shift),(10,15-shift)])
                poly([(16,11-shift),(19,17-shift),(16,22-shift),(13,17-shift)],light,dark)
                dot(16,16-shift,hi)
            elif i in (25,26):
                poly([(14,6-shift),(21,15-shift),(22,20-shift),(18,25-shift),(11,24-shift),(8,19-shift),(10,14-shift)])
                for x,y in [(8,11-shift),(23,10-shift),(24,25-shift)]: d.ellipse((x,y,x+3,y+3),fill=light,outline=dark)
            elif i in (27,33):
                for r in (4,8): d.arc((16-r,16-shift-r,16+r,16-shift+r),195,350,fill=dark,width=3); d.arc((16-r,16-shift-r,16+r,16-shift+r),195,350,fill=mid,width=1)
                line([(9,21-shift),(16,14-shift),(23,7-shift)],dark,3); line([(9,21-shift),(16,14-shift),(23,7-shift)],light)
            else:
                # leaf fan / sonic waves / psychedelic ray
                if i in (21,53):
                    for x,y in [(9,17-shift),(15,13-shift),(21,17-shift)]: poly([(x,y),(x+5,y-6),(x+4,y+1),(x,y+3)],mid)
                elif i in (28,55):
                    for r in (4,7): d.arc((16-r,15-shift-r,16+r,15-shift+r),200,340,fill=mid,width=2)
                    d.ellipse((12,11-shift,20,19-shift),fill=light,outline=dark)
                elif i==29:
                    for r in (4,7,10): d.arc((16-r,15-shift-r,16+r,15-shift+r),195,345,fill=dark,width=2); d.arc((16-r,15-shift-r,16+r,15-shift+r),195,345,fill=mid,width=1)
                else:
                    poly([(13,25-shift),(17,18-shift),(13,17-shift),(20,7-shift),(18,15-shift),(23,16-shift),(16,24-shift)],mid)
        if f<3 and f%2==1: dot(25,8,hi)
    else:
        # Auras remain ring-shaped with a clear 12x12 center.
        radius = (10,13,11,8)[f]
        d.ellipse((16-radius,16-radius,16+radius,16+radius),outline=dark,width=3)
        d.ellipse((16-radius,16-radius,16+radius,16+radius),outline=mid,width=1)
        if i==39:
            for x,y in [(10,7),(17,5),(23,10),(21,19),(13,23),(7,16)]: poly([(x,y-3),(x+3,y-1),(x+3,y+2),(x,y+3),(x-2,y+1),(x-2,y-2)],mid)
        elif i==40:
            for k in range(4): line([(3+k*6,7),(7+k*6,12),(3+k*6,17),(7+k*6,23)],light)
        elif i in (36,37,38):
            for x,y in [(8,16),(13,8),(22,9),(25,18),(16,24)]:
                if i==36: line([(x,y+3),(x,y-3)],hi,2); line([(x-2,y),(x+2,y)],hi,2)
                elif i==37: poly([(x,y-4),(x+3,y),(x+1,y),(x+1,y+4),(x-1,y+4),(x-1,y),(x-3,y)])
                else: poly([(x,y+4),(x+3,y),(x+1,y),(x+1,y-4),(x-1,y-4),(x-1,y),(x-3,y)])
        elif i in (41,42,43,44,45):
            for k,(x,y) in enumerate([(8,17),(12,9),(22,8),(25,18),(16,24)]):
                if i==41: d.ellipse((x-2,y-2-f%2,x+2,y+2-f%2),fill=light,outline=dark)
                elif i==42: poly([(x,y+3),(x-2,y),(x,y-4),(x+2,y),(x+1,y+3)])
                elif i==43: line([(x-2,y-3),(x+1,y-1),(x-1,y+1),(x+2,y+3)],dark,2); line([(x-2,y-3),(x+1,y-1),(x-1,y+1),(x+2,y+3)],hi)
                elif i==44:
                    d.ellipse((x-2,y-2,x+2,y+2),fill=light,outline=dark); line([(x+2,y-4),(x+4,y-4),(x+4,y-2),(x+2,y-2)],hi)
                else: poly([(x,y-4),(x+3,y),(x,y+4),(x-3,y)],light)
        elif i==46:
            for k in range(5):
                x=5+k*5; y=6+(k%2)*14
                line([(x,y),(x+2,y+3),(x+1,y+6)],light,2)
            d.ellipse((12,3,20,10),fill=hi,outline=dark)
        else:
            d.ellipse((5,21,27,28),outline=dark,width=3); d.ellipse((5,21,27,28),outline=light,width=1)
            for x in (8,14,20,25): line([(x,22),(x+1,19)],hi)
        # orbiting spark flecks, never entering the clear core
        for k in range(4):
            a=(f*0.6+k*math.pi/2)
            x=round(16+radius*math.cos(a)); y=round(16+radius*math.sin(a)); dot(x,y,hi)
    # Cap all opaque colors to the declared effect palette and export indexed below.
    if mode == "impact":
        scale = (0.72, 0.92, 1.12, 0.70)[f]
        size = max(1, round(32 * scale))
        blown = im.resize((size, size), Image.Resampling.NEAREST)
        canvas = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
        x, y = (32 - size) // 2, (32 - size) // 2
        canvas.alpha_composite(blown, (x, y))
        im = canvas
    return im

def indexed(im, palette):
    colors=[(0,0,0)]+[tuple(bytes.fromhex(c[1:])) for c in palette]
    pal=Image.new("P",(1,1)); flat=[]
    for c in colors: flat.extend(c)
    flat += [0]*(768-len(flat)); pal.putpalette(flat)
    # Snap any drawing colors into the effect's fixed palette; all drawing colors are listed.
    rgb=Image.new("RGB",im.size)
    src=im.convert("RGBA"); px=src.load(); out=rgb.load()
    mapping={tuple(bytes.fromhex(c[1:])):n+1 for n,c in enumerate(palette)}
    for y in range(im.height):
        for x in range(im.width):
            r,g,b,a=px[x,y]; out[x,y]=(r,g,b) if a else (0,0,0)
    q=rgb.quantize(palette=pal,dither=Image.Dither.NONE)
    alpha=src.getchannel("A").point(lambda a:255 if a else 0)
    q.putdata([0 if a==0 else max(1,v) for v,a in zip(q.tobytes(),alpha.tobytes())])
    q.info["transparency"]=0
    return q

def generate():
    OUT.mkdir(parents=True,exist_ok=True)
    all_frames=[]
    for i in range(60):
        name,mode,colors=catalog(i); palette=[INK,*colors,WHITE]
        # Remove duplicates while retaining order, maximum 5 opaque colors.
        palette=list(dict.fromkeys(palette))
        for f in range(4):
            im=indexed(frame(i,f),palette)
            path=OUT/f"vfx_{i:02d}_f{f}.png"; im.save(path,optimize=True)
            all_frames.append((i,f,im))
    sheet=Image.new("RGB",(390,60*78),(28,32,48)); d=ImageDraw.Draw(sheet)
    font=ImageFont.load_default()
    for i in range(60):
        name,_,_=catalog(i); y=i*78
        d.text((2,y+3),f"{i:02d} {name[:19]}",font=font,fill="#FFF4D6")
        for f in range(4):
            im=Image.open(OUT/f"vfx_{i:02d}_f{f}.png").convert("RGBA").resize((64,64),Image.Resampling.NEAREST)
            sheet.paste(im,(126+f*64,y+4),im)
    sheet.save(OUT/"folha.png",optimize=True)
    catalog_lines="\n".join(f"- `{i:02d}` — {catalog(i)[0]} ({ {'impact':'impacto','projectile':'projétil','aura':'aura'}[catalog(i)[1]] })." for i in range(60))
    readme=("""# Efeitos de batalha Fase 11

Pacote com 60 efeitos originais em pixel art GBA/FireRed, cada um com quatro quadros de 32×32 px. Os PNGs são indexados (modo P), têm transparência no índice 0, alfa binário e no máximo 15 cores opacas. Os quatro quadros de cada efeito compartilham uma paleta idêntica. `folha.png` exibe cada quadro ampliado a 2× com nearest-neighbor.

## Progressão

- Impactos: os quadros mostram surgimento, pico, expansão/estilhaços e dissipação.
- Projéteis: os três primeiros quadros animam o voo; o quarto mostra o impacto no alvo.
- Auras: pulsam ao redor do Pokémon com centro aberto.

## Catálogo fechado

"""+catalog_lines+"""

Arte original criada para TamaPoke, sem extração de jogos.
""")
    (OUT/"LEIAME.md").write_text(readme,encoding="utf-8")

def validate():
    errors=[]; expected={f"vfx_{i:02d}_f{f}.png" for i in range(60) for f in range(4)}
    actual_names=[catalog(i)[0] for i in range(60)]
    if actual_names != EXPECTED_NAMES:
        mismatches=[f"{i:02d}: esperado {EXPECTED_NAMES[i]!r}, obtido {actual_names[i]!r}" for i in range(60) if actual_names[i] != EXPECTED_NAMES[i]]
        errors.append("catálogo 00..59 fora do contrato: " + "; ".join(mismatches))
    if catalog(54)[0] != "Terremoto" or catalog(55)[0] != "Psíquico" or catalog(56)[0] != "Hiper Raio" or catalog(57)[0] != "Bola Sombria / Pulso Sombrio":
        errors.append("IDs 54..57 fora do contrato obrigatório")
    found={p.name for p in OUT.glob("vfx_*.png")}
    if found!=expected: errors.append(f"arquivos esperados 240, encontrados {len(found)} (faltando {len(expected-found)}, extras {len(found-expected)})")
    count=0
    for i in range(60):
        frames=[]
        for f in range(4):
            path=OUT/f"vfx_{i:02d}_f{f}.png"
            try:
                im=Image.open(path)
                if im.format!="PNG" or im.mode!="P" or im.size!=(32,32) or im.info.get("transparency")!=0: errors.append(f"{path.name}: formato/modo/dimensão/transparência inválido")
                colors=set(im.tobytes()); opaque=colors-{0}
                if len(opaque)>15: errors.append(f"{path.name}: {len(opaque)} cores opacas (>15)")
                if len(im.getcolors(256) or [])>16: errors.append(f"{path.name}: paleta ativa excede 16 entradas")
                if colors-{0,*range(1,16)}: errors.append(f"{path.name}: índices alfa inválidos")
                if im.mode == "P":
                    alpha=im.convert("RGBA").getchannel("A")
                    if any(alpha.histogram()[1:255]): errors.append(f"{path.name}: alfa não binário")
                frames.append((im.getpalette(),im.info.get("transparency")))
                count+=1
            except Exception as e: errors.append(f"{path.name}: {e}")
        if len(frames)==4 and any(x!=frames[0] for x in frames[1:]): errors.append(f"vfx_{i:02d}: paletas dos quadros diferentes")
    if errors:
        print(f"ERRO: {count}/240 PNGs verificados; {len(errors)} erros")
        for e in errors: print(e)
        raise SystemExit(1)
    print("OK: 240 valid PNGs; mode P, 32x32, transparency=0, binary alpha, <=15 opaque colors, identical 4-frame palettes; 0 errors.")

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__); p.add_argument("--validar",action="store_true"); a=p.parse_args()
    if not a.validar: generate()
    validate()
