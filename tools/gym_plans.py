#!/usr/bin/env python3
"""Fase 7.12a: reglas que montan el equipo rival de cada lider (4 golpes, pasiva, objeto que
lleva y baya de cada Pokemon). Las usa tools/gen_gyms.py.

Todo es determinista (ni azar ni orden de diccionarios): el mismo gyms_data.json da siempre el
mismo equipo. Los datos de la lucha (tipos, estadisticas, golpes que aprende cada especie, tabla
de tipos, pasivas permitidas) salen de los .h que ya genera el proyecto, asi no hay una segunda
copia que se pueda quedar vieja:

    battle_data.h   (tools/gen_battle.py)   tipos, base, pasiva, mascara de habilidades, TYPE_CHART
    battle_moves.h  (tools/gen_moves.py)    BMOVES, nombres, BLEARN

Las reglas, en una frase cada una (la regla manda; ver `monta_miembro`):

  papel   atacante / pared / apoyo, de las estadisticas base de la especie (`papel_de`).
  golpes  1 el mejor golpe con STAB (del tipo del tema si la especie lo tiene); 2 el STAB del otro
          tipo si lo aprende, si no un golpe de COBERTURA del tipo que mas pega a los que resisten
          el primero; 3 y 4 segun el papel: apoyo = golpe de estado del tema; pared = Recuperar o
          el de estado; atacante = golpe de prioridad (si es fragil), Danza de la Espada o el
          siguiente de dano. Los golpes de estado van siempre al final. Solo golpes que la
          especie aprende (BLEARN) hasta un nivel de referencia de la dificultad del lider.
  objeto  atacante: Faixa Focal si es fragil, Placa del tipo (Fuego/Agua/Planta/Electrico) si su
          golpe 1 es de ese tipo, si no Faixa de Poder; pared: Sobras si tiene mucho HP, si no el
          Colete de su defensa mas floja; apoyo: Faixa Focal si es fragil, si no Sobras.
  baya    la de resistencia al tipo (Fuego/Agua/Planta) al que mas flojea (x2 o mas); si no
          flojea a ninguno: pared = Baya de Cura, apoyo = Baya Antiestado, atacante = ninguna.
  pasiva  la primera de la lista del papel que la especie permite (la de la especie = 0).

Fase 7.13 (alto mando y campeones, `monta_liga`): las mismas reglas con una capa de personalidad, sin azar:
  firma   un golpe fijo por Pokemon: atacante = su mejor golpe del tema (o de su tipo); pared y apoyo = el golpe de
          estado del tema (el primero de THEME_STATUS que aprende); si no hay, su mejor golpe de dano. Ni el mismo
          golpe ni el mismo efecto de estado en dos Pokemon del mismo entrenador. Va en el equipo (siempre entre sus 4).
  objeto  como arriba, mirando la firma (Placa del tipo de la firma). El campeon lleva el mas fuerte del catalogo para
          el papel, medido en la simulacion (la pared de mucho HP rinde mas con Sobras que con Colete).
  baya    como arriba, y un atacante sin baya de resistencia lleva Baya de Cura si es el as del equipo (mayor suma de
          stats base) o del campeon (todos sus atacantes): ajuste de equilibrio de la Copa (docs/battle/ELITE-7-13.md).
  pasiva  por papel y por firma: fragil = Potencia antes que Moxie; apoyo con firma de clima = Invocador; sin Robustez
          si lleva Faixa Focal (el motor la gasta antes).
  orden   el 3o del equipo queda atras (recibe la mitad del dano fisico): apoyo > fragil > pared > atacante; a igual
          clase, el de menor Defensa base; el resto mantiene el orden original (el mas fuerte, el ultimo del frente).
  plan    una frase: arquetipo (ofensiva / muralha / controle / equilibrada), quien abre con que, y quien queda atras.
"""
import os
import re

# --- constantes del motor (sport.h, battle_data.h: las comprueba test/test_rivals.cpp) ---
TYPES = ['normal', 'fire', 'water', 'grass', 'electric', 'ice', 'fighting', 'poison', 'ground',
         'flying', 'psychic', 'bug', 'rock', 'ghost', 'dragon', 'dark', 'steel', 'fairy']
TYPES_PT = ['Normal', 'Fogo', 'Água', 'Planta', 'Elétrico', 'Gelo', 'Lutador', 'Veneno', 'Terra',
            'Voador', 'Psíquico', 'Inseto', 'Pedra', 'Fantasma', 'Dragão', 'Sombrio', 'Aço', 'Fada']
TY_FIRE, TY_WATER, TY_GRASS, TY_ELECTRIC = 1, 2, 3, 4
NO_TYPE = 31

