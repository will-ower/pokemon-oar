#!/usr/bin/env python3

"""
Usage: python3 check_egg_moves.py [--games sv,swsh,bdsp] [--all] [--limit N]
                                  [--json] [--no-fail]

Compare src/data/pokemon/egg_moves.h with the EggMoves data in the selected
PoryMoves files. By default only egg learnsets referenced by enabled families
are checked.

This is a reporting tool: it never rewrites egg_moves.h. It exits 1 when any
modern egg move is missing, which makes it suitable for a CI check.
"""

from __future__ import annotations

from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
import argparse
import json
import re
import sys


REPO_ROOT = Path(__file__).resolve().parents[2]
EGG_MOVES_PATH = REPO_ROOT / "src/data/pokemon/egg_moves.h"
SPECIES_INFO_DIR = REPO_ROOT / "src/data/pokemon/species_info"
SPECIES_ENABLED_PATH = REPO_ROOT / "include/config/species_enabled.h"
PORYMOVES_DIR = REPO_ROOT / "tools/learnset_helpers/porymoves_files"

DEFAULT_GAMES = ("sv", "swsh", "bdsp")

ARRAY_PAT = re.compile(
    r"static\s+const\s+u16\s+s(?P<name>\w+?)EggMoveLearnset\[\]\s*=\s*\{(?P<body>.*?)\};",
    re.DOTALL,
)
MOVE_PAT = re.compile(r"\bMOVE_([A-Z0-9_]+)\b")
EGG_POINTER_PAT = re.compile(r"\.eggMoveLearnset\s*=\s*s(?P<name>\w+?)EggMoveLearnset\b")
FAMILY_IF_PAT = re.compile(r"^\s*#if\s+(?P<family>P_FAMILY_[A-Z0-9_]+)\b")
PREPROC_IF_PAT = re.compile(r"^\s*#if(?:def|ndef)?\b")
PREPROC_ENDIF_PAT = re.compile(r"^\s*#endif\b")
DEFINE_PAT = re.compile(r"^#define\s+(?P<name>[A-Z0-9_]+)\s+(?P<value>\S+)", re.MULTILINE)


@dataclass(frozen=True)
class LearnsetRef:
    array: str
    family: str | None


def load_egg_arrays() -> dict[str, tuple[str, ...]]:
    text = EGG_MOVES_PATH.read_text()
    arrays = {}
    for match in ARRAY_PAT.finditer(text):
        moves = tuple(
            f"MOVE_{move}"
            for move in MOVE_PAT.findall(match.group("body"))
            if move != "UNAVAILABLE"
        )
        arrays[match.group("name")] = moves
    if not arrays:
        raise RuntimeError(f"no egg-move arrays found in {EGG_MOVES_PATH}")
    return arrays


def load_learnset_refs() -> dict[str, set[str | None]]:
    refs: dict[str, set[str | None]] = defaultdict(set)
    for path in sorted(SPECIES_INFO_DIR.glob("*_families.h")):
        family_stack: list[str | None] = []
        for line in path.read_text().splitlines():
            if PREPROC_IF_PAT.match(line):
                match = FAMILY_IF_PAT.match(line)
                family_stack.append(match.group("family") if match else None)
                continue
            if PREPROC_ENDIF_PAT.match(line):
                if family_stack:
                    family_stack.pop()
                continue

            for pointer in EGG_POINTER_PAT.finditer(line):
                family = next(
                    (candidate for candidate in reversed(family_stack) if candidate),
                    None,
                )
                refs[pointer.group("name")].add(family)
    if not refs:
        raise RuntimeError(f"no egg-move pointers found in {SPECIES_INFO_DIR}")
    return refs


def load_defines() -> dict[str, str]:
    text = SPECIES_ENABLED_PATH.read_text()
    return {match.group("name"): match.group("value") for match in DEFINE_PAT.finditer(text)}


def resolve_define(name: str, defines: dict[str, str], seen: frozenset[str] = frozenset()) -> bool | None:
    if name in ("TRUE", "1"):
        return True
    if name in ("FALSE", "0"):
        return False
    if name in seen or name not in defines:
        return None
    return resolve_define(defines[name], defines, seen | {name})


def family_is_enabled(family: str | None, defines: dict[str, str]) -> bool:
    if family is None:
        return True
    return resolve_define(family, defines) is not False


def load_modern_egg_moves(games: tuple[str, ...]) -> dict[str, set[str]]:
    modern: dict[str, set[str]] = {}
    for game in games:
        path = PORYMOVES_DIR / f"{game}.json"
        if not path.is_file():
            raise FileNotFoundError(f"missing PoryMoves file: {path}")
        with path.open() as fp:
            data = json.load(fp)
        for species, methods in data.items():
            egg_moves = methods.get("EggMoves", [])
            if isinstance(egg_moves, dict):
                egg_moves = egg_moves.keys()
            modern.setdefault(species, set()).update(
                move
                for move in egg_moves
                if isinstance(move, str) and move.startswith("MOVE_") and move != "MOVE_UNAVAILABLE"
            )
    return modern


