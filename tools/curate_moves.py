#!/usr/bin/env python3
# Curadoria automatica de golpes (Fase 7.1). So stdlib.
# Uso: python -I tools/curate_moves.py
# Gera tools/moves_curated.json e docs/battle/golpes-lista.md (revisao humana).
# Determinístico: mesma entrada, mesma saida (desempate sempre por id).
import csv
import json
import os
import re
import sys
from collections import defaultdict

BASE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(BASE, 'downloads', 'pokeapi')
OUT_JSON = os.path.join(BASE, 'moves_curated.json')
OUT_MD = os.path.normpath(os.path.join(BASE, '..', 'docs', 'battle', 'golpes-lista.md'))
PT_JSON = os.path.join(BASE, 'moves_pt.json')
EFF_MAP_JSON = os.path.join(BASE, 'moves_effects_map.json')

TOTAL_ALVO = 150          # total aproximado pedido no contrato
MAX_ESPECIE = 1025        # so especies base (formas >10000 ficam de fora)
LANG_EN = '9'             # languages.csv: 9 = en
LANG_PT = '13'            # languages.csv: 13 = pt-br (nao existe em move_names.csv)
ALVO_DANO = {'9', '10'}   # 10 = selected-pokemon; 9 = all-other-pokemon (em 1x1 e alvo unico)
CATEGORIA = {'2': 'physical', '3': 'special', '1': 'status'}
TIPOS_DANO_MAX = 18       # ids 1..18 (19 stellar e 10001+ ficam de fora)

# Efeitos que indicam dois turnos, recarga, recuo, desmaio, fuga/prisao ou fixo (texto em ingles do PokeAPI)
EXCLUIR_EFEITO = re.compile(
    r"recoil|receives|takes damage equal|user takes|\bcharg|recharg|foregoes|next turn|"
    r"turns? later|dodging|faints|fleeing|\d+-\d+ turns|for two turns|requires a turn",
    re.I)

# Fase 8.12 (D8): golpes fortes com recarga (Hyper Beam e parentes). O filtro de efeito os exclui de proposito (o motor
# antigo nao tinha recarga); agora entram POR FORA da selecao automatica, na ordem desta lista e DEPOIS dos 150 golpes
# ordenados por id: os indices de BMOVES (save, gyms_plans.h) dos golpes antigos nao mudam. Poder = o do PokeAPI
# (150; Prismatic Laser 160), cerca de 2x o poder tipico dos golpes comuns (ver docs/battle/RECARGA-8-12.md).
RECARGA = ['hyper-beam', 'giga-impact', 'blast-burn', 'hydro-cannon', 'frenzy-plant',
           'roar-of-time', 'rock-wrecker', 'prismatic-laser']
RECARGA_EFEITO = re.compile(r'recharg', re.I)

# Fase 8.13 (D9): golpes de apoio de terreno de campo. Entram NO FIM de BMOVES (depois de RECARGA, indices 158..161)
# para que nenhum indice existente (0..157) mude no save ou em gyms_plans.h.
TERRENO = ['electric-terrain', 'grassy-terrain', 'misty-terrain', 'psychic-terrain']

# Fase 10.E (D6, D7) fatia 1: golpes de dano PURO que o motor ja executa (sem efeito novo), ao FIM de BMOVES (indices
# 162..), para nao mudar nenhum indice antigo. Regra: dano com poder numerico, alvo unico/todos os rivais (em 1x1 igual),
# um golpe so, categoria PokeAPI damage/damage-ailment/damage-lower (o efeito secundario por chance se ignora, como no
# Flamethrower), sem dreno nem recuo, aprendido por nivel por 2 especies ou mais. Os de efeito proprio (dreno, recuo,
# autodebuff, multigolpe, poder variavel) ficam para as fatias seguintes.
FATIA1_CATS = {'0', '4', '6'}
FATIA1_ALVO = {'9', '10', '11'}
FATIA1_MIN_ESPECIES = 2
FATIA1_NEGAR = re.compile(r"Lowers the user|Can only|Only works|Fails|Removes|Ends |Forces|twice|double|If the user|Hits any|"
                          r"Raises the user|Deals both|terrain|Ignores|Cannot be disrupted|based on|Fusion|Frees", re.I)
# golpes que o texto nao denuncia: poder variavel (HP), so apos protecao, deixa com 1 PS
FATIA1_RECUSA = ['eruption', 'water-spout', 'feint', 'false-swipe', 'hidden-power', 'stored-power', 'power-trip']

# Fase 10.E fatia 2: golpes com RECUO (o atacante perde % do dano que causou). Ao fim da fatia 1; o % vem do PokeAPI
# (move_meta.drain negativo); Wave Crash esta sem o dado no CSV e leva 33 (valor oficial).
RECUO = {'take-down': 25, 'double-edge': 33, 'submission': 25, 'volt-tackle': 33, 'flare-blitz': 33,
         'brave-bird': 33, 'wood-hammer': 33, 'head-smash': 50, 'wild-charge': 25, 'wave-crash': 33}

# Fase 10.E fatia 3: MULTIGOLPE. (min, max) de acertos do PokeAPI; cada acerto faz o dano do golpe (poder por acerto).
# Fora: Triple Kick/Axel (poder cresce por acerto), Beat Up, Population Bomb e os de efeito extra (Scale Shot, ...).
MULTI = {'double-slap': (2, 5), 'comet-punch': (2, 5), 'double-kick': (2, 2), 'fury-attack': (2, 5), 'twineedle': (2, 2),
         'pin-missile': (2, 5), 'spike-cannon': (2, 5), 'barrage': (2, 5), 'fury-swipes': (2, 5), 'bonemerang': (2, 2),
         'bone-rush': (2, 5), 'arm-thrust': (2, 5), 'bullet-seed': (2, 5), 'icicle-spear': (2, 5), 'rock-blast': (2, 5),
         'double-hit': (2, 2), 'dual-chop': (2, 2), 'tail-slap': (2, 5), 'gear-grind': (2, 2), 'water-shuriken': (2, 5),
         'dual-wingbeat': (2, 2)}