HELD_NONE, HELD_POWER, HELD_SASH, HELD_LEFTOVERS, HELD_PLATE_FIRE, HELD_PLATE_WATER, \
    HELD_PLATE_GRASS, HELD_PLATE_ELECTRIC, HELD_GUARD_PHYS, HELD_GUARD_SPEC = range(10)
HELD_COUNT = 10
HELD_PT = ['', 'Faixa de Poder', 'Faixa Focal', 'Sobras', 'Placa de Fogo', 'Placa de Água',
           'Placa de Planta', 'Placa Elétrica', 'Colete Sólido', 'Colete Especial']
PLATE_OF_TYPE = {TY_FIRE: HELD_PLATE_FIRE, TY_WATER: HELD_PLATE_WATER, TY_GRASS: HELD_PLATE_GRASS,
                 TY_ELECTRIC: HELD_PLATE_ELECTRIC}

KIT_BERRY_HEAL, KIT_BERRY_CURE, KIT_BERRY_RESIST_FIRE, KIT_BERRY_RESIST_WATER, \
    KIT_BERRY_RESIST_GRASS = 1, 2, 8, 16, 32
KIT_BERRIES_IN_BATTLE = 1 | 2 | 8 | 16 | 32
BERRY_OF_TYPE = {TY_FIRE: KIT_BERRY_RESIST_FIRE, TY_WATER: KIT_BERRY_RESIST_WATER,
                 TY_GRASS: KIT_BERRY_RESIST_GRASS}
BERRY_PT = {0: '', KIT_BERRY_HEAL: 'Baga de Cura', KIT_BERRY_CURE: 'Baga Antiestado',
            KIT_BERRY_RESIST_FIRE: 'Baga de Fogo', KIT_BERRY_RESIST_WATER: 'Baga de Água',
            KIT_BERRY_RESIST_GRASS: 'Baga de Planta'}

# efectos (EFF_* de battle_data.h)
E_HELPING_HAND, E_COACHING, E_HEAL_PULSE, E_LIFE_DEW, E_REDIRECT, E_BARRIER, E_TAILWIND, \
    E_TRICK_ROOM, E_FAKE_OUT, E_INTIMIDATE, E_STURDY, E_MOXIE = range(12)
E_PROTECT, E_RAIN, E_SUN, E_SNOW, E_SHARPEN, E_RECOVER, E_TAUNT, E_CHARM = range(12, 20)
E_WEATHER_ABILITY, E_POWER, E_REGEN, E_ARMOR = 20, 21, 22, 23
E_POISON, E_BURN, E_PARALYZE, E_SLEEP, E_FREEZE, E_CONTACT = 24, 25, 26, 27, 28, 29
E_NONE = 255
SUPPORT_IDS = set(range(0, 10)) | set(range(12, 20)) | set(range(24, 29))  # battleIsSupportId
PASSIVE_IDS = [9, 10, 11, 20, 21, 22, 23, 29]  # battleIsPassiveId; bit k de la mascara = PASSIVE_IDS[k]

LEARNED_MAX = 40            # battle_moveset.h
STD = 255                   # BATTLE_MOVE_STD
ROLES = ('atacante', 'parede', 'apoyo')
ROLES_PT = {'atacante': 'atacante', 'parede': 'parede', 'apoyo': 'suporte'}

# golpe de estado del tema: efectos por orden de preferencia, segun el tipo del lider
THEME_STATUS = {
    'normal': [E_CHARM, E_PARALYZE, E_SHARPEN], 'fire': [E_BURN, E_SUN, E_SHARPEN],
    'water': [E_RAIN, E_LIFE_DEW, E_SLEEP], 'grass': [E_SLEEP, E_POISON, E_PARALYZE],
    'electric': [E_PARALYZE, E_TAILWIND], 'ice': [E_SNOW, E_CHARM, E_FREEZE],
    'fighting': [E_COACHING, E_SHARPEN], 'poison': [E_POISON, E_SLEEP],
    'ground': [E_BARRIER, E_PARALYZE], 'flying': [E_TAILWIND, E_BARRIER],
    'psychic': [E_SLEEP, E_BARRIER, E_TRICK_ROOM], 'bug': [E_SLEEP, E_POISON, E_PARALYZE],
    'rock': [E_BARRIER, E_COACHING, E_SHARPEN], 'ghost': [E_BURN, E_SLEEP, E_POISON],
    'dragon': [E_PARALYZE, E_SHARPEN, E_TAILWIND], 'dark': [E_TAUNT, E_SLEEP, E_CHARM],
    'steel': [E_BARRIER, E_SHARPEN, E_COACHING], 'fairy': [E_CHARM, E_HEAL_PULSE, E_SLEEP],
}
STATUS_ANY = [E_PARALYZE, E_SLEEP, E_BURN, E_POISON, E_BARRIER, E_SHARPEN, E_TAUNT, E_CHARM, E_COACHING]
# pasivas por papel (efecto), por orden de preferencia
PASSIVE_PREF = {
    'atacante': [E_MOXIE, E_POWER, E_INTIMIDATE, E_CONTACT],
    'parede': [E_ARMOR, E_REGEN, E_STURDY, E_INTIMIDATE],
    'apoyo': [E_INTIMIDATE, E_REGEN, E_WEATHER_ABILITY, E_CONTACT],
}