def porymoves_candidates(array_name: str):
    base = re.sub(r"(?<!^)(?=[A-Z])", "_", array_name).upper()
    yield base

    # Some learnsets cover a form group whose PoryMoves entry is the base
    # species. Trimming form suffixes is enough for the current data.
    parts = base.split("_")
    while len(parts) > 1:
        parts.pop()
        yield "_".join(parts)


def find_modern_key(array_name: str, modern: dict[str, set[str]]) -> str | None:
    for candidate in porymoves_candidates(array_name):
        if candidate in modern:
            return candidate
    return None


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--games",
        default=",".join(DEFAULT_GAMES),
        help=f"comma-separated PoryMoves files (default: {','.join(DEFAULT_GAMES)})",
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="also check learnsets referenced only by disabled families",
    )
    parser.add_argument(
        "--limit",
        type=int,
        default=25,
        help="maximum learnsets to print; 0 prints all (default: 25)",
    )
    parser.add_argument("--json", action="store_true", help="emit machine-readable JSON")
    parser.add_argument(
        "--no-fail",
        action="store_true",
        help="exit 0 even when gaps are found",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    games = tuple(game.strip().lower() for game in args.games.split(",") if game.strip())
    if not games:
        print("no games selected", file=sys.stderr)
        return 2
    if args.limit < 0:
        print("--limit must be zero or positive", file=sys.stderr)
        return 2

    egg_arrays = load_egg_arrays()
    refs = load_learnset_refs()
    defines = load_defines()
    modern = load_modern_egg_moves(games)

    checked: list[LearnsetRef] = []
    for array, families in refs.items():
        if array == "None" or array not in egg_arrays:
            continue
        if not args.all and not any(family_is_enabled(family, defines) for family in families):
            continue
        checked.append(LearnsetRef(array, next((family for family in families if family), None)))

    unmatched: list[str] = []
    missing_by_array: dict[str, set[str]] = defaultdict(set)
    families_by_array: dict[str, set[str]] = defaultdict(set)

    for entry in checked:
        key = find_modern_key(entry.array, modern)
        if key is None:
            unmatched.append(entry.array)
            continue
        missing = modern[key] - set(egg_arrays[entry.array])
        if missing:
            missing_by_array[entry.array].update(missing)
            if entry.family:
                families_by_array[entry.array].add(entry.family)

    missing_move_count = sum(len(moves) for moves in missing_by_array.values())
    affected = sorted(
        missing_by_array.items(),
        key=lambda item: (-len(item[1]), item[0]),
    )

    if args.json:
        result = {
            "games": list(games),
            "scope": "all" if args.all else "enabled-families",
            "learnsets_checked": len(checked),
            "learnsets_affected": len(missing_by_array),
            "missing_move_count": missing_move_count,
            "unmatched_learnsets": unmatched,
            "findings": [
                {
                    "learnset": array,
                    "families": sorted(families_by_array[array]),
                    "missing": sorted(moves),
                }
                for array, moves in affected
            ],
        }
        print(json.dumps(result, indent=2))
    else:
        print("Egg-move drift check")
        print(f"  Sources: {', '.join(games)}")
        print(f"  Scope: {'all species' if args.all else 'enabled families'}")
        print(f"  Egg learnsets checked: {len(checked)}")
        if unmatched:
            preview = ", ".join(unmatched[:8])
            more = "" if len(unmatched) <= 8 else f" (+{len(unmatched) - 8} more)"
            print(f"  Learnsets with no modern data: {len(unmatched)}: {preview}{more}")
        print()
        if not missing_by_array:
            print("PASS: no missing modern egg moves")
        else:
            print(
                f"FAIL: {missing_move_count} missing move entries across "
                f"{len(missing_by_array)} egg learnsets"
            )
            limit = len(affected) if args.limit == 0 else args.limit
            for array, moves in affected[:limit]:
                families = ", ".join(sorted(families_by_array[array])) or "custom"
                print(f"\n  {array}EggMoveLearnset  [{families}]")
                print(f"    missing ({len(moves)}): {', '.join(sorted(moves))}")
            if limit < len(affected):
                print(f"\n  ... {len(affected) - limit} more learnsets; use --limit 0 to print all")

    if args.no_fail:
        return 0
    return 1 if missing_by_array else 0


if __name__ == "__main__":
    raise SystemExit(main())