# Fase 10.E fatia 4: o ATACANTE muda seus atributos DEPOIS de causar dano (100%, sem chance). stat: 0 Atq 1 Def 2 AtqEsp
# 3 DefEsp 4 Vel (st[] do motor); estagio -2..+2. Fora: os de chance (Steel Wing...), Fell Stinger (so se derruba) e os
# de dois turnos (Skull Bash). Close Combat e Superpower ja estao no catalogo antigo sem o custo: nao se mexe.
SELF = {'overheat': {2: -2}, 'leaf-storm': {2: -2}, 'hammer-arm': {4: -1}, 'ice-hammer': {4: -1},
        'power-up-punch': {0: 1}, 'rapid-spin': {4: 1}}

# Fase 10.E fatia 5: DRENO (o atacante cura 50% do dano causado; PokeAPI drain = 50). Dream Eater fica fora (so age em alvo
# dormindo). Giga Drain/Mega Drain/Absorb ja estao no catalogo antigo como dano puro e nao se mexe.
DRENO = {'leech-life': 50, 'horn-leech': 50, 'drain-punch': 50, 'parabolic-charge': 50}

# Apoio FIXO: grupo -> (quantos escolher, golpes da lista)
APOIO = [
    ('cura-propria', 2, ['recover', 'roost', 'slack-off', 'soft-boiled', 'milk-drink',
                         'morning-sun', 'synthesis', 'moonlight', 'shore-up']),
    ('cura-aliado', 2, ['heal-pulse', 'life-dew', 'aromatherapy', 'heal-bell']),
    ('subir-proprio', 3, ['swords-dance', 'calm-mind', 'agility', 'nasty-plot', 'dragon-dance',
                          'bulk-up', 'amnesia', 'shell-smash', 'quiver-dance',
                          'belly-drum', 'cosmic-power', 'hone-claws', 'work-up', 'coil', 'growth']),
    ('baixar-rival', 3, ['tail-whip', 'string-shot', 'screech', 'charm',
                         'sand-attack', 'cotton-spore', 'scary-face', 'metal-sound', 'kinesis',
                         'smokescreen', 'flash', 'sweet-scent']),
    ('clima', 3, ['rain-dance', 'sunny-day', 'hail', 'snowscape']),
    ('proteger', 2, ['protect', 'detect', 'kings-shield', 'spiky-shield', 'baneful-bunker', 'obstruct']),
    ('provocar-ajuda', 2, ['taunt', 'helping-hand', 'encore', 'follow-me']),
    ('prioridade', 2, ['fake-out', 'quick-attack', 'extreme-speed', 'aqua-jet', 'bullet-punch',
                       'ice-shard', 'mach-punch', 'sucker-punch']),
]
# Status por ailment (meta_ailment_id): 1 paralisia, 2 sono, 4 queimadura, 5 veneno (1 ou 2 de cada)
# Golpes que o dono pediu fixos (revisao da lista): entram sempre
FORCAR = ['swords-dance', 'fake-out', 'coaching', 'heal-pulse', 'follow-me', 'reflect', 'tailwind', 'trick-room']  # 7.3: cada EFF_ de suporte tem um golpe
AILMENT = {'1': 'paralisia', '2': 'sono', '4': 'queimadura', '5': 'veneno'}
AILMENT_LISTA = ['thunder-wave', 'glare', 'stun-spore', 'spore', 'sleep-powder', 'hypnosis',
                 'sing', 'grass-whistle', 'lovely-kiss', 'will-o-wisp', 'toxic', 'poison-powder',
                 'poison-gas', 'toxic-thread']

TIPO_PT = {
    'normal': 'Normal', 'fighting': 'Lutador', 'flying': 'Voador', 'poison': 'Veneno',
    'ground': 'Terra', 'rock': 'Pedra', 'bug': 'Inseto', 'ghost': 'Fantasma', 'steel': 'Aço',
    'fire': 'Fogo', 'water': 'Água', 'grass': 'Planta', 'electric': 'Elétrico',
    'psychic': 'Psíquico', 'ice': 'Gelo', 'dragon': 'Dragão', 'dark': 'Sombrio', 'fairy': 'Fada',
}

# Fase 10.I (docs/battle/FASE10-I-EFEITOS.md): expansao 312 -> 920 (todos os golpes id < 10000).
# Indices 0..311 permanecem 100% identicos; indices 312..919 entram ordenados por id do PokeAPI.
F10I_RECOIL = {'head-charge': 25, 'light-of-ruin': 50, 'chloroblast': 50}
F10I_DRAIN = {'dream-eater': 50, 'oblivion-wing': 75, 'bouncy-bubble': 100, 'bitter-blade': 50, 'matcha-gotcha': 50}
F10I_RECHARGE = {'meteor-assault', 'eternabeam'}
F10I_HITS_EX = {'twin-beam': (2, 2), 'triple-dive': (3, 3), 'population-bomb': (1, 10)}
F10I_SELF_DMG = {
    'psycho-boost': {2: -2}, 'draco-meteor': {2: -2}, 'fleur-cannon': {2: -2},
    'v-create': {1: -1, 3: -1, 4: -1}, 'clanging-scales': {1: -1},
    'armor-cannon': {1: -1, 3: -1}, 'headlong-rush': {1: -1, 3: -1},
    'make-it-rain': {2: -1}, 'spin-out': {4: -2}, 'torch-song': {2: 1},
    'aqua-step': {4: 1}, 'trailblaze': {4: 1}, 'aura-wheel': {4: 1},
    'esper-wing': {4: 1}, 'psyshield-bash': {1: 1}, 'mystical-power': {2: 1},
    'hyperspace-fury': {1: -1}, 'scale-shot': {1: -1, 4: 1},
}