class Datos:
    """Los datos de la lucha, leidos de battle_data.h y battle_moves.h."""

    def __init__(self, root):
        bd = open(os.path.join(root, 'battle_data.h'), encoding='utf-8').read()
        bm = open(os.path.join(root, 'battle_moves.h'), encoding='utf-8').read()
        self.moves = [tuple(map(int, m)) for m in re.findall(
            r'^  \{ (\d+), (\d+), (\d+), (\d+), (\d+), (-?\d+), (\d+), (\d+) \},', bm, re.M)]
        # type, cat, power, acc, pp, prio, eff, fl (fl 1 = golpe con recarga, 8.12)
        self.n_moves = int(re.search(r'#define BMOVE_COUNT (\d+)', bm).group(1))
        self.n_species = int(re.search(r'#define BMOVE_SPECIES (\d+)', bm).group(1))
        assert len(self.moves) == self.n_moves
        blk = lambda name, txt: re.search(name + r'.*?= \{(.*?)\};', txt, re.S).group(1)
        bm_en = open(os.path.join(root, 'test', 'battle_moves_en.h'), encoding='utf-8').read()
        self.name_en = re.findall(r'"([^"]*)"', blk(r'BMOVE_NAME_EN\[BMOVE_COUNT\]', bm_en))
        self.name_pt = re.findall(r'"([^"]*)"', blk(r'BMOVE_NAME_PT\[BMOVE_COUNT\]', bm))
        assert len(self.name_en) == len(self.name_pt) == self.n_moves
        self.start = list(map(int, re.findall(r'\d+', blk(r'BLEARN_START\[BMOVE_SPECIES \+ 1\]', bm))))
        self.learn = [(int(a), int(b)) for a, b in re.findall(r'\{(\d+),(\d+)\}', blk(r'BLEARN\[\d+\]', bm))]
        assert len(self.start) == self.n_species + 1 and self.start[-1] == len(self.learn)
        tbl = re.search(r'BATTLE_TBL\[BATTLE_COUNT \+ 1\] = \{(.*?)\n\};', bd, re.S).group(1)
        self.species = [tuple(map(int, r)) for r in re.findall(
            r'\{ \{ (\d+), (\d+), (\d+), (\d+), (\d+), (\d+) \}, (\d+), (\d+) \}', tbl)]
        assert len(self.species) == self.n_species + 1
        self.chart = [list(map(int, re.findall(r'\d', ln))) for ln in
                      re.search(r'TYPE_CHART\[18\]\[18\] = \{(.*?)\n\};', bd, re.S).group(1).split('\n') if '{' in ln]
        assert len(self.chart) == 18 and all(len(r) == 18 for r in self.chart)
        self.skill = list(map(int, re.findall(r'^\s*(\d+),  // \d+$', re.search(
            r'BATTLE_SKILL_MASK\[BATTLE_COUNT \+ 1\][^{]*\{(.*?)\};', bd, re.S).group(1), re.M)))
        assert len(self.skill) == self.n_species + 1
        # nombres de especie (solo para los textos del plan): dex.h, en mayusculas, sin acentos
        dx = os.path.join(root, 'dex.h')
        self.dex_name = {}
        if os.path.exists(dx):
            for i, nm in enumerate(re.findall(r'^  \{ "([^"]*)", \d+, \d+, R_\w+', open(dx, encoding='utf-8').read(), re.M), 1):
                self.dex_name[i] = " ".join("-".join(w.capitalize() for w in p.split("-")) for p in nm.split(" "))

    # --- especie ---
    def types(self, dex):
        lo, hi = self.species[dex][6], self.species[dex][7]
        t1, t2 = lo & 31, (lo >> 5) | ((hi & 3) << 3)
        return t1, t2

    def base(self, dex):  # hp, atk, def, spa, spd, spe
        return self.species[dex][:6]

    def passive_default(self, dex):
        code = self.species[dex][7] >> 6
        return E_NONE if code == 3 else 9 + code

    def passives_allowed(self, dex):
        """Efectos de pasiva que la especie permite sin disco de habilidad (mascara de 8 bits)."""
        m = self.skill[dex]
        mask = ((m >> 18) & 0x7F) | (((m >> 30) & 1) << 7)
        out = [PASSIVE_IDS[k] for k in range(8) if mask >> k & 1]
        d = self.passive_default(dex)
        if d != E_NONE and d not in out:
            out.append(d)
        return out

    def learned(self, dex, level):
        """Los golpes que la especie sabe a ese nivel, como battleLearned (battle_moveset.h)."""
        out, seen = [], set()
        for lv, mv in self.learn[self.start[dex - 1]:self.start[dex]]:
            if lv > level:
                break
            if mv >= self.n_moves or mv in seen:
                continue
            seen.add(mv)
            if len(out) == LEARNED_MAX:
                out.pop(0)
            out.append(mv)
        return out

    # --- golpes ---
    def is_damage(self, mv):
        # 8.12: los golpes con recarga (fl = 1) no entran en los planes de los rivales: los equipos de ginasio, alto mando y campeones
        # no cambian (RECARGA-8-12.md); la IA los usa solo en los conjuntos automaticos del jugador/aliados y las Rotas
        return self.moves[mv][1] != 2 and self.moves[mv][2] > 0 and not self.moves[mv][7]

    def is_status(self, mv):  # golpe de estado con efecto que el motor usa (battleIsSupportId)
        return self.moves[mv][1] == 2 and self.moves[mv][6] in SUPPORT_IDS

    def quarters(self, atk_type, dex):
        q = (0, 1, 2, 4)
        t1, t2 = self.types(dex)
        return q[self.chart[atk_type][t1]] * (2 if t2 == NO_TYPE else q[self.chart[atk_type][t2]])


