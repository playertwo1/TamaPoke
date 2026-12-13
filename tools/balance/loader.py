#!/usr/bin/env python3
"""Carregador dos dados reais do TamaPoke a partir dos cabecalhos C++ do repositorio.

Nao duplica tabelas: le diretamente de gyms.h, gyms_plans.h, progress.h, xp.h,
battle_data.h, battle_moves.h, dex.h, regions.h, energy.h, routes_cat.h e
test/battle_moves_en.h.
"""
from __future__ import annotations

import os
import re
from dataclasses import dataclass
from typing import Dict, List, Tuple


TYPES = [
    "normal", "fire", "water", "grass", "electric", "ice", "fighting", "poison",
    "ground", "flying", "psychic", "bug", "rock", "ghost", "dragon", "dark",
    "steel", "fairy",
]
TYPES_PT = [
    "Normal", "Fogo", "Água", "Planta", "Elétrico", "Gelo", "Lutador", "Veneno",
    "Terra", "Voador", "Psíquico", "Inseto", "Pedra", "Fantasma", "Dragão",
    "Sombrio", "Aço", "Fada",
]
NO_TYPE = 31

REGION_NAMES = [
    "Kanto", "Johto", "Hoenn", "Sinnoh", "Unova", "Kalos", "Alola", "Galar", "Paldea",
]

HELD_NAMES = {
    0: "Nenhum",
    1: "Faixa de Poder",
    2: "Faixa Focal",
    3: "Sobras",
    4: "Placa de Fogo",
    5: "Placa de Água",
    6: "Placa de Planta",
    7: "Placa Elétrica",
    8: "Colete Sólido",
    9: "Colete Especial",
    10: "Sombrinha",
    11: "Cristal",
    12: "Capa Chuva",
    13: "Capa Sol",
    14: "Capa Neve",
    15: "Capa Temp.",
}

KIT_BERRY_NAMES = {
    1: "Baga de Cura",
    2: "Baga Antiestado",
    4: "Ataque X",
    8: "Baga Resist. Fogo",
    16: "Baga Resist. Água",
    32: "Baga Resist. Planta",
}

EFF_NAMES = {
    0: "Mão Amiga",
    1: "Treino",
    2: "Pulso de Cura",
    3: "Orvalho",
    4: "Chamariz",
    5: "Barreira",
    6: "Vento Favorável",
    7: "Sala Estranha",
    8: "Susto",
    9: "Intimidar",
    10: "Robustez",
    11: "Arrogância (Moxie)",
    12: "Proteger",
    13: "Chuva",
    14: "Sol",
    15: "Neve",
    16: "Afiar",
    17: "Recuperar",
    18: "Provocar",
    19: "Charme",
    20: "Invocador",
    21: "Potência",
    22: "Regenerar",
    23: "Armadura",
    24: "Veneno",
    25: "Queimadura",
    26: "Paralisia",
    27: "Sono",
    28: "Congelamento",
    29: "Contágio",
    31: "Terreno Elétrico",
    32: "Terreno Relvado",
    33: "Terreno Névoa",
    34: "Terreno Psíquico",
    255: "Nenhum",
}

TYPE_ENUM = {f"TY_{t.upper()}": i for i, t in enumerate(TYPES)}
TYPE_ENUM["0xFF"] = 0xFF

RARITY_MAP = {"R_EVO": 0, "R_COMUN": 1, "R_RARO": 2, "R_LEGENDARIO": 3, "R_NONE": 4}


@dataclass(frozen=True)
class MoveData:
    idx: int
    type_id: int
    cat: int  # 0=phys, 1=spec, 2=status
    power: int
    acc: int
    pp: int
    prio: int
    eff: int
    fl: int
    name_pt: str
    name_en: str


@dataclass(frozen=True)
class SpeciesData:
    dex: int
    name: str
    base: Tuple[int, int, int, int, int, int]  # HP, Atk, Def, SpA, SpD, Spe
    type1: int
    type2: int
    support_raw: int
    passive_raw: int
    skill_mask: int
    evolves_to: int
    evolve_level: int
    rarity: int
    biome: int


@dataclass(frozen=True)
class RivalPlanData:
    moves: Tuple[int, int, int, int]  # 1-indexed into BMOVES, 0 = empty
    passive: int
    held: int
    kit: int


@dataclass(frozen=True)
class ChampionPhaseData:
    slot: int
    from_mv: int
    to_mv: int
    heal: int
    wx: int
    terrain: int
    stage: Tuple[int, int, int, int, int]