# Tags de efeito especial para I.2b (BMV_*), I.2c (BMT_*) e I.2d (I2D_*)
F10I_BMV_TAG = {
    'guillotine': 'BMV_OHKO', 'horn-drill': 'BMV_OHKO', 'fissure': 'BMV_OHKO', 'sheer-cold': 'BMV_OHKO',
    'seismic-toss': 'BMV_FIXED_LEVEL', 'night-shade': 'BMV_FIXED_LEVEL',
    'sonic-boom': 'BMV_FIXED_20', 'dragon-rage': 'BMV_FIXED_40', 'psywave': 'BMV_PSYWAVE',
    'super-fang': 'BMV_HALF_HP', 'natures-madness': 'BMV_HALF_HP', 'ruination': 'BMV_HALF_HP',
    'guardian-of-alola': 'BMV_THREE_QUARTER_HP', 'endeavor': 'BMV_ENDEAVOR', 'final-gambit': 'BMV_FINAL_GAMBIT',
    'flail': 'BMV_FLAIL', 'reversal': 'BMV_FLAIL',
    'eruption': 'BMV_ERUPTION', 'water-spout': 'BMV_ERUPTION', 'dragon-energy': 'BMV_ERUPTION',
    'wring-out': 'BMV_CRUSH_GRIP', 'crush-grip': 'BMV_CRUSH_GRIP', 'hard-press': 'BMV_CRUSH_GRIP',
    'low-kick': 'BMV_WEIGHT_TARGET', 'grass-knot': 'BMV_WEIGHT_TARGET',
    'heavy-slam': 'BMV_WEIGHT_RATIO', 'heat-crash': 'BMV_WEIGHT_RATIO',
    'gyro-ball': 'BMV_GYRO_BALL', 'electro-ball': 'BMV_ELECTRO_BALL',
    'counter': 'BMV_COUNTER', 'mirror-coat': 'BMV_MIRROR_COAT', 'metal-burst': 'BMV_METAL_BURST',
    'comeuppance': 'BMV_METAL_BURST',
    'false-swipe': 'BMV_FALSE_SWIPE', 'hold-back': 'BMV_FALSE_SWIPE',
    'psyshock': 'BMV_PSYSHOCK', 'psystrike': 'BMV_PSYSHOCK', 'secret-sword': 'BMV_PSYSHOCK',
    'body-press': 'BMV_BODY_PRESS',
    'facade': 'BMV_FACADE', 'hex': 'BMV_HEX', 'infernal-parade': 'BMV_HEX',
    'venoshock': 'BMV_VENOSHOCK', 'barb-barrage': 'BMV_VENOSHOCK',
    'brine': 'BMV_BRINE', 'smelling-salts': 'BMV_SMELLING_SALTS',
    'wake-up-slap': 'BMV_WAKE_UP_SLAP', 'dream-eater': 'BMV_DREAM_EATER', 'snore': 'BMV_SNORE',
    'stored-power': 'BMV_STORED_POWER', 'power-trip': 'BMV_STORED_POWER', 'punishment': 'BMV_PUNISHMENT',
    'chip-away': 'BMV_IGNORE_DEF_STAGE', 'sacred-sword': 'BMV_IGNORE_DEF_STAGE', 'darkest-lariat': 'BMV_IGNORE_DEF_STAGE',
    'weather-ball': 'BMV_WEATHER_BALL', 'terrain-pulse': 'BMV_TERRAIN_PULSE',
    'rising-voltage': 'BMV_RISING_VOLTAGE', 'expanding-force': 'BMV_EXPANDING_FORCE',
    'psyblade': 'BMV_PSYBLADE', 'hydro-steam': 'BMV_HYDRO_STEAM', 'steel-roller': 'BMV_TERRAIN_PULSE',
    'acrobatics': 'BMV_ACROBATICS',
    'jump-kick': 'BMV_JUMP_KICK', 'high-jump-kick': 'BMV_JUMP_KICK', 'axe-kick': 'BMV_JUMP_KICK',
    'mind-blown': 'BMV_MIND_BLOWN', 'steel-beam': 'BMV_MIND_BLOWN',
    'revenge': 'BMV_REVENGE', 'avalanche': 'BMV_REVENGE',
    'fishious-rend': 'BMV_FISHIOUS_REND', 'bolt-beak': 'BMV_FISHIOUS_REND',
    'future-sight': 'BMV_FUTURE_SIGHT', 'doom-desire': 'BMV_FUTURE_SIGHT',
    'feint': 'BMV_FEINT', 'hyperspace-hole': 'BMV_HYPERSPACE', 'hyperspace-fury': 'BMV_HYPERSPACE',
    'return': 'BMV_RETURN', 'frustration': 'BMV_FRUSTRATION', 'hidden-power': 'BMV_HIDDEN_POWER',
    'magnitude': 'BMV_MAGNITUDE', 'present': 'BMV_PRESENT', 'natural-gift': 'BMV_NATURAL_GIFT',
    'fling': 'BMV_FLING', 'poltergeist': 'BMV_POLTERGEIST',
    'last-respects': 'BMV_LAST_RESPECTS', 'rage-fist': 'BMV_RAGE_FIST',
}

F10I_BMT_TAG = {
    'self-destruct': 'BMT_AUTOKO', 'explosion': 'BMT_AUTOKO', 'misty-explosion': 'BMT_AUTOKO_MISTY',
    'razor-wind': 'BMT_CHARGE_BASIC', 'sky-attack': 'BMT_CHARGE_BASIC',
    'freeze-shock': 'BMT_CHARGE_BASIC', 'ice-burn': 'BMT_CHARGE_BASIC',
    'fly': 'BMT_CHARGE_FLY', 'bounce': 'BMT_CHARGE_FLY', 'sky-drop': 'BMT_CHARGE_FLY',
    'dig': 'BMT_CHARGE_DIG', 'dive': 'BMT_CHARGE_DIVE',
    'phantom-force': 'BMT_CHARGE_SHADOW', 'shadow-force': 'BMT_CHARGE_SHADOW',
    'solar-beam': 'BMT_CHARGE_SOLAR', 'solar-blade': 'BMT_CHARGE_SOLAR',
    'skull-bash': 'BMT_CHARGE_SKULL_BASH', 'meteor-beam': 'BMT_CHARGE_METEOR',
    'electro-shot': 'BMT_CHARGE_ELECTRO', 'geomancy': 'BMT_CHARGE_GEOMANCY',
    'triple-kick': 'BMT_TRIPLE_KICK', 'triple-axel': 'BMT_TRIPLE_AXEL',
    'surging-strikes': 'BMT_SURGING_STRIKES', 'population-bomb': 'BMT_POPULATION_BOMB',
    'thrash': 'BMT_THRASH', 'petal-dance': 'BMT_THRASH', 'outrage': 'BMT_THRASH', 'raging-fury': 'BMT_THRASH',
    'rollout': 'BMT_ROLLOUT', 'ice-ball': 'BMT_ROLLOUT', 'fury-cutter': 'BMT_FURY_CUTTER',
    'echoed-voice': 'BMT_ECHOED_VOICE', 'bide': 'BMT_BIDE', 'uproar': 'BMT_UPROAR',
    'beat-up': 'BMT_BEAT_UP', 'triple-dive': 'BMT_TRIPLE_DIVE',
}