def nombre(d, mv):
    return d.name_pt[mv]


def papel_de(d, dex):
    """atacante / pared / apoyo segun las estadisticas base."""
    hp, atk, df, spa, spd, spe = d.base(dex)
    off = max(atk, spa)
    bulk = (2 * hp + df + spd) / 4.0
    if bulk >= off + 5:
        return 'parede'
    if bulk >= off - 15:
        return 'apoyo'
    return 'atacante'


def fragil(d, dex):
    hp, atk, df, spa, spd, spe = d.base(dex)
    return (2 * hp + df + spd) / 4.0 < 62


def nivel_ref(dificultad):
    """Nivel de referencia al que se miran los golpes que aprende (el real, el del equipo del
    jugador + bonus, cambia en cada lucha: el juego completa con el conjunto automatico lo que
    la especie aun no sabe a ese nivel)."""
    return min(100, 30 + dificultad)


def _score(d, mv, dex, cat_pref):
    t, cat, power, acc, _pp, _prio, _eff, _fl = d.moves[mv]
    t1, t2 = d.types(dex)
    stab = 3 if t in (t1, t2) else 2
    return power * (acc or 100) * stab * (10 if cat == cat_pref else 7)


def _best(d, dex, cands, cat_pref, chosen=(), pred=None):
    """El de mayor puntuacion (empate: el de menor indice) que no este ya elegido."""
    best, bs = None, 0
    for mv in cands:
        if mv in chosen or not d.is_damage(mv) or (pred and not pred(mv)):
            continue
        s = _score(d, mv, dex, cat_pref)
        if s > bs or (s == bs and best is not None and mv < best):
            best, bs = mv, s
    return best


def _status_pick(d, cands, prefs, chosen=()):
    for eff in prefs:
        sel = [mv for mv in cands if mv not in chosen and d.is_status(mv) and d.moves[mv][6] == eff]
        if sel:
            # el que menos falla (acc 0 = no falla); empate: menor indice
            return min(sel, key=lambda mv: (-(d.moves[mv][3] or 101), mv))
    return None


