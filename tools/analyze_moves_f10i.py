#!/usr/bin/env python3
"""Analisa os 608 golpes faltantes (id < 10000 fora de moves_curated.json) e gera moves_effects_map.json."""

from __future__ import annotations

import csv
import io
import json
import urllib.request
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CSV_DIR = ROOT / "tools" / "downloads" / "pokeapi"
CURATED_PATH = ROOT / "tools" / "moves_curated.json"
OUT_PATH = ROOT / "tools" / "moves_effects_map.json"
POKEAPI_CSV_URL = "https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/{}.csv"

BUCKETS = (
    "immediate_damage",
    "immediate_support",
    "immediate_self_stage",
    "immediate_special_flag",
    "var_fixed_damage",
    "two_turn",
    "trap",
    "self_ko",
    "multi_special",
    "hazard",
    "substitute",
    "leech_seed",
    "protect",
    "control_status",
    "other_status",
)

# Conjuntos explícitos por slug para cobrir casos especiais e golpes Gen 8/9 sem move_meta.csv
PROTECT_SLUGS = {
    "protect", "detect", "endure", "quick-guard", "wide-guard", "spiky-shield",
    "kings-shield", "crafty-shield", "mat-block", "baneful-bunker", "obstruct",
    "silk-trap", "burning-bulwark", "max-guard",
}
SUBSTITUTE_SLUGS = {"substitute", "shed-tail"}
LEECH_SEED_SLUGS = {"leech-seed"}
HAZARD_SLUGS = {
    "spikes", "toxic-spikes", "stealth-rock", "sticky-web",
    "stone-axe", "ceaseless-edge", "g-max-stonesurge",
}
SELF_KO_SLUGS = {
    "self-destruct", "explosion", "memento", "healing-wish",
    "lunar-dance", "final-gambit", "misty-explosion",
}
TRAP_SLUGS = {
    "bind", "wrap", "fire-spin", "clamp", "whirlpool", "sand-tomb",
    "magma-storm", "infestation", "snap-trap", "thunder-cage",
    "spider-web", "mean-look", "block", "fairy-lock", "jaw-lock",
    "no-retreat", "anchor-shot", "spirit-shackle", "thousand-waves", "octolock",
}
TWO_TURN_SLUGS = {
    "razor-wind", "fly", "dig", "solar-beam", "solar-blade", "skull-bash",
    "sky-attack", "bounce", "dive", "shadow-force", "sky-drop",
    "freeze-shock", "ice-burn", "geomancy", "phantom-force", "meteor-beam",
    "electro-shot",
}
MULTI_SPECIAL_SLUGS = {
    "thrash", "petal-dance", "outrage", "raging-fury",
    "bide", "rollout", "ice-ball", "fury-cutter", "uproar", "echoed-voice",
    "triple-kick", "triple-axel", "beat-up", "population-bomb", "triple-dive",
    "water-shuriken", "dragon-darts", "surging-strikes", "scale-shot",
}
VAR_FIXED_DAMAGE_SLUGS = {
    "sonic-boom", "dragon-rage", "seismic-toss", "night-shade", "psywave",
    "super-fang", "natures-madness", "ruination", "endeavor", "guardian-of-alola",
    "guillotine", "horn-drill", "fissure", "sheer-cold",
    "counter", "mirror-coat", "metal-burst", "comeuppance",
    "low-kick", "grass-knot", "heavy-slam", "heat-crash",
    "gyro-ball", "electro-ball", "eruption", "water-spout", "dragon-energy",
    "flail", "reversal", "crush-grip", "wring-out", "hard-press",
    "punishment", "stored-power", "power-trip", "return", "frustration",
    "trump-card", "spit-up", "natural-gift", "fling", "magnitude", "present",
    "hidden-power", "last-respects", "rage-fist",
}
SPECIAL_FLAG_SLUGS = {
    # Recoil / Drain / Recharge / Self-stage on hit / 2-hit (BMF_*)
    "chloroblast", "headlong-rush", "spin-out", "make-it-rain", "armor-cannon",
    "torch-song", "aqua-step", "trailblaze", "psyshield-bash", "mystical-power",
    "esper-wing", "bitter-blade", "matcha-gotcha", "twin-beam",
}
SELF_STAGE_SLUGS = {
    "victory-dance", "shelter", "fillet-away", "tidy-up",
    "focus-energy", "belly-drum", "stockpile", "charge", "acupressure",
    "stuff-cheeks", "clangorous-soul", "extreme-evoboost",
}
SUPPORT_SLUGS = {
    "lunar-blessing", "take-heart", "chilly-reception", "snowscape", "dragon-cheer",
    "rain-dance", "sunny-day", "sandstorm", "hail",
    "electric-terrain", "grassy-terrain", "misty-terrain", "psychic-terrain",
    "light-screen", "reflect", "aurora-veil", "mist", "safeguard", "lucky-chant",
    "tailwind", "trick-room", "magic-room", "wonder-room", "gravity",
    "ion-deluge", "mud-sport", "water-sport",
    "aromatherapy", "heal-bell", "refresh", "helping-hand", "follow-me",
    "rage-powder", "spotlight", "after-you", "quash", "instruct",
    "coaching", "decorate", "aromatic-mist", "gear-up", "magnetic-flux",
    "flower-shield", "rototiller", "pollen-puff", "floral-healing", "purify",
    "strength-sap", "jungle-healing", "life-dew", "heal-pulse",
}
CONTROL_STATUS_SLUGS = {
    "spicy-extract", "taunt", "torment", "encore", "disable", "yawn",
    "embargo", "heal-block", "perish-song", "nightmare", "attract",
    "foresight", "odor-sleuth", "miracle-eye", "telekinesis", "tar-shot",
    "parting-shot", "venom-drench", "play-nice", "noble-roar", "tearful-look",
    "eerie-impulse", "confide", "baby-doll-eyes", "captivate",
}
OTHER_STATUS_SLUGS = {
    "power-shift", "revival-blessing", "doodle",
}