F10I_I2D_GROUPS = {
    'I2D_HAZARD': {'spikes', 'toxic-spikes', 'stealth-rock', 'sticky-web', 'stone-axe', 'ceaseless-edge', 'g-max-stonesurge'},
    'I2D_PROTECT': {'protect', 'detect', 'endure', 'quick-guard', 'wide-guard', 'spiky-shield', 'kings-shield',
                    'crafty-shield', 'mat-block', 'baneful-bunker', 'obstruct', 'silk-trap', 'burning-bulwark', 'max-guard'},
    'I2D_SUBSTITUTE': {'substitute', 'shed-tail'},
    'I2D_LEECH_SEED': {'leech-seed', 'sappy-seed'},
    'I2D_WISH_HEAL': {'wish', 'healing-wish', 'lunar-dance', 'rest', 'pain-split', 'revival-blessing', 'jungle-healing',
                      'lunar-blessing', 'life-dew', 'purify', 'strength-sap'},
    'I2D_CONTROL': {'encore', 'disable', 'torment', 'imprison', 'taunt', 'heal-block', 'embargo', 'throat-chop', 'yawn'},
    'I2D_STAGE_RESET': {'haze', 'clear-smog', 'topsy-turvy', 'heart-swap', 'psych-up', 'belly-drum', 'shell-smash',
                        'spectral-thief', 'power-swap', 'guard-swap', 'speed-swap', 'power-shift'},
    'I2D_KO_LINK': {'perish-song', 'destiny-bond', 'nightmare', 'curse', 'memento', 'grudge', 'spite'},
    'I2D_CONFUSE': {'confuse-ray', 'supersonic', 'sweet-kiss', 'teeter-dance', 'swagger', 'flatter', 'chatter', 'dynamic-punch'},
    'I2D_ITEM_SCREEN': {'knock-off', 'trick', 'switcheroo', 'thief', 'covet', 'light-screen', 'aurora-veil',
                        'safeguard', 'mist', 'reflect', 'brick-break', 'psychic-fangs', 'raging-bull', 'defog'},
    'I2D_SWITCH_3V3': {'roar', 'whirlwind', 'dragon-tail', 'circle-throw', 'baton-pass', 'parting-shot', 'u-turn',
                       'volt-switch', 'flip-turn', 'chilly-reception', 'ally-switch', 'teleport', 'court-change',
                       'spotlight', 'after-you', 'quash', 'instruct', 'aromatic-mist', 'decorate', 'floral-healing',
                       'pollen-puff', 'follow-me', 'rage-powder', 'helping-hand', 'coaching'},
}


def f10i_classify(slug, bucket, cat):
    if slug in F10I_BMV_TAG:
        return 'I.2b', F10I_BMV_TAG[slug]
    if bucket == 'var_fixed_damage':
        return 'I.2b', 'BMV_VAR_OTHER'
    if slug in F10I_BMT_TAG:
        return 'I.2c', F10I_BMT_TAG[slug]
    if bucket == 'self_ko':
        return ('I.2c', 'BMT_AUTOKO') if cat != 'status' else ('I.2d', 'I2D_KO_LINK')
    if bucket == 'two_turn':
        return 'I.2c', 'BMT_CHARGE_BASIC'
    if bucket == 'trap':
        return ('I.2c', 'BMT_TRAP') if cat != 'status' else ('I.2d', 'I2D_TRAP_STATUS')
    if bucket == 'multi_special' and slug not in ('dragon-darts', 'scale-shot'):
        return 'I.2c', 'BMT_MULTI_SPECIAL'
    for tag, slugs in F10I_I2D_GROUPS.items():
        if slug in slugs:
            return 'I.2d', tag
    if bucket in ('hazard', 'protect', 'substitute', 'leech_seed', 'control_status', 'other_status'):
        return 'I.2d', 'I2D_' + bucket.upper()
    if bucket == 'immediate_support':
        return 'I.2a', 'I2A_SUPPORT'
    if bucket == 'immediate_self_stage':
        return 'I.2a', 'I2A_SELF_STAGE'
    if bucket == 'immediate_special_flag':
        return 'I.2a', 'I2A_SPECIAL_FLAG'
    return 'I.2a', 'I2A_DAMAGE'


def load(nome):
    with open(os.path.join(DATA, nome), encoding='utf-8', newline='') as f:
        return list(csv.DictReader(f))


def num(v):
    return None if v in ('', None) else int(v)


def faixa(poder):
    # fraco <=50, medio 51-80, forte >=81 (regra fechada)
    if poder <= 50:
        return 'fraco'
    if poder <= 80:
        return 'medio'
    return 'forte'


def chave(item):
    # maior score primeiro, desempate por id
    return (-item['score'], item['id'])