def monta_miembro(d, dex, tema, dificultad):
    """Los datos de un Pokemon rival. tema: tipo del lider ('rock'...) o 'mixed' (campeones).
    Devuelve un dict con moves (indices de BMOVES), passive (efecto o 255), held, kit, role."""
    t1, t2 = d.types(dex)
    hp, atk, df, spa, spd, spe = d.base(dex)
    cat_pref = 0 if atk >= spa else 1
    papel = papel_de(d, dex)
    ref = nivel_ref(dificultad)
    cands = d.learned(dex, ref)
    if not any(d.is_damage(m) for m in cands):
        cands = d.learned(dex, 100)  # nada de dano aun a ese nivel: cualquiera que aprenda
    full = d.learned(dex, 100)
    assert any(d.is_damage(m) for m in full), dex
    tema_t = TYPES.index(tema) if tema in TYPES else None
    # tipo del tema que la especie tiene (si no, su tipo principal)
    atk_type = tema_t if tema_t in (t1, t2) else t1
    other = t2 if (t2 != NO_TYPE and t2 != atk_type) else (t1 if t1 != atk_type else NO_TYPE)

    chosen = []
    m1 = _best(d, dex, cands, cat_pref, pred=lambda mv: d.moves[mv][0] == atk_type)
    if m1 is None:
        m1 = _best(d, dex, cands, cat_pref, pred=lambda mv: d.moves[mv][0] in (t1, t2))
    if m1 is None:
        m1 = _best(d, dex, cands, cat_pref)
    chosen.append(m1)
    # 2: STAB del otro tipo, si no cobertura
    m2 = None
    if other != NO_TYPE and other != d.moves[m1][0]:
        m2 = _best(d, dex, cands, cat_pref, chosen, pred=lambda mv: d.moves[mv][0] == other)
    if m2 is None:
        a_type = d.moves[m1][0]
        resisted = [t for t in range(18) if d.chart[a_type][t] <= 1]

        def cover(mv):
            return sum(d.chart[d.moves[mv][0]][t] == 3 for t in resisted)

        pool = [mv for mv in cands if d.is_damage(mv) and mv not in chosen and d.moves[mv][0] != a_type]
        if pool:
            m2 = max(pool, key=lambda mv: (cover(mv), _score(d, mv, dex, cat_pref), -mv))
    if m2 is not None:
        chosen.append(m2)

    status = _status_pick(d, cands, THEME_STATUS.get(tema, []) if tema in TYPES else
                          THEME_STATUS.get(TYPES[t1], []))
    if status is None:
        status = _status_pick(d, cands, STATUS_ANY)
    recover = _status_pick(d, cands, [E_RECOVER])
    extra = []  # lo que va tras los golpes de dano
    if papel == 'apoyo':
        if status is not None:
            extra.append(status)
    elif papel == 'parede':
        if recover is not None:
            extra.append(recover)
        elif status is not None:
            extra.append(status)
    else:  # atacante: prioridad si es fragil, si no Danza de la Espada
        prio = _best(d, dex, cands, cat_pref, chosen, pred=lambda mv: d.moves[mv][5] > 0) if fragil(d, dex) else None
        if prio is not None:
            chosen.append(prio)
        else:
            sharpen = _status_pick(d, cands, [E_SHARPEN])
            if sharpen is not None:
                extra.append(sharpen)
    # rellenar con dano hasta 4 (dejando los de estado al final)
    while len(chosen) + len(extra) < 4:
        nxt = _best(d, dex, cands, cat_pref, chosen)
        if nxt is None:
            break
        chosen.append(nxt)
    if len(chosen) + len(extra) < 4:  # el hueco que quede: un segundo golpe de estado util
        more = status if (status is not None and status not in extra) else None
        if more is not None:
            extra.append(more)
    moves = (chosen + extra)[:4]
    assert any(d.is_damage(m) for m in moves) and len(set(moves)) == len(moves)

    # objeto
    stab_t = d.moves[m1][0]
    if papel == 'atacante':
        held = HELD_SASH if fragil(d, dex) else (PLATE_OF_TYPE[stab_t] if stab_t in PLATE_OF_TYPE else HELD_POWER)
    elif papel == 'parede':
        held = HELD_LEFTOVERS if hp >= 90 else (HELD_GUARD_PHYS if df <= spd else HELD_GUARD_SPEC)
    else:
        held = HELD_SASH if fragil(d, dex) else HELD_LEFTOVERS

    # baya
    worst, wq = None, 7
    for ty in (TY_FIRE, TY_WATER, TY_GRASS):
        q = d.quarters(ty, dex)
        if q > wq:
            worst, wq = ty, q
    if worst is not None:
        kit = BERRY_OF_TYPE[worst]
    else:
        kit = {'atacante': 0, 'parede': KIT_BERRY_HEAL, 'apoyo': KIT_BERRY_CURE}[papel]

    # pasiva: 255 = ninguna aqui (0 en el juego = la de la especie)
    allowed = d.passives_allowed(dex)
    passive = 0
    for eff in PASSIVE_PREF[papel]:
        if eff in allowed:
            passive = 0 if eff == d.passive_default(dex) else eff + 1  # passiveSel = efecto + 1
            break
    return {'dex': dex, 'role': papel, 'moves': moves, 'passive': passive, 'held': held, 'kit': kit,
            'stab': stab_t, 'status': status in moves if status is not None else False}


