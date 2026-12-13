#!/usr/bin/env python3
"""Simulacao reproduzivel de balanceamento das 9 regioes, 72 ginasios, Liga e Finais Lv100.

Uso:
  python tools/balance/simulate.py
  python tools/balance/simulate.py --write-docs

Nao altera nenhum arquivo do jogo/firmware. Todos os dados vem diretamente dos
cabecalhos C++ do repositorio via loader.py e engine.py, com semente fixa.
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from typing import Dict, List, Tuple

sys.path.insert(0, os.path.dirname(__file__))

from engine import (
    Athlete,
    BATTLE_MOVE_STD,
    BW_NONE,
    HELD_POWER,
    KIT_BERRY_HEAL,
    XPC_FAST,
    XPC_MEDIUM,
    XPC_SLOW,
    XPK_CUP,
    XPK_GYM,
    XPK_LEADER,
    XPK_ROUTE,
    apply_moves,
    battle_auto_moves,
    battle_damage_with_atk,
    battle_effectiveness_t,
    battle_fx,
    battle_init,
    battle_run,
    battle_stats_of,
    clamp,
    make_cup_rival,
    make_gym_rival,
    prog_gym_train,
    prog_gym_xp,
    prog_slot_level,
    xp_for_level,
    xp_fight_pool,
    xp_share,
)
from loader import (
    EFF_NAMES,
    GameData,
    HELD_NAMES,
    KIT_BERRY_NAMES,
    NO_TYPE,
    REGION_NAMES,
    TYPES_PT,
    load_game_data,
)

FIXED_SEED = 20261213

SPEC_CURVE = [
    [10, 12, 14, 16, 18, 20, 22, 24],
    [20, 22, 24, 26, 28, 30, 32, 34],
    [28, 30, 32, 34, 36, 38, 40, 42],
    [36, 38, 40, 42, 44, 46, 48, 50],
    [44, 46, 48, 50, 52, 54, 56, 58],
    [52, 54, 56, 58, 61, 63, 65, 68],
    [62, 64, 66, 68, 71, 73, 75, 78],
    [74, 76, 78, 80, 83, 85, 87, 90],
    [86, 88, 90, 92, 94, 96, 98, 100],
]


def idle_hash(x: int) -> int:
    x = (x + 0x9E3779B9) & 0xFFFFFFFF
    x = ((x ^ (x >> 16)) * 0x85EBCA6B) & 0xFFFFFFFF
    x = ((x ^ (x >> 13)) * 0xC2B2AE35) & 0xFFFFFFFF
    return (x ^ (x >> 16)) & 0xFFFFFFFF


def evolve_for_level(gd: GameData, dex: int, lv: int) -> int:
    d = dex
    for _ in range(4):
        sp = gd.species[d]
        if sp.evolves_to and sp.evolve_level and sp.evolve_level <= lv:
            d = sp.evolves_to
        else:
            break
    return d if d <= gd.battle_count else dex


def pick_region_species(gd: GameData, region: int, lv: int, rng_seed: int, count: int = 3) -> List[int]:
    r = rng_seed
    out: List[int] = []
    max_dex = gd.regions[region][1]
    while len(out) < count:
        r = idle_hash(r + 0x1234567)
        d = 1 + (r % max_dex)
        if gd.species[d].rarity not in (1, 2):
            continue
        ev = evolve_for_level(gd, d, lv)
        if ev not in out:
            out.append(ev)
    return out


def pick_counter_species(gd: GameData, region: int, lv: int, theme_type: int, foe_team: Tuple[int, int, int], rng_seed: int) -> List[int]:
    """Escolhe 3 especies acessiveis ate a regiao com vantagem ofensiva real contra o lider."""
    max_dex = gd.regions[region][1]
    candidates: List[Tuple[int, int]] = []
    for d in range(1, max_dex + 1):
        sp = gd.species[d]
        if sp.rarity not in (1, 2):
            continue
        ev = evolve_for_level(gd, d, lv)
        esp = gd.species[ev]
        if esp.rarity == 4:
            continue
        # Offensive score against foe_team
        score = 0
        for fd in foe_team:
            fsp = gd.species[fd]
            q1 = (0, 1, 2, 4)[gd.type_chart[esp.type1][fsp.type1]]
            q2 = 2 if fsp.type2 == NO_TYPE else (0, 1, 2, 4)[gd.type_chart[esp.type1][fsp.type2]]
            eff1 = q1 * q2
            eff2 = 0
            if esp.type2 != NO_TYPE:
                q1b = (0, 1, 2, 4)[gd.type_chart[esp.type2][fsp.type1]]
                q2b = 2 if fsp.type2 == NO_TYPE else (0, 1, 2, 4)[gd.type_chart[esp.type2][fsp.type2]]
                eff2 = q1b * q2b
            score += max(eff1, eff2)
        if theme_type != 0xFF:
            # Penalize defensive weakness to leader theme
            w1 = (0, 1, 2, 4)[gd.type_chart[theme_type][esp.type1]]
            w2 = 2 if esp.type2 == NO_TYPE else (0, 1, 2, 4)[gd.type_chart[theme_type][esp.type2]]
            if w1 * w2 > 4:
                score -= 6
        bst = sum(esp.base)
        candidates.append((score * 1000 + bst, ev))
    # Deduplicate evolved forms keeping highest score
    seen = set()
    unique: List[int] = []
    for _, ev in sorted(candidates, reverse=True):
        if ev not in seen:
            seen.add(ev)
            unique.append(ev)
    if len(unique) < 3:
        return pick_region_species(gd, region, lv, rng_seed, 3)
    pool = unique[: min(12, len(unique))]
    r = rng_seed
    chosen: List[int] = []
    for _ in range(3):
        r = idle_hash(r + 0x9E3779B9)
        pick = pool[r % len(pool)]
        while pick in chosen and len(chosen) < len(pool):
            r = idle_hash(r + 1)
            pick = pool[r % len(pool)]
        chosen.append(pick)
    return chosen


def pick_weak_species(gd: GameData, region: int, lv: int, theme_type: int, rng_seed: int) -> List[int]:
    """Time mal preparado: formas basicas ou fracas contra o tema do lider."""
    max_dex = gd.regions[region][1]
    weak_pool: List[int] = []
    basic_pool: List[int] = []
    for d in range(1, max_dex + 1):
        sp = gd.species[d]
        if sp.rarity not in (1, 2):
            continue
        basic_pool.append(d)
        if theme_type != 0xFF:
            w1 = (0, 1, 2, 4)[gd.type_chart[theme_type][sp.type1]]
            w2 = 2 if sp.type2 == NO_TYPE else (0, 1, 2, 4)[gd.type_chart[theme_type][sp.type2]]
            if w1 * w2 > 4:
                weak_pool.append(d)
    pool = weak_pool if len(weak_pool) >= 3 else basic_pool
    r = rng_seed
    out: List[int] = []
    for _ in range(3):
        r = idle_hash(r + 0x517CC1B7)
        out.append(pool[r % len(pool)])
    return out


def move_name_pt(gd: GameData, mv_1idx: int) -> str:
    if mv_1idx <= 0 or mv_1idx > gd.bmove_count:
        return "Padrao"
    return gd.moves[mv_1idx - 1].name_pt


def fmt_kit(kit: int) -> str:
    parts = [nm for bit, nm in KIT_BERRY_NAMES.items() if kit & bit]
    return ", ".join(parts) if parts else "Nenhuma"


def build_rival_team(
    gd: GameData, region: int, fight_idx: int, override_lv: int | None = None, league_use_gym_stats: bool = False
) -> Tuple[List[Athlete], List[int], bool, int]:
    is_league = fight_idx >= 8
    m_idx = fight_idx - 8
    leader = gd.league[region][m_idx] if is_league else gd.gyms[region][fight_idx]
    foe_lv = override_lv if override_lv is not None else leader.fixed_level
    fl = [prog_slot_level(foe_lv, k, is_league) for k in range(3)]
    diff = (region * 8 + 8 + m_idx) if is_league else (region * 8 + fight_idx)
    rivals = []
    for k in range(3):
        if is_league and not league_use_gym_stats:
            rv = make_cup_rival(gd, region, m_idx, k, leader.team[k], fl[k])
        else:
            rv = make_gym_rival(gd, region, fight_idx if not is_league else 7, k, leader.team[k], diff, fl[k])
        rivals.append(rv)
    return rivals, fl, is_league, (region if (is_league and m_idx == 4) else -1)


def simulate_fight(
    gd: GameData,
    region: int,
    fight_idx: int,
    archetype: str,
    player_lv: int,
    n_teams: int = 12,
    n_seeds: int = 5,
    override_foe_lv: int | None = None,
) -> Dict[str, float]:
    rivals, fl, is_league, champ_reg = build_rival_team(gd, region, fight_idx, override_foe_lv)
    leader = gd.league[region][fight_idx - 8] if is_league else gd.gyms[region][fight_idx]

    wins = 0
    total = 0
    turn_sum = 0
    hp_pct_sum = 0.0

    for t in range(n_teams):
        seed_base = idle_hash(FIXED_SEED ^ (region * 10007) ^ (fight_idx * 997) ^ (t * 7919))
        if archetype == "common":
            dexes = pick_region_species(gd, region, player_lv, seed_base)
            gene, tr_lead, tr_ally, bond, held, nat = 100, player_lv // 2, player_lv // 4, 40, 0, 0
        elif archetype == "low_iv":
            dexes = pick_region_species(gd, region, player_lv, seed_base)
            gene, tr_lead, tr_ally, bond, held, nat = 90, 0, 0, 0, 0, 0
        elif archetype == "unprepared":
            dexes = pick_weak_species(gd, region, player_lv, leader.type_id, seed_base)
            gene, tr_lead, tr_ally, bond, held, nat = 95, 0, 0, 20, 0, 0
        elif archetype == "optimized":
            dexes = pick_counter_species(gd, region, player_lv, leader.type_id, leader.team, seed_base)
            gene, tr_lead, tr_ally, bond, held = 110, min(100, player_lv), min(100, player_lv), 85, HELD_POWER
            nat = 0  # set per species below
        else:
            raise ValueError(archetype)

        team: List[Athlete] = []
        for k, d in enumerate(dexes):
            tr = tr_lead if k == 0 else tr_ally
            sp = gd.species[d]
            if archetype == "optimized":
                # Adamant (4: +Atk -SpA) if physical >= special else Modest (16: +SpA -Atk)
                nat_k = 4 if sp.base[1] >= sp.base[3] else 16
            else:
                nat_k = nat
            a = Athlete(
                dex=d, gene_atk=gene, gene_def=gene, gene_spe=gene,
                tr_atk=tr, tr_def=tr, tr_spe=tr, held=held, nat=nat_k,
                kit=KIT_BERRY_HEAL if archetype == "optimized" else 0,
            )
            apply_moves(gd, a, player_lv)
            team.append(a)

        bonds = [bond, bond if archetype == "optimized" else 0, bond if archetype == "optimized" else 0]
        lvs = [player_lv, player_lv, player_lv]

        for s in range(n_seeds):
            seed = idle_hash(FIXED_SEED ^ (t * 31337) ^ (s * 7919) ^ (region * 131) ^ fight_idx)
            st = battle_init(gd, (team, rivals), (lvs, fl), seed, None, BW_NONE, True, champ_reg, bonds)
            winner = battle_run(gd, st)
            total += 1
            turn_sum += st.turn
            rem_hp = sum(100.0 * m.hp / m.max_hp for m in st.side[0].mon if m.max_hp > 0) / 3.0
            hp_pct_sum += rem_hp
            if winner == 0:
                wins += 1

    return {
        "win_pct": 100.0 * wins / total,
        "avg_turns": turn_sum / total,
        "avg_hp_pct": hp_pct_sum / total,
        "n": total,
    }


def simulate_cup_series(
    gd: GameData, region: int, player_lv: int, archetype: str, carry_hp: bool, override_lv100: bool = False, n_trials: int = 100
) -> Dict[str, float]:
    """Simula a serie completa de 5 lutas da Copa (E1..E4 + Campeao), com ou sem cura entre lutas."""
    wins = 0
    reached_champ = 0
    total_fights_won = 0

    for t in range(n_trials):
        seed_base = idle_hash(FIXED_SEED ^ 0xCAFE0000 ^ (region * 313) ^ t)
        if archetype == "common":
            dexes = pick_region_species(gd, region, player_lv, seed_base)
            gene, tr_v, bond, held = 100, player_lv // 2, 40, 0
        elif archetype == "optimized":
            dexes = pick_counter_species(gd, region, player_lv, gd.league[region][4].type_id, gd.league[region][4].team, seed_base)
            gene, tr_v, bond, held = 110, min(100, player_lv), 85, HELD_POWER
        else:
            dexes = pick_region_species(gd, region, player_lv, seed_base)
            gene, tr_v, bond, held = 90, 0, 0, 0

        team: List[Athlete] = []
        for k, d in enumerate(dexes):
            sp = gd.species[d]
            nat_k = (4 if sp.base[1] >= sp.base[3] else 16) if archetype == "optimized" else 0
            tr = tr_v if (k == 0 or archetype == "optimized") else player_lv // 4
            a = Athlete(dex=d, gene_atk=gene, gene_def=gene, gene_spe=gene, tr_atk=tr, tr_def=tr, tr_spe=tr, held=held, nat=nat_k)
            apply_moves(gd, a, player_lv)
            team.append(a)
        bonds = [bond, bond if archetype == "optimized" else 0, bond if archetype == "optimized" else 0]
        lvs = [player_lv, player_lv, player_lv]

        start_hp: List[int] | None = None
        cleared = True
        for m in range(5):
            rivals, fl, _, champ_reg = build_rival_team(gd, region, 8 + m, 100 if override_lv100 else None)
            seed = idle_hash(seed_base ^ (m * 7919))
            st = battle_init(gd, (team, rivals), (lvs, fl), seed, start_hp, BW_NONE, True, champ_reg, bonds)
            winner = battle_run(gd, st)
            if m == 4:
                reached_champ += 1
            if winner != 0:
                cleared = False
                break
            total_fights_won += 1
            if carry_hp:
                start_hp = [mon.hp for mon in st.side[0].mon]
        if cleared:
            wins += 1

    return {
        "series_win_pct": 100.0 * wins / n_trials,
        "avg_fights_won": total_fights_won / n_trials,
        "reached_champ_pct": 100.0 * reached_champ / n_trials,
    }


def analyze_matrix_and_gaps(gd: GameData) -> Dict:
    """Audita os 72 ginasios + 45 lutas da liga e detecta lacunas/golpes podados."""
    stripped_events = []
    entries = []
    for r in range(9):
        for f in range(13):
            is_league = f >= 8
            m_idx = f - 8
            leader = gd.league[r][m_idx] if is_league else gd.gyms[r][f]
            lv = leader.fixed_level
            rivals, fl, _, champ_reg = build_rival_team(gd, r, f)
            plan_rows = gd.rival_plans[r][f]

            team_info = []
            for k in range(3):
                dex = leader.team[k]
                sp = gd.species[dex]
                plan = plan_rows[k]
                learned = set(apply_moves_learned_helper(gd, dex, fl[k]))
                dropped = []
                for pm in plan.moves:
                    if pm > 0:
                        mv0 = pm - 1
                        if mv0 not in learned and not (is_league and (dex, mv0) in gd.league_curated_moves):
                            dropped.append(gd.moves[mv0].name_pt)
                if dropped:
                    stripped_events.append({
                        "region": REGION_NAMES[r],
                        "fight": f"E{m_idx+1}" if is_league else ("C" if f == 12 else f"G{f+1}"),
                        "leader": leader.name,
                        "slot": k + 1,
                        "species": sp.name,
                        "foe_lv": fl[k],
                        "dropped": dropped,
                    })
                eff_moves = [move_name_pt(gd, mv) for mv in rivals[k].moves]
                pas_id = (rivals[k].passive_sel - 1) if rivals[k].passive_sel else sp.passive_raw
                team_info.append({
                    "dex": dex,
                    "name": sp.name,
                    "lv": fl[k],
                    "types": TYPES_PT[sp.type1] + (f"/{TYPES_PT[sp.type2]}" if sp.type2 != NO_TYPE else ""),
                    "moves": eff_moves,
                    "held": HELD_NAMES.get(rivals[k].held, "?"),
                    "kit": fmt_kit(rivals[k].kit),
                    "passive": EFF_NAMES.get(pas_id, "Nenhuma"),
                    "dropped": dropped,
                })
            entries.append({
                "region_idx": r,
                "region": REGION_NAMES[r],
                "fight_idx": f,
                "label": "C" if f == 12 else (f"E{m_idx+1}" if is_league else f"G{f+1}"),
                "is_league": is_league,
                "name": leader.name,
                "theme": "Misto" if leader.type_id == 0xFF else TYPES_PT[leader.type_id],
                "city": leader.city,
                "badge": leader.badge,
                "prog_lv": lv,
                "spec_lv": SPEC_CURVE[r][f] if not is_league else (100 if r == 8 else None),
                "train": 0 if is_league else prog_gym_train((r * 8 + f)),
                "gene": 90 if is_league else (100 + min(10, (r * 8 + f) // 7)),
                "team": team_info,
            })

    # Finals Lv100 comparison
    finals_lv100 = []
    for m_idx in range(5):
        leader = gd.league[8][m_idx]
        rivals100, fl100, _, _ = build_rival_team(gd, 8, 8 + m_idx, override_lv=100)
        finals_lv100.append({
            "label": "C" if m_idx == 4 else f"E{m_idx+1}",
            "name": leader.name,
            "prog_lv": leader.fixed_level,
            "lv100_moves": [
                {"species": gd.species[leader.team[k]].name, "moves": [move_name_pt(gd, mv) for mv in rivals100[k].moves]}
                for k in range(3)
            ],
        })

    return {
        "entries": entries,
        "stripped_events": stripped_events,
        "finals_lv100": finals_lv100,
    }


def apply_moves_learned_helper(gd: GameData, dex: int, lv: int) -> List[int]:
    from engine import battle_learned
    return battle_learned(gd, dex, lv, allow_all=False)


def analyze_damage_reference(gd: GameData) -> List[Dict]:
    """Casos explicitos de dano: TamaPoke vs Gen III / Smogon Damage Calc."""
    from engine import BattleMon, battle_atk_of
    cases = []

    def run_case(label: str, atk_dex: int, def_dex: int, lv: int, move_name_en: str, backline: bool = False, burn: bool = False, wx: int = 0) -> Dict:
        mv_idx = next(m.idx for m in gd.moves if m.name_en.lower() == move_name_en.lower())
        a_ath = Athlete(dex=atk_dex)
        d_ath = Athlete(dex=def_dex)
        a_hp, a_st = battle_stats_of(gd, a_ath, lv)
        d_hp, d_st = battle_stats_of(gd, d_ath, lv)
        a_sp, d_sp = gd.species[atk_dex], gd.species[def_dex]
        am = BattleMon(dex=atk_dex, lv=lv, hp=a_hp, max_hp=a_hp, st=a_st, type1=a_sp.type1, type2=a_sp.type2, move=mv_idx, status=2 if burn else 0)
        dm = BattleMon(dex=def_dex, lv=lv, hp=d_hp, max_hp=d_hp, st=d_st, type1=d_sp.type1, type2=d_sp.type2)
        mv = gd.moves[mv_idx]
        phys = mv.cat == 0
        stab = mv.type_id in (a_sp.type1, a_sp.type2)
        eff_q = battle_effectiveness_t(gd, mv.type_id, dm)
        atk_t = (mv.type_id, mv.power, mv.acc, phys, stab)

        # TamaPoke roll 85..100
        fxn, fxd = (1, 2) if (burn and phys) else (1, 1)
        if wx == 1 and mv.type_id == 2:
            fxn *= 3; fxd *= 2
        tama_min = battle_damage_with_atk(gd, am, dm, atk_t, False, 85, fxn, fxd)
        tama_max = battle_damage_with_atk(gd, am, dm, atk_t, False, 100, fxn, fxd)
        if backline and phys:
            tama_min = (tama_min + 1) // 2
            tama_max = (tama_max + 1) // 2

        # Gen III / Smogon Damage Calc baseline using equivalent stats (IV=15 / gene=100, 0 EV)
        a_stat = a_st[0] if phys else a_st[2]
        d_stat = d_st[1] if phys else d_st[3]
        gen3_base = (((2 * lv // 5 + 2) * mv.power * a_stat // d_stat) // 50) + 2
        def apply_gen3(roll_pct: int) -> int:
            if eff_q == 0:
                return 0
            val = gen3_base
            if burn and phys:
                val = val // 2
            if wx == 1 and mv.type_id == 2:
                val = val * 15 // 10
            val = val * roll_pct // 100
            if stab:
                val = val * 15 // 10
            val = val * eff_q // 4
            return max(1, val)

        g3_min = apply_gen3(85)
        g3_max = apply_gen3(100)
        return {
            "case": label,
            "move": f"{mv.name_en} ({mv.power})",
            "eff": f"{eff_q/4:g}x",
            "tama_range": f"{tama_min}..{tama_max}",
            "gen3_range": f"{g3_min}..{g3_max}",
            "ratio_max": round(tama_max / g3_max, 2) if g3_max else 0.0,
        }

    cases.append(run_case("Neutro STAB fisico (Golem Lv50 vs Snorlax Lv50)", 76, 143, 50, "Earthquake"))
    cases.append(run_case("Super efetivo 2x + STAB (Charizard Lv50 vs Venusaur Lv50)", 6, 3, 50, "Flamethrower"))
    cases.append(run_case("Super efetivo 4x + Chuva (Blastoise Lv50 vs Charizard/Golem)", 9, 76, 50, "Hydro Pump", wx=1))
    cases.append(run_case("Resistido 0.25x (Venusaur Lv50 vs Charizard Lv50)", 3, 6, 50, "Giga Drain"))
    cases.append(run_case("Imunidade 0x (Raichu Lv50 vs Garchomp Lv50)", 26, 445, 50, "Thunderbolt"))
    cases.append(run_case("Queimadura em fisico (Machamp Lv50 vs Tyranitar Lv50)", 68, 248, 50, "Brick Break", burn=True))
    cases.append(run_case("Backline fisico 50% (Dragonite Lv100 vs Kingambit atras)", 149, 983, 100, "Dragon Rush", backline=True))
    return cases


def analyze_grind(gd: GameData) -> Dict:
    """Calcula XP necessario por regiao, XP garantido de chefes e lutas/dias em Rotas."""
    rows = []
    cum_fast = cum_med = cum_slow = 0
    prev_lv = 1
    for r in range(9):
        end_lv = gd.prog_level[r][12]  # Campeao da regiao
        gym_xp = sum(xp_share(xp_fight_pool(gd.prog_level[r][g], True, XPK_GYM)) for g in range(8))
        cup_xp = sum(xp_share(xp_fight_pool(gd.prog_level[r][8 + m], True, XPK_CUP)) for m in range(5))
        boss_xp = gym_xp + cup_xp

        need_fast = xp_for_level(XPC_FAST, end_lv) - xp_for_level(XPC_FAST, prev_lv)
        need_med = xp_for_level(XPC_MEDIUM, end_lv) - xp_for_level(XPC_MEDIUM, prev_lv)
        need_slow = xp_for_level(XPC_SLOW, end_lv) - xp_for_level(XPC_SLOW, prev_lv)

        mid_lv = (prev_lv + end_lv) // 2
        # 10-node trail has 9 fights (1 item node skipped): 8 normal (9*lv) + 1 leader (18*lv) => mean 10*lv per fight at 100% WR, ~9.0*lv at 85% WR
        xp_per_route_fight = int(9.0 * mid_lv)
        rem_med = max(0, need_med - boss_xp)
        fights_med = (rem_med + xp_per_route_fight - 1) // xp_per_route_fight if xp_per_route_fight else 0
        rem_slow = max(0, need_slow - boss_xp)
        fights_slow = (rem_slow + xp_per_route_fight - 1) // xp_per_route_fight if xp_per_route_fight else 0

        rows.append({
            "region": REGION_NAMES[r],
            "lv_from": prev_lv,
            "lv_to": end_lv,
            "need_fast": need_fast,
            "need_med": need_med,
            "need_slow": need_slow,
            "boss_xp": boss_xp,
            "rem_med": rem_med,
            "fights_med": fights_med,
            "days_auto_med": round(fights_med / 12.0, 1),
            "days_regen_med": round(fights_med / 24.0, 1),
            "fights_slow": fights_slow,
            "days_auto_slow": round(fights_slow / 12.0, 1),
        })
        prev_lv = end_lv

    # Extra gap: 95 -> 100 for Lv 100 Finals
    extra_95_100 = {
        "fast": xp_for_level(XPC_FAST, 100) - xp_for_level(XPC_FAST, 95),
        "med": xp_for_level(XPC_MEDIUM, 100) - xp_for_level(XPC_MEDIUM, 95),
        "slow": xp_for_level(XPC_SLOW, 100) - xp_for_level(XPC_SLOW, 95),
        "fights_med": (xp_for_level(XPC_MEDIUM, 100) - xp_for_level(XPC_MEDIUM, 95)) // (9 * 97),
        "fights_slow": (xp_for_level(XPC_SLOW, 100) - xp_for_level(XPC_SLOW, 95)) // (9 * 97),
    }
    return {"regions": rows, "extra_95_100": extra_95_100}


def analyze_move_swaps(gd: GameData) -> List[Dict]:
    """Experimentos pareados com semente identica trocando 1 golpe ou 1 integrante."""
    results = []

    def run_paired(
        label: str,
        region: int,
        fight_idx: int,
        player_lv: int,
        base_dexes: List[int],
        base_moves: List[List[int] | None],
        swap_dexes: List[int],
        swap_moves: List[List[int] | None],
        override_foe_lv: int | None = None,
        n_seeds: int = 200,
        held_list: List[int] | None = None,
    ) -> Dict:
        rivals, fl, is_league, champ_reg = build_rival_team(gd, region, fight_idx, override_foe_lv)
        team_a: List[Athlete] = []
        team_b: List[Athlete] = []
        for k in range(3):
            hl = held_list[k] if held_list else 0
            a = Athlete(dex=base_dexes[k], tr_atk=player_lv // 2, tr_def=player_lv // 2, tr_spe=player_lv // 2, held=hl)
            apply_moves(gd, a, player_lv, base_moves[k])
            team_a.append(a)

            b = Athlete(dex=swap_dexes[k], tr_atk=player_lv // 2, tr_def=player_lv // 2, tr_spe=player_lv // 2, held=hl)
            apply_moves(gd, b, player_lv, swap_moves[k])
            team_b.append(b)

        w_a = w_b = 0
        turns_a = turns_b = 0
        hp_a = hp_b = 0.0
        example_flip = None
        for s in range(n_seeds):
            seed = idle_hash(FIXED_SEED ^ 0xABCD0000 ^ (region * 97) ^ (fight_idx * 13) ^ s)
            st_a = battle_init(gd, (team_a, rivals), ([player_lv] * 3, fl), seed, None, BW_NONE, True, champ_reg, [40, 0, 0])
            res_a = battle_run(gd, st_a)
            st_b = battle_init(gd, (team_b, rivals), ([player_lv] * 3, fl), seed, None, BW_NONE, True, champ_reg, [40, 0, 0])
            res_b = battle_run(gd, st_b)
            w_a += (res_a == 0)
            w_b += (res_b == 0)
            turns_a += st_a.turn
            turns_b += st_b.turn
            hp_a += sum(100.0 * m.hp / m.max_hp for m in st_a.side[0].mon) / 3.0
            hp_b += sum(100.0 * m.hp / m.max_hp for m in st_b.side[0].mon) / 3.0
            if example_flip is None and res_a == 1 and res_b == 0:
                example_flip = seed

        return {
            "experiment": label,
            "before_wr": round(100.0 * w_a / n_seeds, 1),
            "after_wr": round(100.0 * w_b / n_seeds, 1),
            "delta_pp": round(100.0 * (w_b - w_a) / n_seeds, 1),
            "before_turns": round(turns_a / n_seeds, 2),
            "after_turns": round(turns_b / n_seeds, 2),
            "before_hp": round(hp_a / n_seeds, 1),
            "after_hp": round(hp_b / n_seeds, 1),
            "flip_seed": hex(example_flip) if example_flip is not None else "-",
        }

    # Find move indices by English name (1-indexed for apply_moves)
    mv_id = {m.name_en.lower(): m.idx + 1 for m in gd.moves}

    # 1. R1/G1 Brock (Nv8): Bulbasaur (#1) Tackle -> Vine Whip (F10-I, id>=162)
    results.append(
        run_paired(
            "R1/G1 Brock (Nv8): Bulbasaur [1,16,25] — Tackle -> Vine Whip (F10-I)",
            0, 0, 8,
            [1, 16, 25], [[mv_id["tackle"], 0, 0, 0], None, None],
            [1, 16, 25], [[mv_id["vine whip"], 0, 0, 0], None, None],
        )
    )
    # 2. R1/G1 Brock (Nv10): Mankey (#56) Tackle -> Rock Smash
    results.append(
        run_paired(
            "R1/G1 Brock (Nv10): Mankey [4,16,56] — Tackle -> Rock Smash",
            0, 0, 10,
            [4, 16, 56], [None, None, [mv_id["tackle"], 0, 0, 0]],
            [4, 16, 56], [None, None, [mv_id["rock smash"], 0, 0, 0]],
        )
    )
    # 3. R1/G1 Brock (Nv10): Troca de 1 integrante (Rattata #19 -> Squirtle #7)
    results.append(
        run_paired(
            "R1/G1 Brock (Nv10): Troca de integrante [4,16,19] -> [4,16,7] (Rattata -> Squirtle)",
            0, 0, 10,
            [4, 16, 19], [None, None, None],
            [4, 16, 7], [None, None, None],
        )
    )
    # 4. R8/G8 Raihan (Nv82): Gyarados (#130) Hydro Pump -> Waterfall (F10-I fisico)
    results.append(
        run_paired(
            "R8/G8 Raihan (Nv82): Gyarados [130,59,135] — Hydro Pump -> Waterfall (F10-I)",
            7, 7, 82,
            [130, 59, 135], [[mv_id["hydro pump"], mv_id["crunch"], mv_id["iron head"], 0], None, None],
            [130, 59, 135], [[mv_id["waterfall"], mv_id["crunch"], mv_id["iron head"], 0], None, None],
        )
    )
    # 5. R8/G8 Raihan (Nv82): Gyarados (#130) Crunch -> Dragon Rush (cobertura Dragao)
    results.append(
        run_paired(
            "R8/G8 Raihan (Nv82): Gyarados [130,59,135] — Crunch -> Dragon Rush",
            7, 7, 82,
            [130, 59, 135], [[mv_id["waterfall"], mv_id["crunch"], mv_id["iron head"], 0], None, None],
            [130, 59, 135], [[mv_id["waterfall"], mv_id["dragon rush"], mv_id["iron head"], 0], None, None],
        )
    )
    # 6. R9/G4 Kofu (Nv86): Luxray (#405) Tackle -> Discharge
    results.append(
        run_paired(
            "R9/G4 Kofu (Nv86): Luxray [59,131,405] — Tackle -> Discharge",
            8, 3, 86,
            [59, 131, 405], [None, None, [mv_id["bite"], mv_id["crunch"], mv_id["tackle"], 0]],
            [59, 131, 405], [None, None, [mv_id["bite"], mv_id["crunch"], mv_id["discharge"], 0]],
        )
    )
    # 7. R9/G4 Kofu (Nv86): Luxray (#405) Bite -> Wild Charge (F10-I)
    results.append(
        run_paired(
            "R9/G4 Kofu (Nv86): Luxray [59,131,405] — Bite -> Wild Charge (F10-I)",
            8, 3, 86,
            [59, 131, 405], [None, None, [mv_id["bite"], mv_id["crunch"], mv_id["tackle"], 0]],
            [59, 131, 405], [None, None, [mv_id["wild charge"], mv_id["crunch"], mv_id["tackle"], 0]],
        )
    )
    # 8. Final Paldea Geeta (Lv100 Spec): Golduck (#55) Confusion -> Hydro Pump
    results.append(
        run_paired(
            "Final Paldea Geeta (Lv100): Golduck [18,26,55] — Confusion -> Hydro Pump",
            8, 12, 100,
            [18, 26, 55], [[mv_id["wing attack"], mv_id["quick attack"], 0, 0], [mv_id["thunderbolt"], mv_id["quick attack"], 0, 0], [mv_id["confusion"], mv_id["scratch"], 0, 0]],
            [18, 26, 55], [[mv_id["wing attack"], mv_id["quick attack"], 0, 0], [mv_id["thunderbolt"], mv_id["quick attack"], 0, 0], [mv_id["hydro pump"], mv_id["scratch"], 0, 0]],
            override_foe_lv=100,
        )
    )
    # 9. Final Paldea Geeta (Lv100 Spec): Garchomp (#445) Take Down -> Bulldoze
    results.append(
        run_paired(
            "Final Paldea Geeta (Lv100): Garchomp [18,26,445] — Take Down -> Bulldoze",
            8, 12, 100,
            [18, 26, 445], [None, None, [mv_id["dragon claw"], mv_id["crunch"], mv_id["take down"], 0]],
            [18, 26, 445], [None, None, [mv_id["dragon claw"], mv_id["crunch"], mv_id["bulldoze"], 0]],
            override_foe_lv=100,
        )
    )
    # 10. Final Paldea Geeta (Lv100 Spec): Troca 1 integrante (Blastoise #9 -> Excadrill #530)
    results.append(
        run_paired(
            "Final Paldea Geeta (Lv100): Troca de integrante [130,445,9] -> [130,445,530]",
            8, 12, 100,
            [130, 445, 9], [None, None, None],
            [130, 445, 530], [None, None, None],
            override_foe_lv=100,
        )
    )
    return results


def trace_ai_decision(gd: GameData) -> List[Dict]:
    """Mostra a decisao exata da IA no Turno 1 ao trocar 1 golpe (antes vs depois)."""
    from engine import battle_choose, battle_estimate_damage
    mv_id = {m.name_en.lower(): m.idx + 1 for m in gd.moves}
    traces = []

    def inspect_actor(label: str, r: int, f: int, plv: int, dxs: List[int], actor_slot: int, mv_a: List[int], mv_b: List[int], ov: int | None = None) -> Dict:
        is_lg = f >= 8
        m_idx = f - 8
        leader = gd.league[r][m_idx] if is_lg else gd.gyms[r][f]
        fl = [prog_slot_level(ov or leader.fixed_level, k, is_lg) for k in range(3)]
        diff = (r * 8 + 8 + m_idx) if is_lg else (r * 8 + f)
        rv = [
            make_cup_rival(gd, r, m_idx, k, leader.team[k], fl[k]) if is_lg
            else make_gym_rival(gd, r, f, k, leader.team[k], diff, fl[k])
            for k in range(3)
        ]
        out = {}
        for tag, mvs in [("before", mv_a), ("after", mv_b)]:
            team = []
            for k in range(3):
                a = Athlete(dex=dxs[k], tr_atk=plv // 2, tr_def=plv // 2, tr_spe=plv // 2)
                apply_moves(gd, a, plv, mvs if k == actor_slot else None)
                team.append(a)
            st = battle_init(gd, (team, rv), ([plv] * 3, fl), FIXED_SEED, None, BW_NONE, True, r if (is_lg and m_idx == 4) else -1, [40, 0, 0])
            st.turn = 1
            act = battle_choose(gd, st, actor_slot)
            mon = st.side[0].mon[actor_slot]
            mon.move = act.move
            est = battle_estimate_damage(gd, st, mon, act.target)
            tgt_sp = gd.species[st.side[1].mon[act.target - 3].dex].name
            out[tag] = {
                "move": gd.moves[act.move].name_pt if act.move < gd.bmove_count else "Padrao",
                "target": f"Rival #{act.target - 2} ({tgt_sp})",
                "est_dmg": est,
            }
        return {"label": label, **out}

    traces.append(
        inspect_actor(
            "Garchomp vs Geeta Lv100 (Take Down -> Bulldoze)",
            8, 12, 100, [18, 26, 445], 2,
            [mv_id["dragon claw"], mv_id["crunch"], mv_id["take down"], 0],
            [mv_id["dragon claw"], mv_id["crunch"], mv_id["bulldoze"], 0],
            ov=100,
        )
    )
    traces.append(
        inspect_actor(
            "Mankey vs Brock Lv10 (Tackle -> Rock Smash)",
            0, 0, 10, [4, 16, 56], 2,
            [mv_id["tackle"], 0, 0, 0],
            [mv_id["rock smash"], 0, 0, 0],
        )
    )
    return traces


def write_matrix_doc(gd: GameData, mods_sha: str, matrix: Dict, sim_rows: List[Dict]) -> str:
    """Gera docs/matriz-72-ginasios-finais.md com todos os 72 ginasios, 45 lutas da Liga e Finais Lv100."""
    sim_map = {(r["region_idx"], r["fight_idx"]): r for r in sim_rows}
    lines: List[str] = [
        "# Matriz Completa: 72 Ginásios, Liga (45 lutas) e Finais Nível 100",
        "",
        f"> Gerado automaticamente por [`tools/balance/simulate.py`](../tools/balance/simulate.py) a partir dos cabeçalhos de `origin/mods` (`{mods_sha[:12]}`), semente fixa `{FIXED_SEED}`.",
        "> Registra exatamente o que está no código atual (`progress.h`, `gyms.h`, `gyms_plans.h`, `battle_rival.h`), incluindo os golpes efetivos após `rivalApplyPlan` e a comparação com a curva/finais Lv 100 da spec.",
        "",
        "## Resumo de lacunas e divergências estruturais detectadas",
        "",
        f"- **Cobertura de dados:** todas as 9 regiões possuem 8 ginásios (72), 4 membros do Alto Comando + 1 Campeão (45), 117 entradas em `RIVAL_PLANS` e 9 fases de Campeão (`CHAMPION_PHASES`). Nenhuma região está sem dados.",
        "- **Lacuna Finais Nível 100 (`progress.h`):** no código atual (`5654f4b`), Paldea G8 (Grusha) está em **Nv 89** e a Liga de Paldea em **90, 91, 92, 93, 95** — **nenhum chefe ou final está no Nv 100** como pede a spec.",
        f"- **Golpes podados por `nivel_ref` (`rivalApplyPlan`):** `gym_plans.py` montou os planos no nível `min(100, 30 + dificuldade)`, mas `PROG_LEVEL` é menor que isso nas primeiras regiões. Resultado: **{len(matrix['stripped_events'])} Pokémon** perdem golpes planejados e caem no fallback automático de `battleAutoMoves`.",
        "- **Liga mais frágil que Ginásio 8 (`menuCupRival`):** a Elite/Campeão usa `gene=90` e `tr=0`, enquanto Ginásios usam `gene=100..110` e `tr=5..22`.",
        "",
    ]

    for r in range(9):
        lines.append(f"## {r + 1}. {REGION_NAMES[r]}")
        lines.append("")
        lines.append("| Luta | Líder | Tema | Nv Atual (`PROG`) | Nv Spec | Slots (Nv) | Gene/Tr | Time (Espécie, Golpes Efetivos em Luta, Item, Baga, Passiva) | WR Comum | WR Otim. |")
        lines.append("|---|---|---|---|---|---|---|---|---:|---:|")
        for e in matrix["entries"]:
            if e["region_idx"] != r:
                continue
            sr = sim_map[(r, e["fight_idx"])]
            slots_lv = "/".join(str(m["lv"]) for m in e["team"])
            spec_s = str(e["spec_lv"]) if e["spec_lv"] is not None else "—"
            team_parts = []
            for idx_m, m in enumerate(e["team"], 1):
                mvs = ", ".join(m["moves"])
                note = f" *(podado: {', '.join(m['dropped'])})*" if m["dropped"] else ""
                team_parts.append(
                    f"**#{m['dex']} {m['name']}** ({m['types']}) [{mvs}]{note} · {m['held']} · {m['kit']} · {m['passive']}"
                )
            team_str = " <br> ".join(team_parts)
            lines.append(
                f"| {e['label']} | {e['name']} | {e['theme']} | {e['prog_lv']} | {spec_s} | {slots_lv} | g{e['gene']}/tr{e['train']} | {team_str} | {sr['common']['win_pct']:.1f}% | {sr['optimized']['win_pct']:.1f}% |"
            )
        cp = gd.champion_phases[r]
        champ = gd.league[r][4]
        ace_name = gd.species[champ.team[cp.slot]].name
        st_names = ["Atq", "Def", "AtqE", "DefE", "Vel"]
        st_str = ", ".join(f"+{cp.stage[i]} {st_names[i]}" for i in range(5) if cp.stage[i])
        mv_str = f"{gd.moves[cp.from_mv - 1].name_pt if cp.from_mv else 'mais fraco'} -> {gd.moves[cp.to_mv - 1].name_pt}" if cp.to_mv else ""
        parts = [x for x in [mv_str, f"Cura {cp.heal}%" if cp.heal else "", f"Terreno {cp.terrain}" if cp.terrain else "", st_str] if x]
        lines.append("")
        lines.append(f"**Fase 2 do Campeão ({champ.name}, ás #{champ.team[cp.slot]} {ace_name} no posto {cp.slot + 1}):** {' · '.join(parts)}.")
        lines.append("")

    lines.extend([
        "## 10. Finais Nível 100 (Paldea — Spec vs Atual)",
        "",
        "Comparação dos 5 membros da Liga de Paldea no `PROG_LEVEL` atual (90–95) vs no cenário da Spec (todos no **Nv 100**). Nota: no Nv 100 nenhum golpe do plano é podado.",
        "",
        "| Luta | Líder | Nv Atual | Nv Spec | Time e Golpes Efetivos no Nv 100 |",
        "|---|---|---:|---:|---|",
    ])
    for fl in matrix["finals_lv100"]:
        t_str = " <br> ".join(f"**{m['species']}**: {', '.join(m['moves'])}" for m in fl["lv100_moves"])
        lines.append(f"| {fl['label']} | {fl['name']} | {fl['prog_lv']} | 100 | {t_str} |")
    lines.append("")

    out_path = os.path.join(gd.root, "docs", "matriz-72-ginasios-finais.md")
    with open(out_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    return out_path


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--write-docs", action="store_true", help="Escreve relatorios em docs/")
    args = parser.parse_args()

    gd = load_game_data()
    mods_sha = subprocess.check_output(["git", "rev-parse", "origin/mods"], cwd=gd.root, text=True).strip()

    print(f"=== TamaPoke Balance Study (origin/mods={mods_sha[:12]}, seed={FIXED_SEED}) ===")
    matrix = analyze_matrix_and_gaps(gd)
    print(f"Matrix: {len(matrix['entries'])} fights (72 gyms + 45 league). Stripped-plan cases: {len(matrix['stripped_events'])}")

    dmg_cases = analyze_damage_reference(gd)
    print("\n--- Damage Reference Cases (TamaPoke vs Gen3/Smogon) ---")
    for c in dmg_cases:
        print(f"  {c['case']}: Tama={c['tama_range']} | Gen3={c['gen3_range']} | ratio={c['ratio_max']}x")

    grind = analyze_grind(gd)
    print("\n--- Grind / XP per Region ---")
    for r in grind["regions"]:
        print(f"  {r['region']:7s} Lv{r['lv_from']:2d}->{r['lv_to']:2d} | MedXP={r['need_med']:7d} | BossXP={r['boss_xp']:6d} | RouteFights(Med)={r['fights_med']:3d} ({r['days_auto_med']}d auto)")
    print(f"  Extra Lv95->100: Med={grind['extra_95_100']['med']} (~{grind['extra_95_100']['fights_med']} fights), Slow={grind['extra_95_100']['slow']} (~{grind['extra_95_100']['fights_slow']} fights)")

    print("\n--- Simulating 117 Bosses across 4 Player Archetypes (player_lv == boss_lv) ---")
    sim_rows = []
    for r in range(9):
        for f in range(13):
            leader = gd.league[r][f - 8] if f >= 8 else gd.gyms[r][f]
            lv = leader.fixed_level
            row = {
                "region": REGION_NAMES[r],
                "region_idx": r,
                "fight_idx": f,
                "label": "C" if f == 12 else (f"E{f-7}" if f >= 8 else f"G{f+1}"),
                "name": leader.name,
                "lv": lv,
            }
            for arch, nt, ns in [("common", 12, 4), ("low_iv", 12, 4), ("unprepared", 8, 4), ("optimized", 8, 4)]:
                row[arch] = simulate_fight(gd, r, f, arch, lv, n_teams=nt, n_seeds=ns)
            sim_rows.append(row)

    # Regional summaries
    print("  Region  | Gyms(Com/Low/Unp/Opt)        | League(Com/Low/Unp/Opt)")
    for r in range(9):
        g_rows = [x for x in sim_rows if x["region_idx"] == r and x["fight_idx"] < 8]
        l_rows = [x for x in sim_rows if x["region_idx"] == r and x["fight_idx"] >= 8]
        g_avg = [sum(x[a]["win_pct"] for x in g_rows) / 8.0 for a in ("common", "low_iv", "unprepared", "optimized")]
        l_avg = [sum(x[a]["win_pct"] for x in l_rows) / 5.0 for a in ("common", "low_iv", "unprepared", "optimized")]
        print(f"  {REGION_NAMES[r]:7s} | {g_avg[0]:5.1f}/{g_avg[1]:5.1f}/{g_avg[2]:5.1f}/{g_avg[3]:5.1f}% | {l_avg[0]:5.1f}/{l_avg[1]:5.1f}/{l_avg[2]:5.1f}/{l_avg[3]:5.1f}%")

    # Finals Lv100 & Cup series
    finals_sim = []
    for p_lv in (90, 95, 100):
        for arch in ("common", "low_iv", "unprepared", "optimized"):
            res_prog = simulate_fight(gd, 8, 12, arch, p_lv, n_teams=20, n_seeds=5, override_foe_lv=None)
            res_100 = simulate_fight(gd, 8, 12, arch, p_lv, n_teams=20, n_seeds=5, override_foe_lv=100)
            finals_sim.append({
                "player_lv": p_lv,
                "arch": arch,
                "geeta_lv95_wr": round(res_prog["win_pct"], 1),
                "geeta_lv100_wr": round(res_100["win_pct"], 1),
                "geeta_lv100_turns": round(res_100["avg_turns"], 2),
                "geeta_lv100_hp": round(res_100["avg_hp_pct"], 1),
            })
    print("\n--- Finals Paldea (Geeta Nv95 atual vs Nv100 Spec) ---")
    for fs in finals_sim:
        print(f"  Player Lv{fs['player_lv']:3d} {fs['arch']:10s}: Geeta95={fs['geeta_lv95_wr']:5.1f}% | Geeta100={fs['geeta_lv100_wr']:5.1f}% (turns={fs['geeta_lv100_turns']}, hp={fs['geeta_lv100_hp']}%)")

    cup_series = []
    for lv_mode, ov100, plv in [("Paldea Atual (90-95)", False, 95), ("Paldea Finais Lv100", True, 100)]:
        for carry in (False, True):
            for arch in ("low_iv", "common", "optimized"):
                cs = simulate_cup_series(gd, 8, plv, arch, carry_hp=carry, override_lv100=ov100, n_trials=100)
                cup_series.append({"mode": lv_mode, "carry_hp": carry, "arch": arch, **cs})
    print("\n--- Cup 5-Fight Series (Heal vs Carry HP) ---")
    for cs in cup_series:
        print(f"  {cs['mode']:22s} | carry={str(cs['carry_hp']):5s} | {cs['arch']:9s} | series_win={cs['series_win_pct']:5.1f}% | avg_wins={cs['avg_fights_won']:.2f}/5")

    swaps = analyze_move_swaps(gd)
    print("\n--- Paired Move-Swap & Member-Swap Experiments ---")
    for sw in swaps:
        print(f"  {sw['experiment']}: {sw['before_wr']}% -> {sw['after_wr']}% ({sw['delta_pp']:+.1f} pp), turns {sw['before_turns']}->{sw['after_turns']}, flip_seed={sw['flip_seed']}")

    traces = trace_ai_decision(gd)
    print("\n--- Turn-1 AI Decision Traces (Before -> After Swap) ---")
    for tr in traces:
        print(f"  {tr['label']}: {tr['before']['move']} -> {tr['before']['target']} (est {tr['before']['est_dmg']})  ==>  {tr['after']['move']} -> {tr['after']['target']} (est {tr['after']['est_dmg']})")

    if args.write_docs:
        mat_path = write_matrix_doc(gd, mods_sha, matrix, sim_rows)
        print(f"\nWrote matrix doc to {mat_path}")
        out_json = os.path.join(os.path.dirname(__file__), "results.json")
        with open(out_json, "w", encoding="utf-8") as f:
            json.dump(
                {
                    "mods_sha": mods_sha,
                    "seed": FIXED_SEED,
                    "matrix": matrix,
                    "damage_cases": dmg_cases,
                    "grind": grind,
                    "boss_sims": sim_rows,
                    "finals_sim": finals_sim,
                    "cup_series": cup_series,
                    "move_swaps": swaps,
                    "ai_traces": traces,
                },
                f,
                ensure_ascii=False,
                indent=2,
            )
        print(f"Saved JSON to {out_json}")


if __name__ == "__main__":
    main()