def opt_int(val: str | None) -> int | None:
    if val is None or val == "":
        return None
    return int(val)


def read_csv_rows(name: str) -> list[dict[str, str]]:
    path = CSV_DIR / f"{name}.csv"
    if path.exists():
        with path.open(encoding="utf-8", newline="") as fh:
            return list(csv.DictReader(fh))
    url = POKEAPI_CSV_URL.format(name)
    with urllib.request.urlopen(url, timeout=30) as resp:
        text = resp.read().decode("utf-8")
    return list(csv.DictReader(io.StringIO(text)))


def classify_bucket(move: dict) -> str:
    slug = move["slug"]
    dc = move["damage_class_id"]
    power = move["power"]
    cat = move["meta_category_id"]
    ail = move["ailment_id"]
    drain = move["drain"] or 0
    min_hits = move["min_hits"]
    max_hits = move["max_hits"]
    min_turns = move["min_turns"]
    max_turns = move["max_turns"]
    eff_id = move["effect_id"]
    stat_changes = move["stat_changes"]

    if slug in PROTECT_SLUGS or ail == 43:
        return "protect"
    if slug in SUBSTITUTE_SLUGS:
        return "substitute"
    if slug in LEECH_SEED_SLUGS or ail == 18:
        return "leech_seed"
    if slug in HAZARD_SLUGS:
        return "hazard"
    if slug in SELF_KO_SLUGS:
        return "self_ko"
    if slug in TRAP_SLUGS or ail == 8 or eff_id in (43, 107):
        return "trap"
    if slug in TWO_TURN_SLUGS:
        return "two_turn"
    if slug in MULTI_SPECIAL_SLUGS:
        return "multi_special"
    if slug in VAR_FIXED_DAMAGE_SLUGS or cat == 9:
        return "var_fixed_damage"

    # Damaging moves
    if dc in (2, 3):
        if slug in SPECIAL_FLAG_SLUGS:
            return "immediate_special_flag"
        # Recharge moves (e.g., hyper-beam, giga-impact, blast-burn, etc.)
        if eff_id == 81:
            return "immediate_special_flag"
        # Drain or recoil
        if drain != 0:
            return "immediate_special_flag"
        # Standard 2-hit or 2-5-hit
        if min_hits is not None or max_hits is not None:
            return "immediate_special_flag"
        # Damage + self stat change (cat == 7 damage-raise or eff_id 205/183/etc.)
        if cat == 7 or (stat_changes and eff_id in (205, 183, 219, 259, 331, 335, 443, 468)):
            return "immediate_special_flag"
        if power is None or power <= 1:
            return "var_fixed_damage"
        return "immediate_damage"

    # Status moves (dc == 1)
    if slug in SUPPORT_SLUGS or cat in (3, 10, 11):
        return "immediate_support"
    if slug in CONTROL_STATUS_SLUGS or cat in (1, 5):
        return "control_status"
    if slug in SELF_STAGE_SLUGS:
        return "immediate_self_stage"
    if slug in OTHER_STATUS_SLUGS:
        return "other_status"

    if cat == 2 or (stat_changes and move.get("_target_id") == 7):
        # net-good-stats or self stat_changes: target_id 7 = user (self), otherwise opponent
        if move.get("_target_id") == 7:
            return "immediate_self_stage"
        return "control_status"

    return "other_status"