def plan_linea(d, tema, miembros):
    """El plan del lider en una linea: el papel, el tipo y el objeto del ultimo (el mas fuerte)."""
    ace = miembros[-1]
    t1, _ = d.types(ace['dex'])
    ty = TYPES.index(tema) if tema in TYPES else t1
    s = f"{ROLES_PT[ace['role']]} de {TYPES_PT[ty]} com {HELD_PT[ace['held']]}"
    if ace['kit']:
        s += f" e {BERRY_PT[ace['kit']]}"
    return s



# ---------------------------------------------------------------- alto mando y campeones (7.13)

CLASE_ATRAS = {'apoyo': 4, 'fragil': 3, 'parede': 2, 'atacante': 1}
ARQUETIPO_PT = {'ofensiva': 'Ofensiva', 'muralha': 'Muralha', 'controle': 'De controle', 'equilibrada': 'Equilibrada'}
WEATHER_EFFECTS = (E_RAIN, E_SUN, E_SNOW)


# Completa os learnsets curtos da Liga com pares de espécie e golpe do catálogo.
LEAGUE_MOVE_NAMES = {
    51: ('Mud-Slap',), 59: ('Fire Fang', 'Bite'), 76: ('Rock Tomb',),
    78: ('Flame Charge',), 87: ('Water Gun',), 91: ('Ice Shard',),
    107: ('Detect',), 124: ('Confusion', 'Ice Shard'), 143: ('Tackle', 'Protect'),
    364: ('Water Gun',), 365: ('Water Gun',), 392: ('Flame Charge',), 538: ('Protect',),
    832: ('Protect', 'Rollout'), 840: ('Protect',), 845: ('Water Pulse',), 864: ('Water Pulse',),
}


def movimentos_curados(d):
    return {dex: tuple(d.name_en.index(name) for name in names) for dex, names in LEAGUE_MOVE_NAMES.items()}


def clase_atras(d, dex, papel):
    """Cuanto sirve un Pokemon para quedar atras (recibe la mitad del dano fisico): apoyo > fragil > pared > atacante."""
    if papel == 'apoyo':
        return 'apoyo'
    return 'fragil' if fragil(d, dex) else papel


def ordena_liga(d, equipo):
    """Reordena un equipo de la liga: el 3o (queda atras) es el que mas sirve para eso; los otros dos mantienen el orden
    original. A igual clase, el de menor Defensa base (el atras solo recibe la mitad del dano fisico); a igual todo, el
    de menor indice original. Determinista."""
    puntos = []
    for i, dex in enumerate(equipo):
        papel = papel_de(d, dex)
        puntos.append((-CLASE_ATRAS[clase_atras(d, dex, papel)], d.base(dex)[2], i))
    atras = min(range(3), key=lambda i: puntos[i])
    return [equipo[i] for i in range(3) if i != atras] + [equipo[atras]]


def _firma(d, dex, tema, papel, cands, cat_pref, usadas, efectos_usados):
    t1, t2 = d.types(dex)
    tema_t = TYPES.index(tema) if tema in TYPES else None
    atk_type = tema_t if tema_t in (t1, t2) else t1
    if papel != 'atacante':
        prefs = THEME_STATUS.get(tema if tema in TYPES else TYPES[t1], []) + STATUS_ANY
        for eff in prefs:
            if eff in efectos_usados:
                continue
            sel = [mv for mv in cands if mv not in usadas and d.is_status(mv) and d.moves[mv][6] == eff]
            if sel:
                return min(sel, key=lambda mv: (-(d.moves[mv][3] or 101), mv))
    for pred in (lambda mv: d.moves[mv][0] == atk_type, lambda mv: d.moves[mv][0] in (t1, t2), None):
        mv = _best(d, dex, cands, cat_pref, usadas, pred=pred)
        if mv is not None:
            return mv
    return None


def _pasiva_liga(d, dex, papel, held, firma):
    prefs = {
        'atacante': [E_POWER, E_MOXIE, E_INTIMIDATE, E_CONTACT] if fragil(d, dex) else
                    [E_MOXIE, E_POWER, E_INTIMIDATE, E_CONTACT],
        'parede': [E_ARMOR, E_REGEN, E_STURDY, E_INTIMIDATE],
        'apoyo': [E_INTIMIDATE, E_REGEN, E_WEATHER_ABILITY, E_CONTACT],
    }[papel]
    if d.moves[firma][6] in WEATHER_EFFECTS and papel != 'atacante':
        prefs = [E_WEATHER_ABILITY] + prefs
    if held == HELD_SASH:  # la Faixa Focal no se gasta si ya aguanta Robustez: la pasiva no puede ser esa
        prefs = [e for e in prefs if e != E_STURDY]
    allowed = d.passives_allowed(dex)
    for eff in prefs:
        if eff in allowed:
            return 0 if eff == d.passive_default(dex) else eff + 1
    return 0


