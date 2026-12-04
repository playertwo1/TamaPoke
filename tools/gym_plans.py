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
            r'^  \{ (\d+), (\d+), (\d+), (\d+), (\d+), (-?\d+), (\d+) \},', bm, re.M)]
        # type, cat, power, acc, pp, prio, eff
        self.n_moves = int(re.search(r'#define BMOVE_COUNT (\d+)', bm).group(1))
        self.n_species = int(re.search(r'#define BMOVE_SPECIES (\d+)', bm).group(1))
        assert len(self.moves) == self.n_moves
        blk = lambda name, txt: re.search(name + r'.*?= \{(.*?)\};', txt, re.S).group(1)
        self.name_en = re.findall(r'"([^"]*)"', blk(r'BMOVE_NAME_EN\[BMOVE_COUNT\]', bm))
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
        return self.moves[mv][1] != 2 and self.moves[mv][2] > 0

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
    t, cat, power, acc, _pp, _prio, _eff = d.moves[mv]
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