@dataclass(frozen=True)
class GymLeaderData:
    region: int
    slot_idx: int  # 0..7 gym, 8..12 league
    is_league: bool
    name: str
    type_id: int
    team: Tuple[int, int, int]
    city: str
    badge: str
    fixed_level: int


class GameData:
    def __init__(self, root: str):
        self.root = root
        self._load_battle_data()
        self._load_dex()
        self._load_moves()
        self._load_regions()
        self._load_progress()
        self._load_gyms()
        self._load_plans()

    def _read(self, rel: str) -> str:
        with open(os.path.join(self.root, rel), encoding="utf-8") as f:
            return f.read()

    @staticmethod
    def _block(name_re: str, txt: str) -> str:
        m = re.search(name_re + r"[^{]*\{(.*?)\n\};", txt, re.S)
        if not m:
            raise ValueError(f"Bloco nao encontrado: {name_re}")
        return m.group(1)

    def _load_battle_data(self) -> None:
        bd = self._read("battle_data.h")
        self.battle_count = int(re.search(r"#define BATTLE_COUNT (\d+)", bd).group(1))
        tbl = self._block(r"BATTLE_TBL\[BATTLE_COUNT \+ 1\]", bd)
        rows = re.findall(
            r"\{\s*\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\},\s*(\d+),\s*(\d+)\s*\}",
            tbl,
        )
        assert len(rows) == self.battle_count + 1
        self._battle_raw = [tuple(map(int, r)) for r in rows]

        chart_blk = self._block(r"TYPE_CHART\[18\]\[18\]", bd)
        self.type_chart = [
            list(map(int, re.findall(r"\d+", ln)))
            for ln in chart_blk.splitlines()
            if "{" in ln
        ]
        assert len(self.type_chart) == 18 and all(len(r) == 18 for r in self.type_chart)

        tds_blk = self._block(r"TYPE_DEFAULT_SUPPORT\[18\]", bd)
        self.type_default_support = list(map(int, re.findall(r"\d+", tds_blk)))
        assert len(self.type_default_support) == 18

        wx_dex_blk = self._block(r"BATTLE_WX_DEX\[12\]", bd)
        wx_kind_blk = self._block(r"BATTLE_WX_KIND\[12\]", bd)
        wx_dex = list(map(int, re.findall(r"\d+", wx_dex_blk)))
        wx_kind = list(map(int, re.findall(r"\d+", wx_kind_blk)))
        self.wx_ability_map: Dict[int, int] = dict(zip(wx_dex, wx_kind))

        sm_blk = self._block(r"BATTLE_SKILL_MASK\[BATTLE_COUNT \+ 1\]", bd)
        self.skill_mask = [
            int(x) for x in re.findall(r"^\s*(\d+),", sm_blk, re.M)
        ]
        assert len(self.skill_mask) == self.battle_count + 1

    def _load_dex(self) -> None:
        dx = self._read("dex.h")
        self.dex_count = int(re.search(r"#define DEX_COUNT (\d+)", dx).group(1))
        tbl = self._block(r"DEX_TBL\[DEX_COUNT \+ 1\]", dx)
        rows = re.findall(
            r'\{\s*"([^"]*)",\s*(\d+),\s*(\d+),\s*(R_\w+|\d+),\s*0x[0-9A-Fa-f]+,\s*\d+,\s*\d+,\s*\d+,\s*\d+,\s*(\d+)\s*\}',
            tbl,
        )
        assert len(rows) == self.dex_count + 1
        self.species: List[SpeciesData] = []
        for idx, (nm, evo_to, evo_lv, rar, biome) in enumerate(rows):
            r = self._battle_raw[idx]
            lo, hi = r[6], r[7]
            t1 = lo & 31
            t2 = (lo >> 5) | ((hi & 3) << 3)
            sup_code = (hi >> 2) & 15
            sup_raw = 255 if sup_code == 15 else sup_code
            pas_code = hi >> 6
            pas_raw = 255 if pas_code == 3 else (9 + pas_code)
            rar_val = RARITY_MAP[rar] if rar in RARITY_MAP else int(rar)
            self.species.append(
                SpeciesData(
                    dex=idx,
                    name=nm,
                    base=r[:6],
                    type1=t1,
                    type2=t2,
                    support_raw=sup_raw,
                    passive_raw=pas_raw,
                    skill_mask=self.skill_mask[idx],
                    evolves_to=int(evo_to),
                    evolve_level=int(evo_lv),
                    rarity=rar_val,
                    biome=int(biome),
                )
            )
        # Precompute base rarity of evolutionary line (prevForm chain)
        prev_of: Dict[int, int] = {}
        for sp in self.species[1:]:
            if sp.evolves_to:
                prev_of[sp.evolves_to] = sp.dex
        br_blk = re.search(r"DEX_BRANCHES\[\d+\]\s*=\s*\{(.*?)\};", dx, re.S)
        if br_blk:
            for fr, to in re.findall(r"\{\s*(\d+),\s*(\d+)", br_blk.group(1)):
                prev_of.setdefault(int(to), int(fr))
        self.base_rarity: Dict[int, int] = {}
        for sp in self.species[1:]:
            cur = sp.dex
            seen = set()
            while cur in prev_of and cur not in seen:
                seen.add(cur)
                cur = prev_of[cur]
            self.base_rarity[sp.dex] = self.species[cur].rarity

    def _load_moves(self) -> None:
        bm = self._read("battle_moves.h")
        bm_en = self._read(os.path.join("test", "battle_moves_en.h"))
        self.bmove_count = int(re.search(r"#define BMOVE_COUNT (\d+)", bm).group(1))
        self.bmove_legacy = 162
        rows = re.findall(
            r"^\s*\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(\d+),\s*(\d+)\s*\},",
            bm,
            re.M,
        )
        assert len(rows) == self.bmove_count
        pt_blk = re.search(r"BMOVE_NAME_PT\[BMOVE_COUNT\][^{]*\{(.*?)\};", bm, re.S).group(1)
        en_blk = re.search(r"BMOVE_NAME_EN\[BMOVE_COUNT\][^{]*\{(.*?)\};", bm_en, re.S).group(1)
        names_pt = re.findall(r'"([^"]*)"', pt_blk)
        names_en = re.findall(r'"([^"]*)"', en_blk)
        assert len(names_pt) == len(names_en) == self.bmove_count
        self.moves: List[MoveData] = [
            MoveData(
                idx=i,
                type_id=int(r[0]),
                cat=int(r[1]),
                power=int(r[2]),
                acc=int(r[3]),
                pp=int(r[4]),
                prio=int(r[5]),
                eff=int(r[6]),
                fl=int(r[7]),
                name_pt=names_pt[i],
                name_en=names_en[i],
            )
            for i, r in enumerate(rows)
        ]

        start_blk = re.search(r"BLEARN_START\[BMOVE_SPECIES \+ 1\][^{]*\{(.*?)\};", bm, re.S).group(1)
        self.blearn_start = list(map(int, re.findall(r"\d+", start_blk)))
        learn_blk = re.search(r"BLEARN\[\d+\][^{]*\{(.*?)\};", bm, re.S).group(1)
        self.blearn = [(int(lv), int(mv)) for lv, mv in re.findall(r"\{(\d+),(\d+)\}", learn_blk)]
        assert len(self.blearn_start) == self.dex_count + 1
        assert self.blearn_start[-1] == len(self.blearn)

        bself_blk = re.search(r"BSELF\[24\][^{]*\{(.*?)\};", bm, re.S).group(1)
        self.bself: Dict[int, Tuple[int, int, int, int, int]] = {}
        for m_id, d0, d1, d2, d3, d4 in re.findall(
            r"\{\s*(\d+),\s*\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}\s*\}",
            bself_blk,
        ):
            self.bself[int(m_id)] = (int(d0), int(d1), int(d2), int(d3), int(d4))

        w_txt = self._read("battle_weight.h")
        w_blk = re.search(r"BATTLE_WEIGHT_HG\[DEX_COUNT \+ 1\][^{]*\{(.*?)\};", w_txt, re.S).group(1)
        self.weight_hg = list(map(int, re.findall(r"\d+", w_blk)))

    def _load_regions(self) -> None:
        rg = self._read("regions.h")
        blk = self._block(r"REGIONS\[REGION_COUNT\]", rg)
        self.regions: List[Tuple[int, int]] = [
            (int(a), int(b)) for a, b in re.findall(r"\{\s*(\d+),\s*(\d+)\s*\}", blk)
        ]
        assert len(self.regions) == 9

    def _load_progress(self) -> None:
        pr = self._read("progress.h")
        blk = self._block(r"PROG_LEVEL\[MENU_REGIONS\]\[PROG_FIGHTS\]", pr)
        self.prog_level: List[List[int]] = [
            list(map(int, re.findall(r"\d+", ln)))
            for ln in blk.splitlines()
            if "{" in ln
        ]
        assert len(self.prog_level) == 9 and all(len(r) == 13 for r in self.prog_level)

    def _load_gyms(self) -> None:
        gh = self._read("gyms.h")
        gyms_blk = self._block(r"GYMS\[9\]\[8\]", gh)
        gym_rows = re.findall(
            r'\{\s*\{\s*"([^"]*)",\s*(TY_\w+|0xFF),\s*\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}\s*\},\s*"([^"]*)",\s*"([^"]*)"\s*\}',
            gyms_blk,
        )
        assert len(gym_rows) == 72

        lg_blk = self._block(r"LEAGUE\[9\]\[5\]", gh)
        lg_rows = re.findall(
            r'\{\s*"([^"]*)",\s*(TY_\w+|0xFF),\s*\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}\s*\}',
            lg_blk,
        )
        assert len(lg_rows) == 45

        self.gyms: List[List[GymLeaderData]] = [[] for _ in range(9)]
        self.league: List[List[GymLeaderData]] = [[] for _ in range(9)]
        for idx, (nm, ty, d0, d1, d2, city, badge) in enumerate(gym_rows):
            r, g = divmod(idx, 8)
            self.gyms[r].append(
                GymLeaderData(
                    region=r, slot_idx=g, is_league=False, name=nm,
                    type_id=TYPE_ENUM[ty], team=(int(d0), int(d1), int(d2)),
                    city=city, badge=badge, fixed_level=self.prog_level[r][g],
                )
            )
        for idx, (nm, ty, d0, d1, d2) in enumerate(lg_rows):
            r, m = divmod(idx, 5)
            self.league[r].append(
                GymLeaderData(
                    region=r, slot_idx=8 + m, is_league=True, name=nm,
                    type_id=TYPE_ENUM[ty], team=(int(d0), int(d1), int(d2)),
                    city="", badge="", fixed_level=self.prog_level[r][8 + m],
                )
            )

    def _load_plans(self) -> None:
        gp = self._read("gyms_plans.h")
        rp_blk = self._block(r"RIVAL_PLANS\[9\]\[RIVAL_PLAN_SLOTS\]\[3\]", gp)
        mon_rows = re.findall(
            r"\{\s*\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\},\s*(\d+),\s*(\d+),\s*(\d+)\s*\}",
            rp_blk,
        )
        assert len(mon_rows) == 9 * 13 * 3
        self.rival_plans: List[List[List[RivalPlanData]]] = []
        idx = 0
        for r in range(9):
            reg_list = []
            for f in range(13):
                team_list = []
                for s in range(3):
                    m0, m1, m2, m3, pas, held, kit = map(int, mon_rows[idx])
                    idx += 1
                    team_list.append(
                        RivalPlanData(moves=(m0, m1, m2, m3), passive=pas, held=held, kit=kit)
                    )
                reg_list.append(team_list)
            self.rival_plans.append(reg_list)

        cp_blk = self._block(r"CHAMPION_PHASES\[CHAMPION_PHASE_COUNT\]", gp)
        cp_rows = re.findall(
            r"\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\}\s*\}",
            cp_blk,
        )
        assert len(cp_rows) == 9
        self.champion_phases = [
            ChampionPhaseData(
                slot=int(r[0]), from_mv=int(r[1]), to_mv=int(r[2]), heal=int(r[3]),
                wx=int(r[4]), terrain=int(r[5]),
                stage=(int(r[6]), int(r[7]), int(r[8]), int(r[9]), int(r[10])),
            )
            for r in cp_rows
        ]

        cm_blk = self._block(r"LEAGUE_CURATED_MOVES\[\]", gp)
        self.league_curated_moves = {
            (int(d), int(mv)) for d, mv in re.findall(r"\{\s*(\d+),\s*(\d+)\s*\}", cm_blk)
        }


def load_game_data(root: str | None = None) -> GameData:
    if root is None:
        root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
    return GameData(root)


if __name__ == "__main__":
    gd = load_game_data()
    print(f"Loaded: {gd.dex_count} species, {gd.bmove_count} moves, "
          f"{sum(len(r) for r in gd.gyms)} gyms, {sum(len(r) for r in gd.league)} league fights.")
