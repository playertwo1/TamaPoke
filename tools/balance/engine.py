#!/usr/bin/env python3
"""Port exato em Python do motor de combate 3x3 e regras de XP/progressao do TamaPoke.

Baseado diretamente em battle.h, battle_moveset.h, battle_rival.h, battle_wx.h,
battle_status.h, battle_moves_var.h, collection.h, nature.h, progress.h, xp.h e
battle_menu.h.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Dict, List, Optional, Tuple

from loader import GameData, NO_TYPE


BATTLE_MOVE_STD = 0xFFFF
BATTLE_STD_POWER = 60
BATTLE_NO_SLOT = 15
BATTLE_ONGOING = 2

BATTLE_CRIT_PCT = 8
BATTLE_MISS_PCT = 4
BATTLE_POISON_DIV = 8
BATTLE_BURN_DIV = 16
BATTLE_PARA_SKIP_PCT = 25
BATTLE_THAW_PCT = 25
BATTLE_FREEZE_MAX = 3
BATTLE_SLEEP_LONG_PCT = 35
BATTLE_CONTACT_PCT = 30
BATTLE_WX_MARGIN = 1
BATTLE_COOLDOWN = 4
BATTLE_PROTECT_COOLDOWN = 4
BATTLE_RECOVER_PCT = 50
BATTLE_WX_TURNS = 5
BATTLE_TERRAIN_TURNS = 5
BATTLE_TERRAIN_CRYSTAL_TURNS = 8
BATTLE_RECHARGE_WEAK_PCT = 35
BATTLE_TERRAIN_MAX_TURN = 2
BATTLE_TERRAIN_LOWIMPACT_PCT = 25

# Effects
EFF_HELPING_HAND = 0
EFF_COACHING = 1
EFF_HEAL_PULSE = 2
EFF_LIFE_DEW = 3
EFF_REDIRECT = 4
EFF_BARRIER = 5
EFF_TAILWIND = 6
EFF_TRICK_ROOM = 7
EFF_FAKE_OUT = 8
EFF_INTIMIDATE = 9
EFF_STURDY = 10
EFF_MOXIE = 11
EFF_PROTECT = 12
EFF_RAIN = 13
EFF_SUN = 14
EFF_SNOW = 15
EFF_SHARPEN = 16
EFF_RECOVER = 17
EFF_TAUNT = 18
EFF_CHARM = 19
EFF_WEATHER_ABILITY = 20
EFF_POWER = 21
EFF_REGEN = 22
EFF_ARMOR = 23
EFF_POISON = 24
EFF_BURN = 25
EFF_PARALYZE = 26
EFF_SLEEP = 27
EFF_FREEZE = 28
EFF_CONTACT = 29
EFF_ELECTRIC_TERRAIN = 31
EFF_GRASSY_TERRAIN = 32
EFF_MISTY_TERRAIN = 33
EFF_PSYCHIC_TERRAIN = 34
EFF_NONE = 255

# Status
BS_NONE = 0
BS_POISON = 1
BS_BURN = 2
BS_PARALYSIS = 3
BS_SLEEP = 4
BS_FREEZE = 5

# Weather & Terrain
BW_NONE, BW_RAIN, BW_SUN, BW_SNOW, BW_STORM = 0, 1, 2, 3, 4
BT_NONE, BT_ELECTRIC, BT_GRASSY, BT_MISTY, BT_PSYCHIC = 0, 1, 2, 3, 4

# Held & Kit
HELD_NONE = 0
HELD_POWER = 1
HELD_SASH = 2
HELD_LEFTOVERS = 3
HELD_PLATE_FIRE = 4
HELD_PLATE_WATER = 5
HELD_PLATE_GRASS = 6
HELD_PLATE_ELECTRIC = 7
HELD_GUARD_PHYS = 8
HELD_GUARD_SPEC = 9
HELD_UMBRELLA = 10
HELD_CRYSTAL = 11
HELD_CAPE_RAIN = 12
HELD_CAPE_SUN = 13
HELD_CAPE_SNOW = 14
HELD_CAPE_STORM = 15
HELD_COUNT = 16

KIT_BERRY_HEAL = 1
KIT_BERRY_CURE = 2
KIT_X_ATTACK = 4
KIT_BERRY_RESIST_FIRE = 8
KIT_BERRY_RESIST_WATER = 16
KIT_BERRY_RESIST_GRASS = 32
KIT_BERRIES_IN_BATTLE = 1 | 2 | 8 | 16 | 32

BMF_RECHARGE = 1
BMF_RECOIL_25 = 2
BMF_RECOIL_33 = 4
BMF_RECOIL_50 = 8
BMF_HITS_2 = 16
BMF_HITS_2_5 = 32
BMF_SELF = 64
BMF_DRAIN = 128

EFF_BMV_BASE = 35
EFF_BMT_BASE = 90
EFF_BMC_BASE = 120

# BMV kinds (battle_moves_var.h)
BMV_NONE = 0
BMV_OHKO = 1
BMV_FIXED_LEVEL = 2
BMV_FIXED_20 = 3
BMV_FIXED_40 = 4
BMV_PSYWAVE = 5
BMV_HALF_HP = 6
BMV_THREE_QUARTER_HP = 7
BMV_ENDEAVOR = 8
BMV_FINAL_GAMBIT = 9
BMV_FLAIL = 10
BMV_ERUPTION = 11
BMV_CRUSH_GRIP = 12
BMV_WEIGHT_TARGET = 13
BMV_WEIGHT_RATIO = 14
BMV_GYRO_BALL = 15
BMV_ELECTRO_BALL = 16
BMV_COUNTER = 17
BMV_MIRROR_COAT = 18
BMV_METAL_BURST = 19
BMV_FALSE_SWIPE = 20
BMV_PSYSHOCK = 21
BMV_BODY_PRESS = 22
BMV_FACADE = 23
BMV_HEX = 24
BMV_VENOSHOCK = 25
BMV_BRINE = 26
BMV_SMELLING_SALTS = 27
BMV_WAKE_UP_SLAP = 28
BMV_DREAM_EATER = 29
BMV_SNORE = 30
BMV_STORED_POWER = 31
BMV_PUNISHMENT = 32
BMV_IGNORE_DEF_STAGE = 33
BMV_WEATHER_BALL = 34
BMV_TERRAIN_PULSE = 35
BMV_RISING_VOLTAGE = 36
BMV_EXPANDING_FORCE = 37
BMV_PSYBLADE = 38
BMV_HYDRO_STEAM = 39
BMV_ACROBATICS = 40
BMV_COUNT = 41

# Types
TY_NORMAL, TY_FIRE, TY_WATER, TY_GRASS, TY_ELECTRIC, TY_ICE = 0, 1, 2, 3, 4, 5
TY_FIGHTING, TY_POISON, TY_GROUND, TY_FLYING, TY_PSYCHIC, TY_BUG = 6, 7, 8, 9, 10, 11
TY_ROCK, TY_GHOST, TY_DRAGON, TY_DARK, TY_STEEL, TY_FAIRY = 12, 13, 14, 15, 16, 17

NATURE_STAT_OF_GAME_ORDER = (0, 1, 4, 2, 3)

# XP constants (xp.h)
XPC_FAST, XPC_MEDIUM, XPC_SLOW = 0, 1, 2
XPK_ROUTE, XPK_LEADER, XPK_GYM, XPK_CUP = 0, 1, 2, 3
XP_POOL_PER_LEVEL = 27


def clamp(v: int, lo: int, hi: int) -> int:
    return lo if v < lo else (hi if v > hi else v)


def xorshift32(rng: int) -> int:
    rng &= 0xFFFFFFFF
    rng ^= (rng << 13) & 0xFFFFFFFF
    rng ^= (rng >> 17) & 0xFFFFFFFF
    rng ^= (rng << 5) & 0xFFFFFFFF
    return rng & 0xFFFFFFFF


def nature_mul_pct(nat_real: int, stat: int) -> int:
    if nat_real < 1 or nat_real > 25:
        return 100
    up = (nat_real - 1) // 5
    down = (nat_real - 1) % 5
    if up == down:
        return 100
    if stat == NATURE_STAT_OF_GAME_ORDER[up]:
        return 110
    if stat == NATURE_STAT_OF_GAME_ORDER[down]:
        return 90
    return 100


def col_apply(v: int, tenths: int) -> int:
    if tenths <= 0:
        return v
    add = v * tenths // 1000
    return v + (1 if add < 1 else add)


def xp_curve_of(base_rarity: int) -> int:
    if base_rarity == 1:
        return XPC_FAST
    if base_rarity == 3:
        return XPC_SLOW
    return XPC_MEDIUM


def xp_for_level(curve: int, lv: int) -> int:
    if lv <= 1:
        return 0
    if lv > 100:
        lv = 100
    cube = lv * lv * lv
    if curve == XPC_FAST:
        return cube * 4 // 5
    if curve == XPC_SLOW:
        return cube * 5 // 4
    return cube


def xp_fight_pool(foe_level: int, won: bool, kind: int) -> int:
    n = 100 if foe_level > 100 else foe_level
    pool = XP_POOL_PER_LEVEL * n
    if not won:
        pool = pool // 5
    return pool if kind == XPK_ROUTE else pool * 2


def xp_share(pool: int) -> int:
    return pool // 3


def prog_gym_xp(foe_lv: int, team_avg: int, won: bool, repeat: bool, kind: int) -> int:
    each = xp_share(xp_fight_pool(foe_lv, won, XPK_ROUTE if repeat else kind))
    over = team_avg - foe_lv - 5
    pct = 100 if over <= 0 else (10 if over >= 9 else 100 - 10 * over)
    return each * pct // 100


def prog_slot_level(level: int, slot: int, league: bool) -> int:
    if league or slot >= 2:
        return level
    return clamp(level - (2 - slot), 1, 100)


def prog_gym_train(difficulty: int) -> int:
    return 5 + difficulty // 4


@dataclass
class Athlete:
    dex: int
    gene_atk: int = 100
    gene_def: int = 100
    gene_spe: int = 100
    tr_atk: int = 0
    tr_def: int = 0
    tr_spe: int = 0
    mega: bool = False
    gene_hp: int = 0
    gene_spa: int = 0
    gene_spd: int = 0
    tr_hp: int = 0
    tr_spa: int = 0
    tr_spd: int = 0
    held: int = 0
    kit: int = 0
    nat: int = 0
    support_sel: int = 0
    passive_sel: int = 0
    status_sel: int = 0
    moves: List[int] = field(default_factory=lambda: [0, 0, 0, 0])  # 1-indexed into BMOVES, 0=empty
    col: int = 0


def is_support_id(eff: int) -> bool:
    return (0 <= eff <= 9) or (12 <= eff <= 19) or (24 <= eff <= 28) or (31 <= eff <= 34)


def is_passive_id(eff: int) -> bool:
    return (9 <= eff <= 11) or (20 <= eff <= 23) or eff == 29


def status_of_effect(eff: int) -> int:
    if EFF_POISON <= eff <= EFF_FREEZE:
        return eff - EFF_POISON + BS_POISON
    return BS_NONE


def status_immune(t1: int, t2: int, st: int) -> bool:
    for t in (t1, t2):
        if st == BS_POISON and t in (TY_POISON, TY_STEEL):
            return True
        if st == BS_BURN and t == TY_FIRE:
            return True
        if st == BS_PARALYSIS and t == TY_ELECTRIC:
            return True
        if st == BS_FREEZE and t == TY_ICE:
            return True
    return False


def battle_learned(gd: GameData, dex: int, level: int, allow_all: bool = False) -> List[int]:
    if dex < 1 or dex > gd.dex_count:
        return []
    limit = gd.bmove_count if allow_all else gd.bmove_legacy
    seen = set()
    out: List[int] = []
    for lv, mv in gd.blearn[gd.blearn_start[dex - 1] : gd.blearn_start[dex]]:
        if lv > level:
            break
        if mv >= limit or mv in seen:
            continue
        seen.add(mv)
        if len(out) == 40:
            out.pop(0)
        out.append(mv)
    return out


def is_damage_move(gd: GameData, mv: int) -> bool:
    return 0 <= mv < gd.bmove_count and gd.moves[mv].cat != 2 and gd.moves[mv].power > 0


def is_recharge_move(gd: GameData, mv: int) -> bool:
    return 0 <= mv < gd.bmove_count and (gd.moves[mv].fl & BMF_RECHARGE) != 0


def is_terrain_effect(eff: int) -> bool:
    return EFF_ELECTRIC_TERRAIN <= eff <= EFF_PSYCHIC_TERRAIN


def terrain_of_effect(eff: int) -> int:
    return (BT_ELECTRIC + eff - EFF_ELECTRIC_TERRAIN) if is_terrain_effect(eff) else BT_NONE


def terrain_boost_type(tr: int) -> int:
    if tr == BT_ELECTRIC:
        return TY_ELECTRIC
    if tr == BT_GRASSY:
        return TY_GRASS
    if tr == BT_PSYCHIC:
        return TY_PSYCHIC
    return NO_TYPE


def battle_status_move_of_effect(gd: GameData, eff: int) -> int:
    for m in gd.moves:
        if m.eff == eff:
            return m.idx
    return -1


def battle_auto_moves(gd: GameData, dex: int, level: int, support_sel: int = 0) -> List[int]:
    out = [BATTLE_MOVE_STD] * 4
    learned = battle_learned(gd, dex, level, allow_all=False)
    valid = 1 <= dex <= gd.battle_count
    sp = gd.species[dex] if valid else None
    t1 = sp.type1 if valid else NO_TYPE
    t2 = sp.type2 if valid else NO_TYPE

    support = BATTLE_MOVE_STD
    eff = support_sel - 1
    if is_support_id(eff):
        smv = battle_status_move_of_effect(gd, eff)
        if smv >= 0:
            support = smv
    for mv in reversed(learned):
        if support != BATTLE_MOVE_STD:
            break
        m_eff = gd.moves[mv].eff
        if is_support_id(m_eff) and not is_terrain_effect(m_eff):
            support = mv

    atk_base = sp.base[1] if valid else 100
    spa_base = sp.base[3] if valid else 100
    best_stat = max(atk_base, spa_base)
    scores = [0] * len(learned)
    for i, mv in enumerate(learned):
        if not is_damage_move(gd, mv):
            continue
        m = gd.moves[mv]
        stab = 3 if (m.type_id == t1 or m.type_id == t2) else 2
        s = m.power * stab * (m.acc if m.acc else 100)
        if is_recharge_move(gd, mv):
            use_stat = atk_base if m.cat == 0 else spa_base
            s = s * 2 * (use_stat if use_stat > 0 else 1) // (3 * (best_stat if best_stat > 0 else 1))
        scores[i] = s

    def best_atk(chosen: List[int], skip_type: int = NO_TYPE, allow_recharge: bool = True) -> int:
        best_i = -1
        best_s = 0
        for i, mv in enumerate(learned):
            if not allow_recharge and is_recharge_move(gd, mv):
                continue
            if scores[i] <= best_s or gd.moves[mv].type_id == skip_type or mv in chosen:
                continue
            best_i = i
            best_s = scores[i]
        return best_i

    primary = best_atk(out, NO_TYPE, False)
    if primary >= 0:
        out[0] = learned[primary]
    else:
        weakest = BATTLE_MOVE_STD
        for i in range(gd.bmove_legacy):
            m = gd.moves[i]
            if m.type_id != t1 or not is_damage_move(gd, i) or is_recharge_move(gd, i):
                continue
            if weakest == BATTLE_MOVE_STD or m.power < gd.moves[weakest].power:
                weakest = i
        if weakest == BATTLE_MOVE_STD:
            for i in range(gd.bmove_legacy):
                if is_damage_move(gd, i) and gd.moves[i].name_pt == "Investida":
                    weakest = i
                    break
        out[0] = weakest

    used = 1
    if primary >= 0:
        cov = best_atk(out, gd.moves[out[0]].type_id, False)
        if cov >= 0 and 2 * scores[cov] >= scores[primary]:
            out[used] = learned[cov]
            used += 1

    has_recharge = False
    while used < 4:
        if used == 3 and support != BATTLE_MOVE_STD and support not in out[:used]:
            break
        nxt = best_atk(out, NO_TYPE, not has_recharge)
        if nxt < 0:
            break
        has_recharge |= is_recharge_move(gd, learned[nxt])
        out[used] = learned[nxt]
        used += 1

    if used < 4 and support != BATTLE_MOVE_STD and support not in out[:used]:
        out[used] = support

    if support == BATTLE_MOVE_STD:
        slot = used if used < 4 else 3
        for mv in reversed(learned):
            m_eff = gd.moves[mv].eff
            bt = terrain_boost_type(terrain_of_effect(m_eff)) if is_terrain_effect(m_eff) else NO_TYPE
            if bt == NO_TYPE:
                continue
            same = sum(1 for k in range(slot) if is_damage_move(gd, out[k]) and gd.moves[out[k]].type_id == bt)
            if same >= 2:
                out[slot] = mv
                break
    return out


def encode_moves(idx: List[int]) -> List[int]:
    return [0 if m == BATTLE_MOVE_STD else m + 1 for m in idx]


def apply_moves(gd: GameData, a: Athlete, level: int, saved: Optional[List[int]] = None) -> None:
    if saved is None or not any(saved):
        idx = battle_auto_moves(gd, a.dex, level, a.support_sel)
        a.moves = encode_moves(idx)
        return
    learned = battle_learned(gd, a.dex, level, allow_all=True)
    eff = a.support_sel - 1
    sup = battle_status_move_of_effect(gd, eff) if is_support_id(eff) else -1
    sup = sup if sup >= 0 else BATTLE_MOVE_STD
    out = [BATTLE_MOVE_STD] * 4
    used = 0
    has_dmg = False
    for s_mv in saved:
        if s_mv < 1 or s_mv > gd.bmove_count:
            continue
        mv = s_mv - 1
        if mv != sup and mv not in learned:
            continue
        if mv in out[:used]:
            continue
        out[used] = mv
        used += 1
        has_dmg |= is_damage_move(gd, mv)
    if not has_dmg:
        auto = battle_auto_moves(gd, a.dex, level, a.support_sel)
        out[used if used < 4 else 3] = auto[0]
    a.moves = encode_moves(out)


def rival_apply_plan(gd: GameData, a: Athlete, region: int, is_league: bool, fight_idx: int, slot: int, foe_lv: int) -> None:
    plan_idx = (8 + fight_idx) if is_league else fight_idx
    plan = gd.rival_plans[region][plan_idx][slot]
    if not any(plan.moves) and not plan.passive and not plan.held and not plan.kit:
        apply_moves(gd, a, foe_lv, None)
        return
    lv = clamp(foe_lv, 1, 100)
    learned = battle_learned(gd, a.dex, lv, allow_all=False)
    out = [BATTLE_MOVE_STD] * 4
    used = 0
    has_dmg = False
    for pm in plan.moves:
        if pm < 1 or pm > gd.bmove_count:
            continue
        mv = pm - 1
        if mv in out[:used]:
            continue
        if mv not in learned and not (is_league and (a.dex, mv) in gd.league_curated_moves):
            continue
        out[used] = mv
        used += 1
        has_dmg |= is_damage_move(gd, mv)
    if used < 4 or not has_dmg:
        auto = battle_auto_moves(gd, a.dex, lv, a.support_sel)
        for am in auto:
            if used >= 4:
                break
            if am != BATTLE_MOVE_STD and am not in out[:used] and (is_damage_move(gd, am) or has_dmg):
                out[used] = am
                used += 1
                has_dmg |= is_damage_move(gd, am)
        if not has_dmg:
            if used == 4:
                used -= 1
            out[used] = auto[0]
    a.moves = encode_moves(out)
    a.passive_sel = plan.passive
    a.held = plan.held if plan.held < HELD_COUNT else HELD_NONE
    a.kit = plan.kit & KIT_BERRIES_IN_BATTLE


def battle_stats_of(gd: GameData, a: Athlete, lv: int) -> Tuple[int, List[int]]:
    lv = clamp(lv, 1, 100)
    sp = gd.species[a.dex]
    genes = [a.gene_atk, a.gene_def, a.gene_spa or a.gene_atk, a.gene_spd or a.gene_def, a.gene_spe]
    training = [a.tr_atk, a.tr_def, a.tr_atk + a.tr_spa, a.tr_def + a.tr_spd, a.tr_spe]
    st = [0] * 5
    for stat in range(5):
        base = 2 * sp.base[1 + stat] * clamp(genes[stat], 90, 110) // 100
        trained = (base * lv // 100 + 5) * (200 + clamp(training[stat], 0, 100)) // 200
        trained = trained * nature_mul_pct(a.nat, stat) // 100
        if a.held == HELD_POWER and stat in (0, 2):
            trained = trained * 110 // 100
        if a.mega:
            trained = trained * 115 // 100
        st[stat] = col_apply(trained, a.col)
    gene_hp = a.gene_hp or a.gene_def
    max_hp = col_apply(
        (2 * sp.base[0] * clamp(gene_hp, 90, 110) // 100) * lv // 100 * (200 + clamp(a.tr_hp, 0, 100)) // 200 + lv + 10,
        a.col,
    )
    return max_hp, st


def make_gym_rival(gd: GameData, region: int, gym: int, slot: int, dex: int, difficulty: int, foe_lv: int) -> Athlete:
    a = Athlete(dex=dex)
    g = 100 + min(10, difficulty // 7)
    a.gene_atk = a.gene_def = a.gene_spe = g
    tr = prog_gym_train(difficulty)
    a.tr_atk = a.tr_def = a.tr_spe = tr
    rival_apply_plan(gd, a, region, False, gym, slot, foe_lv)
    return a


def make_cup_rival(gd: GameData, region: int, member: int, slot: int, dex: int, foe_lv: int) -> Athlete:
    a = Athlete(dex=dex, gene_atk=90, gene_def=90, gene_spe=90, tr_atk=0, tr_def=0, tr_spe=0)
    rival_apply_plan(gd, a, region, True, member, slot, foe_lv)
    return a


@dataclass
class BattleMon:
    dex: int = 0
    lv: int = 1
    held: int = 0
    hp: int = 0
    max_hp: int = 0
    st: List[int] = field(default_factory=lambda: [0, 0, 0, 0, 0])
    type1: int = 0
    type2: int = NO_TYPE
    support: int = EFF_NONE
    passive: int = EFF_NONE
    stage: List[int] = field(default_factory=lambda: [0, 0, 0, 0, 0])
    cooldown: int = 0
    coaching: List[int] = field(default_factory=lambda: [0, 0])
    support_pct: int = 100
    help_pct: int = 100
    helped: bool = False
    flinched: bool = False
    protect_t: int = 0
    taunt_t: int = 0
    status: int = BS_NONE
    status_t: int = 0
    item: int = 0
    recharge: int = 0
    move: int = BATTLE_MOVE_STD
    moves: List[int] = field(default_factory=lambda: [BATTLE_MOVE_STD] * 4)
    recharge_move: int = BATTLE_MOVE_STD


@dataclass
class BattleSide:
    mon: List[BattleMon] = field(default_factory=lambda: [BattleMon(), BattleMon(), BattleMon()])
    reflect_t: int = 0
    tailwind_t: int = 0
    follow_idx: int = 0
    follow_t: int = 0


@dataclass
class BattleState:
    side: List[BattleSide] = field(default_factory=lambda: [BattleSide(), BattleSide()])
    turn: int = 0
    trick_room_t: int = 0
    winner: int = BATTLE_ONGOING
    wx: int = BW_NONE
    rng: int = 0x9E3779B9
    wx_base: int = BW_NONE
    wx_t: int = 0
    wx_src: int = 0
    wx_by: int = 0
    terrain: int = BT_NONE
    terrain_t: int = 0
    terrain_src: int = 0
    terrain_by: int = 0
    phase: int = 0
    phase_slot: int = 0
    phase_done: int = 0
    phase_turn: int = 0


def battle_slot(s: BattleState, slot: int) -> BattleMon:
    return s.side[slot // 3].mon[slot % 3]


def battle_is_back(side: BattleSide, slot: int) -> bool:
    return slot == 2 and side.mon[2].hp > 0 and (side.mon[0].hp > 0 or side.mon[1].hp > 0)


def battle_backline_acc(acc: int, def_side: BattleSide, def_slot: int) -> int:
    if acc <= 0 or def_slot != 2:
        return acc
    if def_side.mon[0].hp <= 0 and def_side.mon[1].hp <= 0:
        return acc
    scaled = acc * 60 // 100
    return scaled if scaled else 1


def battle_stage(m: BattleMon, stat: int) -> int:
    st = m.stage[stat]
    if stat < 2:
        st += (1 if m.coaching[0] else 0) + (1 if m.coaching[1] else 0)
    return clamp(st, -2, 2)


def battle_atk_stat(m: BattleMon) -> int:
    return 0 if m.st[0] >= m.st[2] else 2


def battle_bmv_kind(gd: GameData, mv: int) -> int:
    if mv >= gd.bmove_count:
        return BMV_NONE
    eff = gd.moves[mv].eff
    return (eff - EFF_BMV_BASE) if EFF_BMV_BASE < eff < EFF_BMV_BASE + BMV_COUNT else BMV_NONE


def battle_atk_of(gd: GameData, s: Optional[BattleState], a: BattleMon, d: Optional[BattleMon] = None) -> Tuple[int, int, int, bool, bool]:
    """Returns (type_id, power, acc, physical, stab)."""
    if a.move < gd.bmove_count and gd.moves[a.move].cat != 2:
        m = gd.moves[a.move]
        t, p, acc, phys = m.type_id, m.power, m.acc, (m.cat == 0)
        if s is not None and d is not None:
            bmv = battle_bmv_kind(gd, a.move)
            if bmv == BMV_WEATHER_BALL:
                t = {BW_RAIN: TY_WATER, BW_SUN: TY_FIRE, BW_SNOW: TY_ICE, BW_STORM: TY_ELECTRIC}.get(s.wx, TY_NORMAL)
                p = 100 if s.wx != BW_NONE else 50
            elif bmv == BMV_TERRAIN_PULSE:
                t = {BT_ELECTRIC: TY_ELECTRIC, BT_GRASSY: TY_GRASS, BT_MISTY: TY_FAIRY, BT_PSYCHIC: TY_PSYCHIC}.get(s.terrain, TY_NORMAL)
                p = 100 if s.terrain != BT_NONE else 50
            elif bmv == BMV_WEIGHT_TARGET:
                w = gd.weight_hg[d.dex] if 1 <= d.dex <= gd.dex_count else 0
                p = 20 if w < 100 else 40 if w < 250 else 60 if w < 500 else 80 if w < 1000 else 100 if w < 2000 else 120
            elif bmv == BMV_WEIGHT_RATIO:
                wa = gd.weight_hg[a.dex] if 1 <= a.dex <= gd.dex_count else 0
                wd = gd.weight_hg[d.dex] if 1 <= d.dex <= gd.dex_count else 0
                p = 40 if wd == 0 else 120 if wa >= 5 * wd else 100 if wa >= 4 * wd else 80 if wa >= 3 * wd else 60 if wa >= 2 * wd else 40
            elif bmv == BMV_FLAIL:
                r = 48 * a.hp // a.max_hp if a.max_hp else 48
                p = 200 if r <= 1 else 150 if r <= 4 else 100 if r <= 9 else 80 if r <= 16 else 40 if r <= 32 else 20
            elif bmv == BMV_ERUPTION:
                p = max(1, 150 * a.hp // a.max_hp) if a.max_hp and a.hp else 1
            elif bmv == BMV_CRUSH_GRIP:
                p = max(1, 120 * d.hp // d.max_hp) if d.max_hp and d.hp else 1
            elif bmv == BMV_GYRO_BALL:
                p = 150 if a.st[4] == 0 else clamp(25 * d.st[4] // a.st[4], 1, 150)
            elif bmv == BMV_ELECTRO_BALL:
                p = 150 if d.st[4] == 0 or a.st[4] >= 4 * d.st[4] else 120 if a.st[4] >= 3 * d.st[4] else 80 if a.st[4] >= 2 * d.st[4] else 60 if a.st[4] >= d.st[4] else 40
            elif bmv == BMV_FACADE:
                if a.status in (BS_POISON, BS_BURN, BS_PARALYSIS):
                    p *= 2
            elif bmv == BMV_HEX:
                if d.status != BS_NONE:
                    p *= 2
            elif bmv == BMV_VENOSHOCK:
                if d.status == BS_POISON:
                    p *= 2
            elif bmv == BMV_BRINE:
                if d.max_hp and d.hp * 2 <= d.max_hp:
                    p *= 2
            elif bmv == BMV_SMELLING_SALTS:
                if d.status == BS_PARALYSIS:
                    p *= 2
            elif bmv == BMV_WAKE_UP_SLAP:
                if d.status == BS_SLEEP:
                    p *= 2
            elif bmv == BMV_DREAM_EATER:
                if d.status != BS_SLEEP:
                    p = 0
            elif bmv == BMV_SNORE:
                if a.status != BS_SLEEP:
                    p = 0
            elif bmv == BMV_STORED_POWER:
                p = p + 20 * sum(st for st in a.stage if st > 0)
            elif bmv == BMV_PUNISHMENT:
                p = min(200, 60 + 20 * sum(st for st in d.stage if st > 0))
            elif bmv == BMV_RISING_VOLTAGE and s.terrain == BT_ELECTRIC:
                p *= 2
            elif bmv == BMV_EXPANDING_FORCE and s.terrain == BT_PSYCHIC:
                p = p * 3 // 2
            elif bmv == BMV_PSYBLADE and s.terrain == BT_ELECTRIC:
                p = p * 3 // 2
            elif bmv == BMV_HYDRO_STEAM and s.wx == BW_SUN:
                p = p * 3 // 2
            elif bmv == BMV_ACROBATICS and a.held == 0:
                p *= 2
            p = min(255, p)
        return (t, p, acc, phys, t == a.type1 or t == a.type2)
    return (a.type1, BATTLE_STD_POWER, 0, a.st[0] >= a.st[2], False)


def battle_effectiveness_t(gd: GameData, atk_type: int, d: BattleMon) -> int:
    quarters = (0, 1, 2, 4)
    q1 = quarters[gd.type_chart[atk_type][d.type1]]
    q2 = 2 if d.type2 == NO_TYPE else quarters[gd.type_chart[atk_type][d.type2]]
    return q1 * q2


def battle_wx_mul(wx: int, move_type: int) -> Tuple[int, int]:
    if wx == BW_RAIN:
        if move_type == TY_WATER:
            return 3, 2
        if move_type == TY_FIRE:
            return 1, 2
    elif wx == BW_SUN:
        if move_type == TY_FIRE:
            return 3, 2
        if move_type == TY_WATER:
            return 1, 2
    elif wx == BW_SNOW and move_type == TY_ICE:
        return 3, 2
    elif wx == BW_STORM and move_type == TY_ELECTRIC:
        return 3, 2
    return 1, 1


def battle_terrain_mul(terrain: int, move_type: int, num: int, den: int) -> Tuple[int, int]:
    if terrain == BT_ELECTRIC and move_type == TY_ELECTRIC:
        return num * 13, den * 10
    if terrain == BT_GRASSY and move_type == TY_GRASS:
        return num * 13, den * 10
    if terrain == BT_MISTY and move_type == TY_DRAGON:
        return num, den * 2
    if terrain == BT_PSYCHIC and move_type == TY_PSYCHIC:
        return num * 13, den * 10
    return num, den


def battle_fx(gd: GameData, s: BattleState, a: BattleMon, d: BattleMon) -> Tuple[int, int]:
    atk_type, _, _, phys, _ = battle_atk_of(gd, None, a)
    if a.held == HELD_UMBRELLA or d.held == HELD_UMBRELLA:
        num, den = 1, 1
    else:
        num, den = battle_wx_mul(s.wx, atk_type)
    num, den = battle_terrain_mul(s.terrain, atk_type, num, den)
    if a.passive == EFF_POWER:
        num *= 11
        den *= 10
    if d.passive == EFF_ARMOR:
        num *= 9
        den *= 10
    plate_map = {
        HELD_PLATE_FIRE: TY_FIRE,
        HELD_PLATE_WATER: TY_WATER,
        HELD_PLATE_GRASS: TY_GRASS,
        HELD_PLATE_ELECTRIC: TY_ELECTRIC,
    }
    if plate_map.get(a.held, -1) == atk_type:
        num *= 12
        den *= 10
    cape_wx_map = {
        HELD_CAPE_RAIN: (BW_RAIN, TY_WATER),
        HELD_CAPE_SUN: (BW_SUN, TY_FIRE),
        HELD_CAPE_SNOW: (BW_SNOW, TY_ICE),
        HELD_CAPE_STORM: (BW_STORM, TY_ELECTRIC),
    }
    if s.wx != BW_NONE and a.held in cape_wx_map and d.held != HELD_UMBRELLA:
        cw, ct = cape_wx_map[a.held]
        if cw == s.wx and ct == atk_type:
            num *= 11
            den *= 10
    if d.held == (HELD_GUARD_PHYS if phys else HELD_GUARD_SPEC):
        num *= 8
        den *= 10
    if a.status == BS_BURN and phys:
        den *= 2
    return num, den


def battle_damage_with_atk(
    gd: GameData,
    a: BattleMon,
    d: BattleMon,
    atk: Tuple[int, int, int, bool, bool],
    barrier: bool,
    roll: int,
    fx_num: int = 1,
    fx_den: int = 1,
) -> int:
    atk_type, power, _, phys, stab = atk
    eff = battle_effectiveness_t(gd, atk_type, d)
    if not eff or not power:
        return 0
    bmv = battle_bmv_kind(gd, a.move)
    attack = 1 if bmv == BMV_BODY_PRESS else (0 if phys else 2)
    defense = 1 if bmv == BMV_PSYSHOCK else (1 if phys else 3)
    stage_den = (9, 3, 1, 2, 4)
    stage_num = (4, 2, 1, 3, 9)
    as_idx = battle_stage(a, attack) + 2
    ds_idx = 2 if bmv == BMV_IGNORE_DEF_STAGE else (battle_stage(d, defense) + 2)
    num = (2 * a.lv // 5 + 2) * power * a.st[attack] * stage_num[as_idx] * stage_den[ds_idx]
    den = 50 * d.st[defense] * stage_den[as_idx] * stage_num[ds_idx]
    base = num // den + 2
    help_v = (3 * a.help_pct // 2) if a.helped else 100
    stab_num = 3 if stab else 2
    stab_den = 2
    dmg = base * 3 * eff * help_v * roll * fx_num * stab_num // (80000 * (2 if barrier else 1) * fx_den * stab_den)
    return dmg if dmg else 1


def battle_position_damage(damage: int, phys: bool, defenders: BattleSide, slot: int) -> int:
    return (damage + 1) // 2 if (phys and battle_is_back(defenders, slot)) else damage


def battle_special_damage(gd: GameData, a: BattleMon, d: BattleMon, eff: int, draw: int) -> int:
    bmv = battle_bmv_kind(gd, a.move)
    if bmv == BMV_OHKO:
        if eff == 0 or a.lv < d.lv or d.passive == EFF_STURDY:
            return 0
        return d.hp
    if bmv == BMV_FIXED_LEVEL:
        return 0 if eff == 0 else a.lv
    if bmv == BMV_FIXED_20:
        return 0 if eff == 0 else 20
    if bmv == BMV_FIXED_40:
        return 0 if eff == 0 else 40
    if bmv == BMV_PSYWAVE:
        return 0 if eff == 0 else max(1, a.lv * (50 + (draw % 101)) // 100)
    if bmv == BMV_HALF_HP:
        return 0 if eff == 0 or d.hp == 0 else max(1, d.hp // 2)
    if bmv == BMV_THREE_QUARTER_HP:
        return 0 if eff == 0 or d.hp == 0 else max(1, d.hp * 3 // 4)
    if bmv == BMV_ENDEAVOR:
        return 0 if eff == 0 or d.hp == 0 else (d.hp - a.hp if d.hp > a.hp else 0)
    if bmv == BMV_FINAL_GAMBIT:
        return 0 if eff == 0 or d.hp == 0 else a.hp
    return -1


def battle_estimate_damage(gd: GameData, s: BattleState, a: BattleMon, target: int) -> int:
    defenders = s.side[target // 3]
    slot = target % 3
    d = defenders.mon[slot]
    atk = battle_atk_of(gd, s, a, d)
    eff = battle_effectiveness_t(gd, atk[0], d)
    spec = battle_special_damage(gd, a, d, eff, 50)
    if spec >= 0:
        return spec
    fxn, fxd = battle_fx(gd, s, a, d)
    dmg = battle_damage_with_atk(gd, a, d, atk, defenders.reflect_t != 0, 85, fxn, fxd)
    return battle_position_damage(dmg, atk[3], defenders, slot)


def battle_follow_target(s: BattleState, enemy_side: int) -> int:
    enemies = s.side[enemy_side]
    if enemies.follow_t and enemies.mon[enemies.follow_idx].hp > 0:
        return enemy_side * 3 + enemies.follow_idx
    return -1


def battle_attack_target(gd: GameData, s: BattleState, actor: int, a: Optional[BattleMon] = None) -> int:
    if a is None:
        a = battle_slot(s, actor)
    enemy_side = 1 - actor // 3
    follow = battle_follow_target(s, enemy_side)
    if follow >= 0:
        return follow
    enemies = s.side[enemy_side]
    best = -1
    best_dmg = -1
    best_ko = False
    for i in range(3):
        d = enemies.mon[i]
        if d.hp <= 0:
            continue
        dmg = battle_estimate_damage(gd, s, a, enemy_side * 3 + i)
        ko = dmg >= d.hp
        if (ko and not best_ko) or (ko == best_ko and dmg > best_dmg):
            best = enemy_side * 3 + i
            best_dmg = dmg
            best_ko = ko
    return best


def battle_terrain_stops_priority(gd: GameData, terrain: int, mv: int) -> bool:
    return terrain == BT_PSYCHIC and mv < gd.bmove_count and gd.moves[mv].prio > 0


def battle_terrain_blocks_status(terrain: int, st: int) -> bool:
    return (terrain == BT_ELECTRIC and st == BS_SLEEP) or terrain == BT_MISTY


def battle_can_inflict(m: BattleMon, st: int, terrain: int = BT_NONE) -> bool:
    return (
        st != BS_NONE
        and m.hp > 0
        and m.status == BS_NONE
        and not status_immune(m.type1, m.type2, st)
        and not battle_terrain_blocks_status(terrain, st)
    )


def battle_side_moves_of_type(gd: GameData, s: BattleState, side: int, t: int) -> int:
    c = 0
    for m in s.side[side].mon:
        if m.hp <= 0:
            continue
        for mv in m.moves:
            if mv < gd.bmove_count and gd.moves[mv].cat != 2 and gd.moves[mv].type_id == t:
                c += 1
    return c


def battle_side_priority_users(gd: GameData, s: BattleState, side: int) -> int:
    c = 0
    for m in s.side[side].mon:
        if m.hp <= 0:
            continue
        prio = m.support == EFF_FAKE_OUT
        for mv in m.moves:
            if mv < gd.bmove_count and gd.moves[mv].prio > 0 and gd.moves[mv].cat != 2:
                prio = True
        if prio:
            c += 1
    return c


def battle_side_status_users(gd: GameData, s: BattleState, side: int, st: int = BS_NONE) -> int:
    c = 0
    for m in s.side[side].mon:
        if m.hp <= 0:
            continue
        can = status_of_effect(m.support) != BS_NONE and (st == BS_NONE or status_of_effect(m.support) == st)
        for mv in m.moves:
            mst = status_of_effect(gd.moves[mv].eff) if mv < gd.bmove_count else BS_NONE
            if mst != BS_NONE and (st == BS_NONE or mst == st):
                can = True
        if can:
            c += 1
    return c


def battle_terrain_value(gd: GameData, s: BattleState, side: int, tr: int) -> bool:
    t = terrain_boost_type(tr)
    if t != NO_TYPE:
        own = battle_side_moves_of_type(gd, s, side, t)
        if own >= 2 and own > battle_side_moves_of_type(gd, s, 1 - side, t):
            return True
    if tr == BT_ELECTRIC:
        return battle_side_status_users(gd, s, 1 - side, BS_SLEEP) > battle_side_status_users(gd, s, side, BS_SLEEP)
    if tr == BT_MISTY:
        return (
            battle_side_status_users(gd, s, 1 - side) > battle_side_status_users(gd, s, side)
            and battle_side_moves_of_type(gd, s, side, TY_DRAGON) <= battle_side_moves_of_type(gd, s, 1 - side, TY_DRAGON)
        )
    if tr == BT_PSYCHIC:
        return battle_side_priority_users(gd, s, 1 - side) > battle_side_priority_users(gd, s, side)
    return False


def battle_terrain_wanted(gd: GameData, s: BattleState, side: int, tr: int) -> bool:
    if tr == BT_NONE or s.terrain == tr:
        return False
    if s.terrain != BT_NONE and battle_terrain_value(gd, s, side, s.terrain):
        return False
    return battle_terrain_value(gd, s, side, tr)


def battle_best_damage_of(gd: GameData, s: BattleState, slot: int) -> int:
    orig = battle_slot(s, slot)
    best = 0
    foe_side = 1 - slot // 3
    saved_mv = orig.move
    for f in range(3):
        if s.side[foe_side].mon[f].hp <= 0:
            continue
        any_dmg = False
        for mv in orig.moves:
            if mv >= gd.bmove_count or gd.moves[mv].cat == 2:
                continue
            orig.move = mv
            any_dmg = True
            d = battle_estimate_damage(gd, s, orig, foe_side * 3 + f)
            if d > best:
                best = d
        if not any_dmg:
            orig.move = BATTLE_MOVE_STD
            d = battle_estimate_damage(gd, s, orig, foe_side * 3 + f)
            if d > best:
                best = d
    orig.move = saved_mv
    return best


def battle_is_low_impact(gd: GameData, s: BattleState, actor: int) -> bool:
    hp = 0
    n = 0
    for m in s.side[1 - actor // 3].mon:
        if m.hp > 0:
            hp += m.hp
            n += 1
    return n > 0 and battle_best_damage_of(gd, s, actor) * 100 < BATTLE_TERRAIN_LOWIMPACT_PCT * (hp // n)


def battle_wx_score(s: BattleState, side: int, wx: int) -> int:
    score = 0
    for sd in range(2):
        for m in s.side[sd].mon:
            if m.hp <= 0:
                continue
            num, den = battle_wx_mul(wx, m.type1)
            score += (1 if sd == side else -1) * (1 if num > den else (-1 if den > num else 0))
    return score


def battle_wx_of_effect(eff: int) -> int:
    return BW_RAIN if eff == EFF_RAIN else (BW_SUN if eff == EFF_SUN else BW_SNOW)


def battle_recharge_affordable(gd: GameData, s: BattleState, actor: int) -> bool:
    foes = s.side[1 - actor // 3]
    hp = sum(m.hp for m in foes.mon)
    max_hp = sum(m.max_hp for m in foes.mon)
    if not max_hp or 100 * hp > BATTLE_RECHARGE_WEAK_PCT * max_hp:
        return False
    threat = sum(battle_estimate_damage(gd, s, m, actor) for m in foes.mon if m.hp > 0)
    return threat < battle_slot(s, actor).hp


@dataclass
class BattleAction:
    actor: int
    target: int = -1
    effect: int = EFF_NONE
    priority: int = 0
    speed: int = 0
    tie: int = 0
    move: int = BATTLE_MOVE_STD


def battle_choose_attack(gd: GameData, s: BattleState, action: BattleAction) -> None:
    a = battle_slot(s, action.actor)
    saved_mv = a.move
    enemy_side = 1 - action.actor // 3
    follow = battle_follow_target(s, enemy_side)
    best_damage = -1
    best_ko = False
    action.target = -1
    action.effect = EFF_NONE
    action.move = BATTLE_MOVE_STD
    action.priority = 0

    for move in a.moves:
        if move >= gd.bmove_count or gd.moves[move].cat == 2 or is_recharge_move(gd, move):
            continue
        if battle_terrain_stops_priority(gd, s.terrain, move):
            continue
        a.move = move
        base_acc = gd.moves[move].acc
        for slot in range(enemy_side * 3, enemy_side * 3 + 3):
            d = battle_slot(s, slot)
            if d.hp <= 0 or (follow >= 0 and follow != slot):
                continue
            damage = battle_estimate_damage(gd, s, a, slot)
            ko = damage >= d.hp
            acc = battle_backline_acc(base_acc, s.side[enemy_side], slot % 3) if base_acc else 100
            expected = damage * acc
            if ko == best_ko:
                if expected < best_damage:
                    continue
                if expected == best_damage and (move > action.move or (move == action.move and slot >= action.target)):
                    continue
            elif not ko:
                continue
            action.target = slot
            action.move = move
            action.priority = gd.moves[move].prio
            best_damage = expected
            best_ko = ko

    if not best_ko:
        charge_damage = -1
        charge_ko = False
        affordable = False
        affordable_known = False
        charge_move = BATTLE_MOVE_STD
        charge_target = -1
        for move in a.moves:
            if not is_recharge_move(gd, move):
                continue
            a.move = move
            base_acc = gd.moves[move].acc
            for slot in range(enemy_side * 3, enemy_side * 3 + 3):
                d = battle_slot(s, slot)
                if d.hp <= 0 or (follow >= 0 and follow != slot):
                    continue
                damage = battle_estimate_damage(gd, s, a, slot)
                ko = damage >= d.hp
                acc = battle_backline_acc(base_acc, s.side[enemy_side], slot % 3) if base_acc else 100
                expected = damage * acc
                if not ko:
                    if expected <= best_damage:
                        continue
                    if not affordable_known:
                        affordable = battle_recharge_affordable(gd, s, action.actor)
                        affordable_known = True
                    if not affordable:
                        continue
                if charge_move != BATTLE_MOVE_STD:
                    if ko != charge_ko:
                        if not ko:
                            continue
                    elif expected < charge_damage or (
                        expected == charge_damage and (move > charge_move or (move == charge_move and slot >= charge_target))
                    ):
                        continue
                charge_move = move
                charge_target = slot
                charge_damage = expected
                charge_ko = ko
        if charge_move != BATTLE_MOVE_STD:
            a.move = saved_mv
            action.target = charge_target
            action.move = charge_move
            action.priority = gd.moves[charge_move].prio
            return

    if action.target < 0:
        a.move = BATTLE_MOVE_STD
        action.target = battle_attack_target(gd, s, action.actor, a)
    a.move = saved_mv


def battle_support_target(gd: GameData, s: BattleState, actor: int, effect: int) -> int:
    side = actor // 3
    own = side * 3
    enemy = (1 - side) * 3
    a = battle_slot(s, actor)
    target = -1
    weakest = -1
    lowest = 1001
    strongest = -1
    for i in range(own, own + 3):
        m = battle_slot(s, i)
        if m.hp <= 0:
            continue
        ratio = 1000 * m.hp // m.max_hp
        if ratio < lowest:
            weakest = i
            lowest = ratio
        if i != actor and (strongest < 0 or m.st[0] > battle_slot(s, strongest).st[0]):
            strongest = i

    if effect in (EFF_HEAL_PULSE, EFF_LIFE_DEW):
        if lowest < 400:
            target = weakest
    elif effect in (EFF_FAKE_OUT, EFF_INTIMIDATE):
        if s.turn == 1 and not (effect == EFF_FAKE_OUT and s.terrain == BT_PSYCHIC):
            best = -1
            for i in range(enemy, enemy + 3):
                m = battle_slot(s, i)
                if m.hp <= 0 or (effect == EFF_INTIMIDATE and m.stage[0] == -2):
                    continue
                power = m.st[2] if (effect == EFF_FAKE_OUT and m.st[2] > m.st[0]) else m.st[0]
                if power > best:
                    best = power
                    target = i
    elif effect in (EFF_BARRIER, EFF_TAILWIND, EFF_TRICK_ROOM):
        if s.turn == 1:
            target = actor
    elif effect in (EFF_HELPING_HAND, EFF_COACHING):
        if strongest >= 0:
            m = battle_slot(s, strongest)
            if not m.helped and not m.coaching[0] and not m.coaching[1]:
                target = strongest
    elif effect == EFF_REDIRECT:
        if lowest < 500 and weakest != actor:
            target = actor
    elif effect == EFF_PROTECT:
        for i in range(enemy, enemy + 3):
            e = battle_slot(s, i)
            if e.hp <= 0 or e.recharge:
                continue
            if battle_estimate_damage(gd, s, e, actor) >= a.hp:
                target = actor
                break
    elif effect in (EFF_RAIN, EFF_SUN, EFF_SNOW):
        want = battle_wx_of_effect(effect)
        if s.turn <= 2 and s.wx != want and battle_wx_score(s, side, want) >= battle_wx_score(s, side, s.wx) + BATTLE_WX_MARGIN:
            target = actor
    elif is_terrain_effect(effect):
        if s.turn <= BATTLE_TERRAIN_MAX_TURN and battle_terrain_wanted(gd, s, side, terrain_of_effect(effect)) and battle_is_low_impact(gd, s, actor):
            target = actor
    elif effect == EFF_SHARPEN:
        if s.turn <= 4 and a.stage[battle_atk_stat(a)] < 2 and 100 * a.hp > 60 * a.max_hp:
            target = actor
    elif effect == EFF_RECOVER:
        if 2 * a.hp < a.max_hp:
            target = actor
    elif effect == EFF_TAUNT:
        if s.turn <= 3:
            for i in range(enemy, enemy + 3):
                m = battle_slot(s, i)
                if m.hp > 0 and m.support != EFF_NONE and not m.cooldown and not m.taunt_t:
                    target = i
                    break
    elif effect == EFF_CHARM:
        best = -1
        for i in range(enemy, enemy + 3):
            m = battle_slot(s, i)
            power = m.st[battle_atk_stat(m)]
            if m.hp > 0 and m.stage[battle_atk_stat(m)] > -2 and power > best:
                best = power
                target = i
    elif EFF_POISON <= effect <= EFF_FREEZE:
        st = status_of_effect(effect)
        best = 0
        for i in range(enemy, enemy + 3):
            m = battle_slot(s, i)
            if not battle_can_inflict(m, st, s.terrain) or 2 * m.hp < m.max_hp:
                continue
            if st == BS_POISON:
                power = m.max_hp
            elif st == BS_PARALYSIS:
                power = m.st[4]
            elif st == BS_BURN:
                power = m.st[0] if m.st[0] >= m.st[2] else 0
            else:
                power = m.st[battle_atk_stat(m)]
            if power > best:
                best = power
                target = i
    return target


def battle_choose(gd: GameData, s: BattleState, actor: int) -> BattleAction:
    allies = s.side[actor // 3]
    a = battle_slot(s, actor)
    s.rng = xorshift32(s.rng)
    spd = a.st[4] * (2 if allies.tailwind_t else 1) // (2 if a.status == BS_PARALYSIS else 1)
    action = BattleAction(actor=actor, speed=spd, tie=s.rng)
    if a.recharge:
        return action
    can_support = (not a.cooldown) and (not a.taunt_t)
    has_moves = False
    for move in a.moves:
        if move == BATTLE_MOVE_STD:
            continue
        has_moves = True
        if not can_support or move >= gd.bmove_count:
            continue
        eff = gd.moves[move].eff
        if not is_support_id(eff):
            continue
        target = battle_support_target(gd, s, actor, eff)
        if target < 0:
            continue
        action.target = target
        action.effect = eff
        action.move = move
        action.priority = gd.moves[move].prio
        return action
    if has_moves:
        battle_choose_attack(gd, s, action)
    elif can_support:
        action.target = battle_support_target(gd, s, actor, a.support)
        if action.target >= 0:
            action.effect = a.support
            if a.support == EFF_HELPING_HAND:
                action.priority = 5
            elif a.support == EFF_FAKE_OUT:
                action.priority = 3
            elif a.support == EFF_PROTECT:
                action.priority = 4
    return action


def battle_init(
    gd: GameData,
    team: Tuple[List[Athlete], List[Athlete]],
    lv: Tuple[List[int], List[int]],
    seed: int,
    start_hp: Optional[List[int]] = None,
    wx: int = BW_NONE,
    rival_status: bool = False,
    champion: int = -1,
    bonds: Optional[List[int]] = None,
) -> BattleState:
    s = BattleState()
    s.wx = s.wx_base = wx if wx < 5 else BW_NONE
    s.rng = (seed & 0xFFFFFFFF) if seed else 0x9E3779B9

    for side in range(2):
        for i in range(3):
            a = team[side][i]
            m = s.side[side].mon[i]
            m.dex = a.dex
            m.lv = clamp(lv[side][i], 1, 100)
            m.item = a.kit & KIT_BERRIES_IN_BATTLE
            m.held = a.held if a.held < HELD_COUNT else HELD_NONE
            for k in range(4):
                if 1 <= a.moves[k] <= gd.bmove_count:
                    m.moves[k] = a.moves[k] - 1
            if a.kit & KIT_X_ATTACK:
                m.stage[0] = 1
            if a.dex < 1 or a.dex > gd.battle_count:
                continue
            sp = gd.species[a.dex]
            m.max_hp, m.st = battle_stats_of(gd, a, m.lv)
            m.hp = m.max_hp
            m.type1 = sp.type1
            m.type2 = sp.type2
            m.support = sp.support_raw if sp.support_raw != EFF_NONE else gd.type_default_support[m.type1]
            m.passive = sp.passive_raw

            status_sel = a.status_sel
            if not status_sel and a.support_sel >= 1 and is_support_id(a.support_sel - 1):
                smv = battle_status_move_of_effect(gd, a.support_sel - 1)
                status_sel = (smv + 1) if smv >= 0 else 0
            if 1 <= status_sel <= gd.bmove_count and is_support_id(gd.moves[status_sel - 1].eff):
                m.support = gd.moves[status_sel - 1].eff
            elif a.support_sel >= 1 and is_support_id(a.support_sel - 1):
                m.support = a.support_sel - 1
            if a.passive_sel >= 1 and is_passive_id(a.passive_sel - 1):
                m.passive = a.passive_sel - 1

            if rival_status and side == 1 and not a.support_sel and sp.support_raw == EFF_NONE:
                mask = (sp.skill_mask & 0x3FFFF) | (((sp.skill_mask >> 25) & 0x1F) << 18)
                for eff in (EFF_PARALYZE, EFF_BURN, EFF_POISON, EFF_SLEEP, EFF_FREEZE):
                    if (mask >> (eff - 6)) & 1:
                        m.support = eff
                        break
            if side == 0 and start_hp is not None and start_hp[i] < m.max_hp:
                m.hp = start_hp[i]

    for slot in range(6):
        m = battle_slot(s, slot)
        if m.passive != EFF_WEATHER_ABILITY or m.hp <= 0:
            continue
        kind = gd.wx_ability_map.get(m.dex, 0)
        if not kind:
            kind = BW_SUN if m.type1 == TY_FIRE else (BW_SNOW if m.type1 == TY_ICE else BW_RAIN)
        if kind == s.wx_base:
            s.wx = kind
            s.wx_t = s.wx_by = 0
        else:
            s.wx = kind
            s.wx_t = BATTLE_WX_TURNS
            s.wx_src = EFF_WEATHER_ABILITY
            s.wx_by = slot + 1

    for slot in range(6):
        if battle_slot(s, slot).passive != EFF_INTIMIDATE or battle_slot(s, slot).hp <= 0:
            continue
        for enemy in s.side[1 - slot // 3].mon:
            if enemy.hp > 0 and enemy.stage[0] > -2:
                enemy.stage[0] -= 1

    if bonds:
        for i in range(3):
            s.side[0].mon[i].support_pct = 110 if bonds[i] >= 80 else 100

    if 0 <= champion < len(gd.champion_phases):
        cslot = 3 + gd.champion_phases[champion].slot
        if battle_slot(s, cslot).max_hp > 0:
            s.phase = champion + 1
            s.phase_slot = cslot

    return s


def battle_heal(s: BattleState, target: int, pct: int) -> None:
    m = battle_slot(s, target)
    hp = clamp(m.hp + m.max_hp * pct // 100, 0, m.max_hp)
    m.hp = hp


def battle_heal_abs(s: BattleState, slot: int, amount: int) -> None:
    m = battle_slot(s, slot)
    m.hp = clamp(m.hp + amount, 0, m.max_hp)


def battle_phase_check(gd: GameData, s: BattleState, slot: int) -> None:
    if not s.phase or s.phase_done or slot != s.phase_slot:
        return
    m = battle_slot(s, slot)
    if m.hp <= 0 or m.hp * 2 >= m.max_hp:
        return
    p = gd.champion_phases[s.phase - 1]
    s.phase_done = 1
    s.phase_turn = s.turn
    if p.to_mv:
        to = p.to_mv - 1
        pick = -1
        has = False
        for k in range(4):
            mv = m.moves[k]
            if mv == to:
                has = True
            if mv >= gd.bmove_count or gd.moves[mv].cat == 2:
                continue
            if p.from_mv and mv == p.from_mv - 1:
                pick = k
                break
            if not p.from_mv and (pick < 0 or gd.moves[mv].power < gd.moves[m.moves[pick]].power):
                pick = k
        if pick < 0 and p.from_mv:
            for k in range(4):
                mv = m.moves[k]
                if mv < gd.bmove_count and gd.moves[mv].cat != 2 and (pick < 0 or gd.moves[mv].power < gd.moves[m.moves[pick]].power):
                    pick = k
        if not has and pick >= 0:
            m.moves[pick] = to
    if p.heal:
        battle_heal(s, slot, p.heal)
    for stat in range(5):
        if p.stage[stat] and m.stage[stat] < 2:
            m.stage[stat] = clamp(m.stage[stat] + p.stage[stat], -2, 2)
    if p.wx and p.wx < 5 and s.wx != p.wx:
        s.wx = p.wx
        s.wx_t = BATTLE_WX_TURNS
        s.wx_src = EFF_RAIN if p.wx == BW_RAIN else (EFF_SUN if p.wx == BW_SUN else EFF_SNOW)
    if p.terrain and p.terrain < 5 and s.terrain != p.terrain:
        s.terrain = p.terrain
        s.terrain_t = BATTLE_TERRAIN_CRYSTAL_TURNS if battle_slot(s, slot).held == HELD_CRYSTAL else BATTLE_TERRAIN_TURNS
        s.terrain_src = EFF_ELECTRIC_TERRAIN + p.terrain - BT_ELECTRIC
        s.terrain_by = slot + 1


def battle_inflict(s: BattleState, target: int, st: int) -> None:
    m = battle_slot(s, target)
    if m.item & KIT_BERRY_CURE:
        m.item &= ~KIT_BERRY_CURE
        return
    m.status = st
    if st == BS_SLEEP:
        s.rng = xorshift32(s.rng)
        m.status_t = 1 + (1 if (s.rng % 100) < BATTLE_SLEEP_LONG_PCT else 0)
    elif st == BS_FREEZE:
        m.status_t = BATTLE_FREEZE_MAX
    else:
        m.status_t = 0


def battle_action_blocked(s: BattleState, slot: int) -> bool:
    m = battle_slot(s, slot)
    if m.recharge:
        m.recharge -= 1
        return True
    if m.status == BS_SLEEP:
        if m.status_t:
            m.status_t -= 1
            return True
        m.status = BS_NONE
        m.status_t = 0
        return False
    if m.status == BS_FREEZE:
        s.rng = xorshift32(s.rng)
        if (s.rng % 100) < BATTLE_THAW_PCT or not m.status_t:
            m.status = BS_NONE
            m.status_t = 0
            return False
        m.status_t -= 1
        return True
    if m.status == BS_PARALYSIS:
        s.rng = xorshift32(s.rng)
        if (s.rng % 100) < BATTLE_PARA_SKIP_PCT:
            return True
        return False
    return False


def battle_attack_at(gd: GameData, s: BattleState, actor: int, target: int) -> None:
    a = battle_slot(s, actor)
    d = battle_slot(s, target)
    if d.protect_t:
        a.helped = False
        return
    if battle_terrain_stops_priority(gd, s.terrain, a.move):
        a.helped = False
        return
    s.rng = xorshift32(s.rng)
    draw = s.rng
    roll = 85 + (draw % 16)
    luck = (draw // 16) % 100
    atk = battle_atk_of(gd, s, a, d)
    eff = battle_effectiveness_t(gd, atk[0], d)
    bmv = battle_bmv_kind(gd, a.move)
    acc = atk[2]
    if bmv == BMV_OHKO:
        acc = 0 if (eff == 0 or a.lv < d.lv or d.passive == EFF_STURDY) else min(100, 30 + a.lv - d.lv)
    if actor // 3 != target // 3 and not (bmv == BMV_OHKO and acc == 0):
        acc = battle_backline_acc(acc, s.side[target // 3], target % 3)
    miss = (bmv == BMV_OHKO and acc == 0) or (
        ((draw // 1600) % 100 >= acc) if acc else (BATTLE_CRIT_PCT <= luck < BATTLE_CRIT_PCT + BATTLE_MISS_PCT)
    )
    if miss:
        a.helped = False
        return

    crit = luck < BATTLE_CRIT_PCT
    defenders = s.side[target // 3]
    fxn, fxd = battle_fx(gd, s, a, d)
    screen = defenders.reflect_t != 0
    spec = battle_special_damage(gd, a, d, eff, draw)
    if spec >= 0:
        damage = spec
        crit = False
    else:
        damage = battle_damage_with_atk(gd, a, d, atk, screen, roll, fxn, fxd)
        if crit:
            damage = damage * 3 // 2
        damage = battle_position_damage(damage, atk[3], defenders, target % 3)

    hits = 1
    if a.move < gd.bmove_count:
        fl = gd.moves[a.move].fl
        if fl & BMF_HITS_2:
            hits = 2
        elif fl & BMF_HITS_2_5:
            s.rng = xorshift32(s.rng)
            r = s.rng % 100
            hits = 2 if r < 35 else (3 if r < 70 else (4 if r < 85 else 5))
    if hits > 1:
        damage *= hits

    if bmv == BMV_FALSE_SWIPE and d.hp > 0 and damage >= d.hp:
        damage = d.hp - 1

    if d.item & (KIT_BERRY_RESIST_FIRE | KIT_BERRY_RESIST_WATER | KIT_BERRY_RESIST_GRASS):
        bit = (
            KIT_BERRY_RESIST_FIRE if atk[0] == TY_FIRE
            else (KIT_BERRY_RESIST_WATER if atk[0] == TY_WATER
                  else (KIT_BERRY_RESIST_GRASS if atk[0] == TY_GRASS else 0))
        )
        if bit and (d.item & bit) and eff > 4:
            d.item &= ~bit
            damage = damage // 2 if damage // 2 else 1

    a.helped = False
    sturdy = damage >= d.hp and d.passive == EFF_STURDY and d.hp == d.max_hp
    if sturdy:
        damage = d.hp - 1
    if not sturdy and damage >= d.hp and d.held == HELD_SASH and d.hp == d.max_hp:
        damage = d.hp - 1
        d.held = HELD_NONE

    dealt = d.hp if damage >= d.hp else damage
    d.hp = 0 if damage >= d.hp else d.hp - damage

    if eff and is_recharge_move(gd, a.move):
        a.recharge = 1
        a.recharge_move = a.move

    if eff and dealt > 0 and a.move < gd.bmove_count:
        fl = gd.moves[a.move].fl
        pct = 50 if (fl & BMF_RECOIL_50) else (33 if (fl & BMF_RECOIL_33) else (25 if (fl & BMF_RECOIL_25) else 0))
        if pct and a.hp > 0:
            rec = max(1, dealt * pct // 100)
            a.hp = 0 if rec >= a.hp else a.hp - rec
        if a.hp > 0 and (fl & BMF_SELF) and a.move in gd.bself:
            deltas = gd.bself[a.move]
            for stat in range(5):
                if deltas[stat]:
                    a.stage[stat] = clamp(a.stage[stat] + deltas[stat], -2, 2)
        if a.hp > 0 and a.hp < a.max_hp and (fl & BMF_DRAIN):
            heal = max(1, dealt // 2)
            a.hp = min(a.max_hp, a.hp + heal)

    if d.hp <= 0 and a.hp > 0 and a.passive == EFF_MOXIE and a.stage[0] < 2:
        a.stage[0] += 1

    if d.hp > 0:
        battle_phase_check(gd, s, target)
    if d.hp > 0 and (d.item & KIT_BERRY_HEAL) and d.hp * 2 <= d.max_hp:
        d.item &= ~KIT_BERRY_HEAL
        battle_heal(s, target, BATTLE_RECOVER_PCT)
    if d.hp > 0:
        if d.status == BS_FREEZE and atk[0] == TY_FIRE:
            d.status = BS_NONE
            d.status_t = 0
        if d.passive == EFF_CONTACT:
            st = (
                BS_BURN if TY_FIRE in (d.type1, d.type2)
                else BS_PARALYSIS if TY_ELECTRIC in (d.type1, d.type2)
                else BS_FREEZE if TY_ICE in (d.type1, d.type2)
                else BS_SLEEP if TY_GRASS in (d.type1, d.type2)
                else BS_POISON
            )
            if battle_can_inflict(a, st, s.terrain):
                s.rng = xorshift32(s.rng)
                if (s.rng % 100) < BATTLE_CONTACT_PCT:
                    battle_inflict(s, actor, st)


def battle_attack_action(gd: GameData, s: BattleState, action: BattleAction) -> None:
    actor = action.actor
    if action.target < 0:
        t = battle_attack_target(gd, s, actor)
        if t >= 0:
            battle_attack_at(gd, s, actor, t)
        return
    a = battle_slot(s, actor)
    prev = a.move
    a.move = action.move
    t = battle_follow_target(s, 1 - actor // 3)
    if t < 0:
        t = action.target if battle_slot(s, action.target).hp > 0 else battle_attack_target(gd, s, actor)
    if t >= 0:
        battle_attack_at(gd, s, actor, t)
    a.move = prev


def battle_support_action(gd: GameData, s: BattleState, action: BattleAction) -> None:
    actor, target, effect = action.actor, action.target, action.effect
    if effect == EFF_NONE:
        battle_attack_action(gd, s, action)
        return
    if battle_slot(s, target).hp <= 0:
        if action.move == BATTLE_MOVE_STD:
            t = battle_attack_target(gd, s, actor)
            if t >= 0:
                battle_attack_at(gd, s, actor, t)
        else:
            battle_choose_attack(gd, s, action)
            battle_attack_action(gd, s, action)
        return
    a = battle_slot(s, actor)
    allies = s.side[actor // 3]
    m = battle_slot(s, target)
    if (
        (effect == EFF_HELPING_HAND and m.helped)
        or (effect == EFF_INTIMIDATE and m.stage[0] == -2)
        or (effect in (EFF_RAIN, EFF_SUN, EFF_SNOW) and s.wx == battle_wx_of_effect(effect))
        or (effect == EFF_SHARPEN and m.stage[battle_atk_stat(m)] >= 2)
        or (effect == EFF_CHARM and m.stage[battle_atk_stat(m)] <= -2)
        or (effect == EFF_TAUNT and m.taunt_t)
        or (status_of_effect(effect) and not battle_can_inflict(m, status_of_effect(effect), s.terrain))
        or (is_terrain_effect(effect) and s.terrain == terrain_of_effect(effect))
        or (effect == EFF_FAKE_OUT and s.terrain == BT_PSYCHIC)
    ):
        if action.move == BATTLE_MOVE_STD:
            t = battle_attack_target(gd, s, actor)
            if t >= 0:
                battle_attack_at(gd, s, actor, t)
        else:
            battle_choose_attack(gd, s, action)
            battle_attack_action(gd, s, action)
        return

    a.cooldown = BATTLE_PROTECT_COOLDOWN if effect == EFF_PROTECT else BATTLE_COOLDOWN
    if effect == EFF_HELPING_HAND:
        m.helped = True
        m.help_pct = a.support_pct
    elif effect == EFF_COACHING:
        for i in range(3):
            slot = actor // 3 * 3 + i
            ally = allies.mon[i]
            if slot == actor or ally.hp <= 0:
                continue
            if not ally.coaching[0]:
                ally.coaching[0] = 3
            else:
                ally.coaching[1] = 3
    elif effect == EFF_HEAL_PULSE:
        battle_heal(s, target, 50 * a.support_pct // 100)
    elif effect == EFF_LIFE_DEW:
        for i in range(3):
            if allies.mon[i].hp > 0:
                battle_heal(s, actor // 3 * 3 + i, 15 * a.support_pct // 100)
    elif effect == EFF_REDIRECT:
        allies.follow_idx = actor % 3
        allies.follow_t = 2
    elif effect == EFF_BARRIER:
        allies.reflect_t = 3
    elif effect == EFF_TAILWIND:
        allies.tailwind_t = 4
    elif effect == EFF_TRICK_ROOM:
        s.trick_room_t = 0 if s.trick_room_t else 5
    elif effect == EFF_FAKE_OUT:
        m.flinched = True
    elif effect == EFF_INTIMIDATE:
        m.stage[0] -= 1
    elif effect == EFF_PROTECT:
        a.protect_t = 1
    elif effect in (EFF_RAIN, EFF_SUN, EFF_SNOW):
        s.wx = battle_wx_of_effect(effect)
        s.wx_t = BATTLE_WX_TURNS
        s.wx_src = effect
    elif is_terrain_effect(effect):
        s.terrain = terrain_of_effect(effect)
        s.terrain_t = BATTLE_TERRAIN_CRYSTAL_TURNS if battle_slot(s, actor).held == HELD_CRYSTAL else BATTLE_TERRAIN_TURNS
        s.terrain_src = effect
        s.terrain_by = actor + 1
    elif effect == EFF_SHARPEN:
        a.stage[battle_atk_stat(a)] += 1
    elif effect == EFF_RECOVER:
        battle_heal(s, actor, BATTLE_RECOVER_PCT * a.support_pct // 100)
    elif effect == EFF_TAUNT:
        m.taunt_t = 4
    elif effect == EFF_CHARM:
        m.stage[battle_atk_stat(m)] -= 1
    elif EFF_POISON <= effect <= EFF_FREEZE:
        battle_inflict(s, target, status_of_effect(effect))


def battle_finish(s: BattleState) -> bool:
    alive = [0, 0]
    score = [0, 0]
    for sd in range(2):
        for m in s.side[sd].mon:
            if m.hp <= 0:
                continue
            alive[sd] += 1
            score[sd] += 1000 * m.hp // m.max_hp
    if alive[0] and alive[1] and s.turn < 30:
        return False
    s.winner = 0 if (alive[0] and (not alive[1] or score[0] > score[1])) else 1
    return True


def battle_before(a: BattleAction, b: BattleAction, trick_room: bool) -> bool:
    if a.priority != b.priority:
        return a.priority > b.priority
    if a.speed != b.speed:
        return (a.speed < b.speed) if trick_room else (a.speed > b.speed)
    return a.tie > b.tie


def battle_run(gd: GameData, s: BattleState) -> int:
    if s.winner != BATTLE_ONGOING:
        return s.winner
    if battle_finish(s):
        return s.winner
    while s.winner == BATTLE_ONGOING:
        s.turn += 1
        order: List[BattleAction] = []
        tr = s.trick_room_t != 0
        for slot in range(6):
            if battle_slot(s, slot).hp <= 0:
                continue
            nxt = battle_choose(gd, s, slot)
            pos = len(order)
            while pos > 0 and battle_before(nxt, order[pos - 1], tr):
                pos -= 1
            order.insert(pos, nxt)
        for act in order:
            m = battle_slot(s, act.actor)
            if m.hp <= 0:
                continue
            if m.flinched:
                m.recharge = 0
                continue
            if not battle_action_blocked(s, act.actor):
                battle_support_action(gd, s, act)

        for sd in range(2):
            team = s.side[sd]
            if team.reflect_t:
                team.reflect_t -= 1
            if team.tailwind_t:
                team.tailwind_t -= 1
            if team.follow_t:
                team.follow_t -= 1
            for i in range(3):
                m = team.mon[i]
                if m.cooldown:
                    m.cooldown -= 1
                m.helped = False
                m.flinched = False
                m.protect_t = 0
                if m.taunt_t:
                    m.taunt_t -= 1
                if m.hp > 0 and m.passive == EFF_REGEN:
                    battle_heal_abs(s, sd * 3 + i, max(1, m.max_hp // 16))
                if m.hp > 0 and m.held == HELD_LEFTOVERS:
                    battle_heal_abs(s, sd * 3 + i, max(1, m.max_hp // 16))
                if m.hp > 0 and s.terrain == BT_GRASSY:
                    battle_heal_abs(s, sd * 3 + i, max(1, m.max_hp // 16))
                if m.hp > 0 and m.status in (BS_POISON, BS_BURN):
                    div = BATTLE_POISON_DIV if m.status == BS_POISON else BATTLE_BURN_DIV
                    dmg = max(1, m.max_hp // div)
                    m.hp = 0 if dmg >= m.hp else m.hp - dmg
                battle_phase_check(gd, s, sd * 3 + i)
                for idx_c in range(2):
                    if m.coaching[idx_c]:
                        m.coaching[idx_c] -= 1

        if s.trick_room_t:
            s.trick_room_t -= 1
        if s.wx_t:
            s.wx_t -= 1
            if s.wx_t == 0:
                s.wx = s.wx_base
        if s.terrain_t:
            s.terrain_t -= 1
            if s.terrain_t == 0:
                s.terrain = BT_NONE
        if battle_finish(s):
            break
    return s.winner