def personaliza(d, base, dex, tema, dificultad, campeon, usadas, efectos_usados, as_, curados):
    """La capa de la 7.13 sobre un miembro de monta_miembro: firma, objeto, pasiva."""
    papel = base['role']
    hp, atk, df, spa, spd, _ = d.base(dex)
    cat_pref = 0 if atk >= spa else 1
    cands = d.learned(dex, nivel_ref(dificultad))
    if not any(d.is_damage(m) for m in cands):
        cands = d.learned(dex, 100)
    firma = _firma(d, dex, tema, papel, cands, cat_pref, usadas, efectos_usados)
    if firma is None:
        firma = _firma(d, dex, tema, papel, d.learned(dex, 100), cat_pref, usadas, efectos_usados)
    assert firma is not None, (dex, usadas)
    moves = [firma] + [m for m in base['moves'] if m != firma]
    moves = moves[:4]
    if not any(d.is_damage(m) for m in moves):
        moves[-1] = next(m for m in base['moves'] if d.is_damage(m))
    aprendidos = [mv for mv in d.learned(dex, 100) if d.is_damage(mv) or d.is_status(mv)]
    moves = list(dict.fromkeys(moves + aprendidos + list(curados)))[:4]
    dano = [m for m in moves if d.is_damage(m)]
    estado = [m for m in moves if not d.is_damage(m)]
    if firma in dano:
        dano.remove(firma)
        dano.insert(0, firma)
    moves = dano + estado
    assert len(moves) == len(set(moves)) == 4 and any(d.is_damage(m) for m in moves) and firma in moves, dex

    # objeto
    stab_t = d.moves[firma][0] if d.is_damage(firma) else d.moves[moves[0]][0]
    if papel == 'atacante':
        held = HELD_SASH if fragil(d, dex) else (PLATE_OF_TYPE[stab_t] if stab_t in PLATE_OF_TYPE else HELD_POWER)
    elif papel == 'parede':
        guard = HELD_GUARD_PHYS if df <= spd else HELD_GUARD_SPEC
        held = guard if hp < 90 else HELD_LEFTOVERS
    else:
        held = HELD_SASH if fragil(d, dex) else HELD_LEFTOVERS
    # baya: la de resistencia de monta_miembro; un atacante sin ella lleva Baya de Cura si es el as del equipo (el de
    # mayor suma de stats base) o si es del campeon (7.13; docs/battle/ELITE-7-13.md, tabla de intentos)
    kit = base['kit']
    if not kit and papel == 'atacante' and (campeon or as_):
        kit = KIT_BERRY_HEAL
    out = dict(base)
    out['kit'] = kit
    out.update({'moves': moves, 'held': held, 'signature': firma, 'fragile': fragil(d, dex),
                'passive': _pasiva_liga(d, dex, papel, held, firma), 'stab': stab_t,
                'status': any(not d.is_damage(m) for m in moves)})
    return out


def as_del_equipo(d, equipo):
    """El as de un equipo: la mayor suma de estadisticas base; a igual suma, el que sale antes en el equipo."""
    return max(equipo, key=lambda x: (sum(d.base(x)), -equipo.index(x)))


# ---- fases de los 9 campeones (Fase 8.14, D10; docs/battle/CAMPEOES-8-14.md) ----
# El "campeon" de un equipo rival es su AS (as_del_equipo). Cuando su vida baja del 50 % por primera vez entra en la fase 2
# (battle.h: battlePhaseCheck): cada campeon gana lo que dice su entrada. Solo se reutilizan efectos que ya existen:
#   stage  etapas que gana (Atq, Def, AtqEsp, DefEsp, Vel; tope +2 como todas las etapas)
#   heal   % de la vida maxima que recupera (una vez)
#   from/to  el golpe (nombre en ingles de BMOVES) que cambia y por el que cambia; from = None: el de dano mas flojo
#   wx / terrain  el clima (BW_*: 1 lluvia, 2 sol, 3 nieve) / el terreno (BT_*: 1 electrico, 2 relvado, 3 niebla, 4 psiquico)
#   texto en i18n.cpp (S_PHASE_*): la frase de cada campeon
CAMPEON_FASES = {
    'kanto':  {'stage': (1, 0, 0, 0, 1)},                                     # Blue: Arcanine acelera
    'johto':  {'from': 'Dragon Rush', 'to': 'Dragon Ascent'},                 # Lance: Dragonite deja el golpe de dragon por el del ascenso
    'hoenn':  {'heal': 15, 'stage': (1, 1, 0, 1, 0)},  # Steven
    'sinnoh': {'from': 'Dragon Claw', 'to': 'Earthquake', 'stage': (0, 0, 0, 0, 1)},  # Cynthia: Garchomp cambia a terremoto y corre
    'unova':  {'stage': (0, 0, 1, 1, 1)},                                     # Alder: Volcarona usa Danza de las Mariposas (AtqEsp, DefEsp y Vel)
    'kalos':  {'terrain': 4, 'heal': 20},                                     # Diantha: terreno psiquico y cura
    'alola':  {'stage': (0, 0, 1, 0, 0)},                                     # Kukui: poder Z (ataque especial +1)
    'galar':  {'heal': 30, 'stage': (1, 0, 0, 0, 0)},                         # Leon: Dynamax (cura y ataque)
    'paldea': {'from': 'Night Slash', 'to': 'Foul Play', 'stage': (1, 0, 0, 0, 0)},   # Geeta: Kingambit cambia de estilo
}