def main():
    moves = {int(r['id']): r for r in load('moves.csv')}
    by_ident = {r['identifier']: int(r['id']) for r in moves.values()}
    meta = {int(r['move_id']): r for r in load('move_meta.csv')}
    efeitos = {}
    for r in load('move_effect_prose.csv'):
        if r['local_language_id'] == LANG_EN:
            efeitos[int(r['move_effect_id'])] = r['short_effect']
    nomes = defaultdict(dict)
    for r in load('move_names.csv'):
        if r['local_language_id'] in (LANG_EN, LANG_PT):
            nomes[int(r['move_id'])][r['local_language_id']] = r['name']
    tipos = {int(r['id']): r['identifier'] for r in load('types.csv')}

    # Pontuacao: especies distintas (<=1025) que aprendem o golpe por nivel (metodo 1)
    aprendem = defaultdict(set)
    for r in load('pokemon_moves.csv'):
        pid = int(r['pokemon_id'])
        if pid <= MAX_ESPECIE and r['pokemon_move_method_id'] == '1':
            aprendem[int(r['move_id'])].add(pid)

    # Filtro 1: candidatos de dano
    pool = {}  # id -> dict
    motivos_fora = defaultdict(int)
    for mid, mv in sorted(moves.items()):
        cat = CATEGORIA.get(mv['damage_class_id'])
        if cat is None or int(mv['generation_id']) > 9:
            continue
        if cat == 'status':
            continue  # status so entra pela lista fixa, abaixo
        p = num(mv['power'])
        if p is None or p <= 0:
            motivos_fora['sem poder numerico (fixo/OHKO/variavel)'] += 1
            continue
        if mv['target_id'] not in ALVO_DANO:
            motivos_fora['alvo multiplo ou aleatorio'] += 1
            continue
        mt = meta.get(mid, {})
        if mt.get('min_hits', '') not in ('', '1'):
            motivos_fora['acerto multiplo'] += 1
            continue
        if mt.get('meta_category_id', '') == '9':
            motivos_fora['OHKO'] += 1
            continue
        if EXCLUIR_EFEITO.search(efeitos.get(int(mv['effect_id'] or 0), '')):
            motivos_fora['dois turnos/recarga/recuo/desmaio/prisao'] += 1
            continue
        pool[mid] = {'id': mid, 'cat': cat, 'power': p, 'type_id': int(mv['type_id'])}

    # Status: so os golpes da lista fixa (apoio)
    grupo_de = {}  # id -> grupo de apoio
    for grupo, _, idents in APOIO:
        for ident in idents:
            mid = by_ident.get(ident)
            if mid is None:
                raise SystemExit('golpe fixo nao encontrado: %s' % ident)
            grupo_de[mid] = grupo
            if moves[mid]['damage_class_id'] == '1':
                pool[mid] = {'id': mid, 'cat': 'status', 'power': None,
                             'type_id': int(moves[mid]['type_id'])}
    for ident in AILMENT_LISTA:
        mid = by_ident.get(ident)
        if mid is None or moves[mid]['damage_class_id'] != '1':
            raise SystemExit('golpe de ailment nao e status: %s' % ident)
        pool[mid] = {'id': mid, 'cat': 'status', 'power': None,
                     'type_id': int(moves[mid]['type_id'])}

    for ident in FORCAR:
        mid = by_ident[ident]
        if mid not in pool:
            mv = moves[mid]
            pool[mid] = {'id': mid, 'cat': CATEGORIA[mv['damage_class_id']], 'power': num(mv['power']),
                         'type_id': int(mv['type_id'])}

    for mid, c in pool.items():
        c['score'] = len(aprendem.get(mid, ()))
        c['ident'] = moves[mid]['identifier']

    dano = [c for c in pool.values() if c['cat'] in ('physical', 'special')]
    escolhidos = {}  # id -> motivo

    def pegar(c, reason):
        if c['id'] in escolhidos:
            return False
        escolhidos[c['id']] = reason
        return True

    # 3. Cobertura por tipo de dano: melhor de cada (categoria, faixa)
    sem_cobertura = {}
    for tid in sorted(tipos):
        if tid > TIPOS_DANO_MAX:
            continue
        do_tipo = [c for c in dano if c['type_id'] == tid]
        escolhidos_tipo = []
        for cat in ('physical', 'special'):
            for banda in ('fraco', 'medio', 'forte'):
                celula = sorted([c for c in do_tipo if c['cat'] == cat and faixa(c['power']) == banda],
                                key=chave)
                if celula and pegar(celula[0], 'tipo-faixa'):
                    escolhidos_tipo.append(celula[0])
        if len(escolhidos_tipo) < 4:
            resto = sorted([c for c in do_tipo if c['id'] not in escolhidos], key=chave)
            for c in resto[:4 - len(escolhidos_tipo)]:
                pegar(c, 'tipo-faixa')
                escolhidos_tipo.append(c)
            sem_cobertura[tipos[tid]] = len(escolhidos_tipo)

    for ident in FORCAR:
        pegar(pool[by_ident[ident]], 'apoio:fixo')

    # 4. Apoio fixo por grupo (1 a 3 por grupo; ailments: 1 ou 2 por tipo)
    for grupo, quantos, idents in APOIO:
        cand = sorted([c for c in pool.values() if grupo_de.get(c['id']) == grupo
                       and c['id'] not in escolhidos], key=chave)
        for c in cand[:quantos]:
            pegar(c, 'apoio:' + grupo)
    for ail, nome in AILMENT.items():
        cand = sorted([c for c in pool.values() if c['cat'] == 'status'
                       and c['ident'] in AILMENT_LISTA and c['id'] not in escolhidos
                       and str(meta.get(c['id'], {}).get('meta_ailment_id', '')) == ail], key=chave)
        for c in cand[:2]:
            pegar(c, 'apoio:status-' + nome)

    # 5. Complemento ate o total alvo (so golpes de dano que passam no filtro 1)
    faltam = TOTAL_ALVO - len(escolhidos)
    resto = sorted([c for c in dano if c['id'] not in escolhidos], key=chave)
    for c in resto[:max(faltam, 0)]:
        pegar(c, 'complemento')

    # Ficaram de fora com score alto (15 maiores nao escolhidos)
    fora = sorted([c for c in pool.values() if c['id'] not in escolhidos], key=chave)[:15]

    def linha(c, reason):
        mid = c['id']
        mv = moves[mid]
        mt = meta.get(mid, {})
        return {
            'id': mid,
            'identifier': mv['identifier'],
            'name_en': nomes[mid].get(LANG_EN, mv['identifier']),
            'name_pt': nomes[mid].get(LANG_PT, nomes[mid].get(LANG_EN, mv['identifier'])),
            'type': tipos[int(mv['type_id'])],
            'category': c['cat'],
            'power': num(mv['power']),
            'accuracy': num(mv['accuracy']),
            'pp': num(mv['pp']),
            'priority': int(mv['priority']),
            'target_id': int(mv['target_id']),
            'effect_id': num(mv['effect_id']),
            'meta_category_id': num(mt.get('meta_category_id', '')),
            'meta_ailment_id': num(mt.get('meta_ailment_id', '')),
            'drain': int(mt.get('drain') or 0),
            'healing': int(mt.get('healing') or 0),
            'score': c['score'],
            'reason': reason,
        }

    saida = [linha(pool[mid], escolhidos[mid]) for mid in sorted(escolhidos)]
    saida.sort(key=lambda x: x['id'])
    # 8.12: golpes com recarga, ao FIM (indices 150.. estaveis), fora da selecao automatica
    recarga_linhas = []
    for ident in RECARGA:
        mid = by_ident.get(ident)
        if mid is None:
            raise SystemExit('golpe de recarga nao encontrado: %s' % ident)
        mv = moves[mid]
        if (mid in escolhidos or int(mv['generation_id']) > 9 or CATEGORIA.get(mv['damage_class_id']) in (None, 'status')
                or num(mv['power']) is None or mv['target_id'] not in ALVO_DANO
                or not RECARGA_EFEITO.search(efeitos.get(int(mv['effect_id'] or 0), ''))):
            raise SystemExit('golpe de recarga invalido: %s' % ident)
        c = {'id': mid, 'cat': CATEGORIA[mv['damage_class_id']], 'power': num(mv['power']),
             'type_id': int(mv['type_id']), 'score': len(aprendem.get(mid, ())), 'ident': ident}
        x = linha(c, 'recarga')
        x['recharge'] = True
        recarga_linhas.append(x)
    saida.extend(recarga_linhas)
    # 8.13: golpes de apoio de terreno, ao FIM (indices 158..161), preservando todos os indices anteriores
    terreno_linhas = []
    for ident in TERRENO:
        mid = by_ident.get(ident)
        if mid is None:
            raise SystemExit('golpe de terreno nao encontrado: %s' % ident)
        mv = moves[mid]
        if mid in escolhidos or int(mv['generation_id']) > 9 or CATEGORIA.get(mv['damage_class_id']) != 'status':
            raise SystemExit('golpe de terreno invalido: %s' % ident)
        c = {'id': mid, 'cat': 'status', 'power': None,
             'type_id': int(mv['type_id']), 'score': len(aprendem.get(mid, ())), 'ident': ident}
        terreno_linhas.append(linha(c, 'apoio:terreno'))
    saida.extend(terreno_linhas)
    # 10.E fatia 1: ao FIM (depois dos terrenos); ordem por id do PokeAPI (estavel)
    base_ids = {x['id'] for x in saida}
    fatia1_linhas = []
    for mid in sorted(moves):
        mv = moves[mid]
        if mid in base_ids or int(mv['generation_id']) > 9:
            continue
        cat = CATEGORIA.get(mv['damage_class_id'])
        mt = meta.get(mid, {})
        if cat not in ('physical', 'special') or mv['identifier'] in FATIA1_RECUSA:
            continue
        p = num(mv['power'])
        if not p or p <= 0 or mv['target_id'] not in FATIA1_ALVO or int(mv['priority']) < 0:
            continue
        if mt.get('min_hits', '') not in ('', '1') or mt.get('meta_category_id', '') not in FATIA1_CATS:
            continue
        if int(mt.get('drain') or 0) != 0 or len(aprendem.get(mid, ())) < FATIA1_MIN_ESPECIES:
            continue
        txt = efeitos.get(int(mv['effect_id'] or 0), '')
        if EXCLUIR_EFEITO.search(txt) or FATIA1_NEGAR.search(txt):
            continue
        c = {'id': mid, 'cat': cat, 'power': p, 'type_id': int(mv['type_id']),
             'score': len(aprendem.get(mid, ())), 'ident': mv['identifier']}
        fatia1_linhas.append(linha(c, 'fatia1'))
    saida.extend(fatia1_linhas)
    # 10.E fatia 2: recuo, depois da fatia 1 (ordem da lista RECUO: estavel)
    fatia2_linhas = []
    usados = {x['id'] for x in saida}
    for ident, pct in RECUO.items():
        mid = by_ident[ident]
        mv = moves[mid]
        mt = meta.get(mid, {})
        drain = int(mt.get('drain') or 0)
        if mid in usados or CATEGORIA.get(mv['damage_class_id']) not in ('physical', 'special') or not num(mv['power'])                 or (drain and drain != -pct) or len(aprendem.get(mid, ())) < FATIA1_MIN_ESPECIES:
            raise SystemExit('golpe de recuo invalido: %s' % ident)
        c = {'id': mid, 'cat': CATEGORIA[mv['damage_class_id']], 'power': num(mv['power']), 'type_id': int(mv['type_id']),
             'score': len(aprendem.get(mid, ())), 'ident': ident}
        x = linha(c, 'fatia2-recuo')
        x['recoil'] = pct
        fatia2_linhas.append(x)
    saida.extend(fatia2_linhas)
    # 10.E fatia 3: multigolpe, depois do recuo
    fatia3_linhas = []
    usados = {x['id'] for x in saida}
    for ident, (mn, mx) in MULTI.items():
        mid = by_ident[ident]
        mv = moves[mid]
        mt = meta.get(mid, {})
        if mid in usados or CATEGORIA.get(mv['damage_class_id']) not in ('physical', 'special') or not num(mv['power']) \
                or (int(mt.get('min_hits') or 0), int(mt.get('max_hits') or 0)) != (mn, mx) \
                or len(aprendem.get(mid, ())) < FATIA1_MIN_ESPECIES:
            raise SystemExit('golpe multigolpe invalido: %s' % ident)
        c = {'id': mid, 'cat': CATEGORIA[mv['damage_class_id']], 'power': num(mv['power']), 'type_id': int(mv['type_id']),
             'score': len(aprendem.get(mid, ())), 'ident': ident}
        x = linha(c, 'fatia3-multigolpe')
        x['hits'] = [mn, mx]
        fatia3_linhas.append(x)
    saida.extend(fatia3_linhas)
    # 10.E fatia 4: autoajuste de atributo, depois do multigolpe
    fatia4_linhas = []
    usados = {x['id'] for x in saida}
    for ident, ch in SELF.items():
        mid = by_ident[ident]
        mv = moves[mid]
        if mid in usados or CATEGORIA.get(mv['damage_class_id']) not in ('physical', 'special') or not num(mv['power'])                 or len(aprendem.get(mid, ())) < FATIA1_MIN_ESPECIES:
            raise SystemExit('golpe de autoajuste invalido: %s' % ident)
        c = {'id': mid, 'cat': CATEGORIA[mv['damage_class_id']], 'power': num(mv['power']), 'type_id': int(mv['type_id']),
             'score': len(aprendem.get(mid, ())), 'ident': ident}
        x = linha(c, 'fatia4-autoajuste')
        x['self'] = {str(k): v for k, v in ch.items()}
        fatia4_linhas.append(x)
    saida.extend(fatia4_linhas)
    # 10.E fatia 5: dreno, depois do autoajuste
    fatia5_linhas = []
    usados = {x['id'] for x in saida}
    for ident, pct in DRENO.items():
        mid = by_ident[ident]
        mv = moves[mid]
        mt = meta.get(mid, {})
        if mid in usados or CATEGORIA.get(mv['damage_class_id']) not in ('physical', 'special') or not num(mv['power']) \
                or int(mt.get('drain') or 0) != pct or len(aprendem.get(mid, ())) < FATIA1_MIN_ESPECIES:
            raise SystemExit('golpe de dreno invalido: %s' % ident)
        c = {'id': mid, 'cat': CATEGORIA[mv['damage_class_id']], 'power': num(mv['power']), 'type_id': int(mv['type_id']),
             'score': len(aprendem.get(mid, ())), 'ident': ident}
        x = linha(c, 'fatia5-dreno')
        x['drain_fx'] = pct
        fatia5_linhas.append(x)
    saida.extend(fatia5_linhas)
    # 10.I: expandir 312 -> 920 (todos os golpes id < 10000 em moves.csv), preservando 0..311 100% identicos.
    with open(PT_JSON, encoding='utf-8') as f:
        pt_names = json.load(f)
    with open(EFF_MAP_JSON, encoding='utf-8') as f:
        eff_map = {m['id']: m for m in json.load(f)}
    usados = {x['id'] for x in saida}
    f10i_linhas = []
    for mid in sorted(m for m in moves if m < 10000 and m not in usados):
        mv = moves[mid]
        ident = mv['identifier']
        cat = CATEGORIA.get(mv['damage_class_id'])
        if cat is None or int(mv['type_id']) > TIPOS_DANO_MAX:
            raise SystemExit('golpe F10-I invalido: %s' % ident)
        pt = pt_names.get(ident, '').strip()
        if not pt:
            raise SystemExit('falta nome PT-BR para: %s' % ident)
        em = eff_map[mid]
        bucket = em['bucket']
        slc, eff_tag = f10i_classify(ident, bucket, cat)
        mt = meta.get(mid, {})
        c = {'id': mid, 'cat': cat, 'power': num(mv['power']), 'type_id': int(mv['type_id']),
             'score': len(aprendem.get(mid, ())), 'ident': ident}
        x = linha(c, 'f10i:' + bucket)
        x['name_pt'] = pt
        x['bucket'] = bucket
        x['slice'] = slc
        x['effect_tag'] = eff_tag
        if ident in F10I_RECHARGE or num(mv['effect_id']) == 81:
            x['recharge'] = True
        if ident in F10I_RECOIL:
            x['recoil'] = F10I_RECOIL[ident]
        elif int(mt.get('drain') or 0) < 0:
            x['recoil'] = -int(mt['drain'])
        if ident in F10I_DRAIN:
            x['drain_fx'] = F10I_DRAIN[ident]
        elif int(mt.get('drain') or 0) > 0:
            x['drain_fx'] = int(mt['drain'])
        if ident in F10I_HITS_EX:
            x['hits'] = list(F10I_HITS_EX[ident])
        elif mt.get('min_hits', '') not in ('', None) and mt.get('max_hits', '') not in ('', None):
            x['hits'] = [int(mt['min_hits']), int(mt['max_hits'])]
        if ident in F10I_SELF_DMG:
            ch = {str(k): v for k, v in F10I_SELF_DMG[ident].items()}
            x['self'] = ch
            x['self_stage'] = ch
        elif bucket == 'immediate_self_stage' and em.get('stat_changes'):
            ch = {str(sc['stat_id'] - 2): sc['change'] for sc in em['stat_changes'] if 2 <= sc['stat_id'] <= 6}
            if ch:
                x['self_stage'] = ch
        f10i_linhas.append(x)
    saida.extend(f10i_linhas)
    fora_linhas = [linha(c, 'nao-escolhido') for c in fora]

    with open(OUT_JSON, 'w', encoding='utf-8', newline='\n') as f:
        f.write(json.dumps(saida, indent=2, ensure_ascii=False) + '\n')

    if '--md' in sys.argv:
        escrever_md(saida, fora_linhas, tipos, sem_cobertura, motivos_fora, recarga_linhas, terreno_linhas)
    # Resumo ASCII (o console do Windows pode ser cp1252)
    print('total:', len(saida))
    por_cat = defaultdict(int)
    por_tipo = defaultdict(int)
    for x in saida:
        por_cat[x['category']] += 1
        por_tipo[x['type']] += 1
    print('por categoria:', dict(sorted(por_cat.items())))
    print('por tipo:', ', '.join('%s=%d' % (t, por_tipo[t]) for t in tipos.values()
                                 if t in por_tipo))
    print('tipos com menos de 4 golpes de dano:', sem_cobertura or 'nenhum')
    print('candidatos de dano que passam no filtro:', len(dano))
    print('excluidos no filtro 1:', dict(motivos_fora))
    print('golpes de recarga (fim da lista):', ', '.join(x['identifier'] for x in recarga_linhas))
    print('golpes da fatia 1 (10.E):', len(fatia1_linhas), 'fatia 2 (recuo):', len(fatia2_linhas), 'fatia 3 (multigolpe):', len(fatia3_linhas), 'fatia 4 (autoajuste):', len(fatia4_linhas), 'fatia 5 (dreno):', len(fatia5_linhas))
    print('golpes de terreno (fim da lista):', ', '.join(x['identifier'] for x in terreno_linhas))
    marcas = ['flamethrower', 'thunderbolt', 'ice-beam', 'earthquake', 'protect', 'swords-dance']
    for ident in marcas:
        mid = by_ident[ident]
        x = [s for s in saida if s['id'] == mid]
        print('%-14s %s' % (ident, ('SIM, motivo=' + x[0]['reason']) if x else 'NAO'))