def main() -> None:
    curated = json.loads(CURATED_PATH.read_text(encoding="utf-8"))
    curated_ids = {int(m["id"]) for m in curated}

    meta_by_id: dict[int, dict[str, str]] = {}
    for row in read_csv_rows("move_meta"):
        meta_by_id[int(row["move_id"])] = row

    stat_changes_by_id: dict[int, list[dict[str, int]]] = defaultdict(list)
    for row in read_csv_rows("move_meta_stat_changes"):
        stat_changes_by_id[int(row["move_id"])].append({
            "stat_id": int(row["stat_id"]),
            "change": int(row["change"]),
        })

    learnable_ids: set[int] = set()
    with (CSV_DIR / "pokemon_moves.csv").open(encoding="utf-8", newline="") as fh:
        for row in csv.DictReader(fh):
            if row["pokemon_move_method_id"] == "1":
                pid = int(row["pokemon_id"])
                if 1 <= pid <= 1025:
                    learnable_ids.add(int(row["move_id"]))

    result: list[dict] = []
    for row in read_csv_rows("moves"):
        mid = int(row["id"])
        if mid >= 10000 or mid in curated_ids:
            continue
        meta = meta_by_id.get(mid, {})
        entry = {
            "id": mid,
            "slug": row["identifier"],
            "type_id": opt_int(row["type_id"]),
            "damage_class_id": opt_int(row["damage_class_id"]),
            "power": opt_int(row["power"]),
            "accuracy": opt_int(row["accuracy"]),
            "priority": int(row["priority"]),
            "effect_id": opt_int(row["effect_id"]),
            "effect_chance": opt_int(row["effect_chance"]),
            "meta_category_id": opt_int(meta.get("meta_category_id")),
            "ailment_id": opt_int(meta.get("meta_ailment_id")),
            "ailment_chance": opt_int(meta.get("ailment_chance")),
            "drain": opt_int(meta.get("drain")),
            "healing": opt_int(meta.get("healing")),
            "min_hits": opt_int(meta.get("min_hits")),
            "max_hits": opt_int(meta.get("max_hits")),
            "min_turns": opt_int(meta.get("min_turns")),
            "max_turns": opt_int(meta.get("max_turns")),
            "stat_changes": stat_changes_by_id.get(mid, []),
            "learnable": mid in learnable_ids,
            "_target_id": opt_int(row["target_id"]),
        }
        entry["bucket"] = classify_bucket(entry)
        entry.pop("_target_id", None)
        result.append(entry)

    result.sort(key=lambda m: m["id"])
    OUT_PATH.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    total_counts = Counter(m["bucket"] for m in result)
    learn_counts = Counter(m["bucket"] for m in result if m["learnable"])

    print(f"Total missing moves mapped: {len(result)} (learnable: {sum(learn_counts.values())})")
    print(f"{'Bucket':<24} {'Total':>6} {'Learnable':>10}")
    print("-" * 42)
    for b in BUCKETS:
        print(f"{b:<24} {total_counts[b]:>6} {learn_counts[b]:>10}")
    print("-" * 42)
    print(f"{'TOTAL':<24} {sum(total_counts.values()):>6} {sum(learn_counts.values()):>10}")


if __name__ == "__main__":
    main()