def fase_campeon(d, region, equipo):
    """La fase 2 del campeon de `region` como la guarda gyms_plans.h (CHAMPION_PHASES): el puesto del as en `equipo` y los efectos."""
    f = CAMPEON_FASES[region]
    nombre = {n: i + 1 for i, n in enumerate(d.name_en)}  # golpe -> indice de BMOVES + 1 (como Athlete.moves)
    as_dex = as_del_equipo(d, equipo)
    desde = nombre[f['from']] if f.get('from') else 0
    hacia = nombre[f['to']] if f.get('to') else 0
    if hacia:  # un golpe de dano, mejor que el que cambia, de la categoria del mejor ataque del as, sin recarga
        mv = d.moves[hacia - 1]
        assert d.is_damage(hacia - 1), (region, f['to'])
        if desde:
            assert mv[2] > d.moves[desde - 1][2], (region, 'el golpe nuevo no es mas fuerte')
        base = d.base(as_dex)
        assert (mv[1] == 0) == (base[1] >= base[3]), (region, f['to'], 'categoria del golpe y del mejor ataque del as')
    return {'slot': equipo.index(as_dex), 'dex': as_dex, 'from': desde, 'to': hacia, 'heal': f.get('heal', 0),
            'wx': f.get('wx', 0), 'terrain': f.get('terrain', 0), 'stage': list(f.get('stage', (0,) * 5))}


def monta_liga(d, tema, dificultad, equipo, campeon, curados):
    """El equipo de un miembro del alto mando / campeon: el equipo reordenado (el 3o queda atras), sus tres Pokemon con
    la personalidad de la 7.13 y el plan en una frase."""
    equipo = ordena_liga(d, equipo)
    miembros, usadas, efectos = [], set(), set()
    as_dex = as_del_equipo(d, equipo)
    for dex in equipo:
        m = personaliza(d, monta_miembro(d, dex, tema, dificultad), dex, tema, dificultad, campeon,
                        usadas, efectos, dex == as_dex, curados.get(dex, ()))
        usadas.add(m['signature'])
        if not d.is_damage(m['signature']):
            efectos.add(d.moves[m['signature']][6])
        miembros.append(m)
    return equipo, miembros, plan_liga(d, tema, miembros)


def arquetipo(miembros):
    atac = sum(m['role'] == 'atacante' for m in miembros)
    pared = sum(m['role'] == 'parede' for m in miembros)
    if atac >= 2:
        return 'ofensiva'
    if pared >= 2:
        return 'muralha'
    return 'controle' if atac <= 1 and any(m['role'] == 'apoyo' for m in miembros) else 'equilibrada'


def plan_liga(d, tema, miembros):
    """Una frase: arquetipo y tipo, quien abre con que firma y quien queda atras (con su objeto)."""
    n = lambda m: d.dex_name.get(m['dex'], '#%d' % m['dex'])
    a, b, c = miembros
    tipo = TYPES_PT[TYPES.index(tema)] if tema in TYPES else 'vários tipos'
    motivo = {'apoyo': 'prepara o campo', 'fragil': 'frágil, recebe metade do dano físico',
              'parede': 'parede, recebe metade do dano físico',
              'atacante': 'defesa baixa, recebe metade do dano físico'}[clase_atras(d, c['dex'], c['role'])]
    s = (f"{ARQUETIPO_PT[arquetipo(miembros)]} de {tipo}: {n(a)} ({nombre(d, a['signature'])}, {HELD_PT[a['held']]}) e "
         f"{n(b)} ({nombre(d, b['signature'])}, {HELD_PT[b['held']]}) abrem; {n(c)} fica atrás "
         f"({motivo}) com {nombre(d, c['signature'])} e {HELD_PT[c['held']]}")
    if c['kit']:
        s += f" e {BERRY_PT[c['kit']]}"
    return s