def escrever_md(saida, fora, tipos, sem_cobertura, motivos_fora, recarga, terreno):
    L = []
    L.append('# Golpes escolhidos para a batalha (curadoria automatica)')
    L.append('')
    L.append('Gerado por `tools/curate_moves.py` a partir do CSV do PokeAPI. '
             'Lista para revisao humana: o criterio e automatico, o dono decide o que muda.')
    L.append('')
    L.append('Regra: golpes de dano com poder numerico, alvo unico, sem acerto multiplo, '
             'sem OHKO e sem dois turnos/recarga/recuo/desmaio/prisao (os golpes fortes com recarga e os '
             'terrenos de campo entram a parte, ver o fim da lista); pontuacao = '
             'especies (<=1025) que aprendem o golpe por nivel. Cobertura por tipo '
             '(melhor de cada categoria x faixa de poder fraco/medio/forte), apoio fixo '
             'por grupo, complemento ate o total.')
    L.append('')
    L.append('Total: **%d golpes**' % len(saida))
    L.append('')
    cab = '| id | nome (en) | tipo | categoria | poder | precisao | score | motivo |'
    sep = '|---|---|---|---|---|---|---|---|'

    def tab(rows):
        out = [cab, sep]
        for x in rows:
            out.append('| %d | %s | %s | %s | %s | %s | %d | %s |' % (
                x['id'], x['name_en'], x['type'], x['category'],
                '-' if x['power'] is None else x['power'],
                '-' if x['accuracy'] is None else x['accuracy'],
                x['score'], x['reason']))
        return out

    L.append('## Por tipo (dano)')
    L.append('')
    for tid in sorted(tipos):
        if tid > TIPOS_DANO_MAX:
            continue
        ident = tipos[tid]
        rows = [x for x in saida if x['type'] == ident and x['category'] in ('physical', 'special')
                and x['reason'] != 'recarga']
        L.append('### %s (%s)' % (TIPO_PT.get(ident, ident), ident))
        L.append('')
        L.extend(tab(rows) if rows else ['_nenhum golpe_'])
        L.append('')

    base_n = len(saida) - len(recarga) - len(terreno)
    L.append('## Golpes fortes com recarga (8.12, D8)')
    L.append('')
    L.append('Entram **depois** dos %d golpes acima (indices %d a %d de `BMOVES`: os indices antigos, o save e '
             '`gyms_plans.h` nao mudam). Dano alto (poder do PokeAPI: 150, Prismatic Laser 160) e o Pokemon '
             'perde a acao do turno seguinte. Aprendem por nivel (PokeAPI) ou, os tres dos iniciais, '
             'por `tools/gen_moves.py`. Detalhe e regra da IA: `docs/battle/RECARGA-8-12.md`.' % (
                 base_n, base_n, base_n + len(recarga) - 1))
    L.append('')
    L.extend(tab(recarga))
    L.append('')

    L.append('## Terrenos de campo (8.13, D9)')
    L.append('')
    L.append('Entram **no fim** de `BMOVES` (indices %d a %d, depois de recarga: nenhum indice anterior muda). '
             'Golpes de apoio fixo de campo por 5 turnos, coexistindo com o clima. '
             'Detalhe e regra da IA: `docs/battle/TERRENOS-8-13.md`.' % (
                 base_n + len(recarga), len(saida) - 1))
    L.append('')
    L.extend(tab(terreno))
    L.append('')

    L.append('## Apoio (status e utilitarios fixos)')
    L.append('')
    apoio = [x for x in saida if (x['reason'].startswith('apoio:') or x['category'] == 'status') and x['reason'] != 'recarga']
    L.extend(tab(apoio))
    L.append('')

    L.append('## Ficaram de fora com score alto (15 maiores nao escolhidos)')
    L.append('')
    L.extend(tab(fora))
    L.append('')

    L.append('## Pendencias e decisoes')
    L.append('')
    if sem_cobertura:
        L.append('- Tipos com menos de 4 golpes de dano disponiveis (preenchidos com o que existe): '
                 + ', '.join('%s (%d)' % (k, v) for k, v in sem_cobertura.items()) + '.')
    else:
        L.append('- Todos os tipos de dano tem pelo menos 4 golpes.')
    L.append('- Nomes em portugues: `move_names.csv` nao traz pt-br para golpes; `name_pt` usa o nome em ingles.')
    L.append('- Alvo: conta `target_id` 9 (all-other-pokemon, ex.: Earthquake, Surf) como alvo unico em 1x1.')
    L.append('- Paralisia, sono, queimadura e veneno tem apoio; congelamento nao tem golpe de status na lista.')
    L.append('- Excluidos no filtro: ' + ', '.join('%s=%d' % kv for kv in sorted(motivos_fora.items())) + '.')
    L.append('')

    with open(OUT_MD, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(L) + '\n')


if __name__ == '__main__':
    main()
