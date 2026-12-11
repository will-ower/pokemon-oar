#!/usr/bin/env python3
"""Rebuild the Hoenn location tracker from repo data.

Sources: src/data/wild_encounters.json, map scripts.inc (givemon / giveegg /
setwildbattle / seteventmon, giveitem / additem, pokemart stock lists),
data/maps/*/map.json (item balls, hidden items and berry trees; the berry in
   each tree comes from data/scripts/new_game.inc), src/data/trade.h,
src/data/items.h,
species_info/*_families.h. Only Hoenn maps are in scope: data/maps/*/map.json
carries "region".

Outputs (artifacts/):
  pokemon-locations.html   collapsible per-family page, plus by-route, dex-order,
                           Pokemon-changes, updated-roster and item (by route /
                           by type) tabs
  pokemon-locations.csv    one row per species/source
  pokemon-locations.tsv    same rows, tab separated
"""

import base64
import csv
import datetime
import html
import io
import json
import re
import subprocess
from collections import defaultdict
from pathlib import Path

try:
    from PIL import Image
except ImportError:  # Icons are decoration; the tables still generate.
    Image = None

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "artifacts"

REGION_IN_SCOPE = "REGION_HOENN"

# The three starters are handed out by the lab through PLAYER_STARTER_SPECIES,
# which is a runtime value; list them here so they are not read as unobtainable.
STARTER_SET = ("SPECIES_TREECKO", "SPECIES_TORCHIC", "SPECIES_MUDKIP")

# Footnotes for rows that stand in for several forms behind one encounter.
SPECIES_NOTES = {
    "SPECIES_UNOWN": "1/28 equal random chance for each variation",
}

# Vanilla (official, modern-generation) base stats, typings and ability slots,
# in dex order of the six stats: HP, Atk, Def, SpA, SpD, Spe. Only species
# listed here can show up on the changes tab; values are the upstream ones the
# fork edited, which is what Bulbapedia/Serebii list for the current generation.
# Ability slots are in declaration order, with the hidden slot last.
VANILLA_SPECIES = {
    "SPECIES_RATICATE": {"stats": (55, 81, 60, 50, 70, 97)},
    "SPECIES_FEAROW": {"stats": (65, 90, 65, 61, 61, 100), "types": ("normal", "flying")},
    "SPECIES_ARBOK": {"stats": (60, 95, 69, 65, 79, 80), "types": ("poison",)},
    "SPECIES_SANDSLASH": {"stats": (75, 100, 110, 45, 55, 65)},
    "SPECIES_NINETALES": {"stats": (73, 76, 75, 81, 100, 100), "types": ("fire",)},
    "SPECIES_PARASECT": {"stats": (60, 95, 80, 60, 80, 30), "types": ("bug", "grass")},
    "SPECIES_GOLDUCK": {"stats": (80, 82, 78, 95, 80, 85), "types": ("water",)},
    "SPECIES_DODUO": {"stats": (35, 85, 45, 35, 35, 75), "types": ("normal", "flying")},
    "SPECIES_DODRIO": {"stats": (60, 110, 70, 60, 60, 110), "types": ("normal", "flying")},
    "SPECIES_DEWGONG": {"stats": (90, 70, 80, 70, 95, 70)},
    "SPECIES_MAROWAK": {"stats": (60, 80, 110, 50, 80, 45), "types": ("ground",)},
    "SPECIES_JYNX": {"stats": (65, 50, 35, 115, 95, 95)},
    "SPECIES_ARTICUNO": {"stats": (90, 85, 100, 95, 125, 85)},
    "SPECIES_BAYLEEF": {"stats": (60, 62, 80, 63, 80, 60), "types": ("grass",)},
    "SPECIES_MEGANIUM": {"stats": (80, 82, 100, 83, 100, 80), "types": ("grass",)},
    "SPECIES_QUILAVA": {"stats": (58, 64, 58, 80, 65, 80), "types": ("fire",)},
    "SPECIES_TYPHLOSION": {"stats": (78, 84, 78, 109, 85, 100), "types": ("fire",)},
    "SPECIES_CROCONAW": {"stats": (65, 80, 80, 59, 63, 58), "types": ("water",)},
    "SPECIES_FERALIGATR": {"stats": (85, 105, 100, 79, 83, 78), "types": ("water",)},
    "SPECIES_NOCTOWL": {"stats": (100, 50, 50, 86, 96, 70), "types": ("normal", "flying")},
    "SPECIES_LEDIAN": {"stats": (55, 35, 50, 55, 110, 85), "types": ("bug", "flying")},
    "SPECIES_AMPHAROS": {
        "stats": (90, 75, 85, 115, 90, 55),
        "types": ("electric",),
        "abilities": ("static", "plus"),
    },
    "SPECIES_BELLOSSOM": {"stats": (75, 80, 95, 90, 100, 50), "types": ("grass",)},
    "SPECIES_SUNFLORA": {"stats": (75, 75, 55, 105, 85, 30), "types": ("grass",)},
    "SPECIES_QUAGSIRE": {"stats": (95, 85, 85, 65, 65, 35)},
    "SPECIES_CORSOLA": {"stats": (65, 55, 95, 65, 95, 35)},
    "SPECIES_CORSOLA_GALAR": {"stats": (60, 55, 100, 65, 100, 30), "types": ("ghost",)},
    "SPECIES_OCTILLERY": {"stats": (75, 105, 75, 105, 75, 45), "types": ("water",)},
    "SPECIES_SCEPTILE": {"stats": (70, 85, 65, 105, 85, 120), "types": ("grass",)},
    "SPECIES_MASQUERAIN": {"stats": (70, 60, 62, 100, 82, 80), "types": ("bug", "flying")},
    "SPECIES_VOLBEAT": {"stats": (65, 73, 75, 47, 85, 85), "types": ("bug",)},
    "SPECIES_ILLUMISE": {"stats": (65, 47, 75, 73, 85, 85), "types": ("bug",)},
    "SPECIES_SPINDA": {"stats": (60, 60, 60, 60, 60, 60)},
    "SPECIES_FLYGON": {"stats": (80, 100, 80, 80, 80, 100)},
    "SPECIES_ZANGOOSE": {"stats": (73, 115, 60, 60, 60, 90)},
    "SPECIES_SEVIPER": {"stats": (73, 100, 60, 100, 60, 65), "types": ("poison",)},
    "SPECIES_MILOTIC": {"stats": (95, 60, 79, 100, 125, 81), "types": ("water",)},
    "SPECIES_GLALIE": {
        "stats": (80, 80, 80, 80, 80, 80),
        "types": ("ice",),
        "abilities": ("inner focus", "ice body", "moody"),
    },
    "SPECIES_ELECTIVIRE": {"stats": (75, 123, 67, 95, 85, 95), "types": ("electric",)},
    "SPECIES_MAGMORTAR": {"stats": (75, 95, 67, 125, 95, 83), "types": ("fire",)},
    "SPECIES_YANMEGA": {"stats": (86, 76, 86, 116, 56, 95), "types": ("bug", "flying")},
    "SPECIES_CURSOLA": {"stats": (60, 95, 50, 145, 130, 30), "types": ("ghost",)},
    "SPECIES_BEEDRILL": {
        "stats": (65, 90, 40, 45, 80, 75),
        "types": ("bug", "poison"),
        "abilities": ("swarm", "sniper"),
    },
    "SPECIES_PIDGEOT": {
        "stats": (83, 80, 75, 70, 70, 101),
        "types": ("normal", "flying"),
        "abilities": ("keen eye", "tangled feet", "big pecks"),
    },
    "SPECIES_PINSIR": {
        "stats": (65, 125, 100, 55, 70, 85),
        "types": ("bug",),
        "abilities": ("hyper cutter", "mold breaker", "moxie"),
    },
    "SPECIES_AGGRON": {
        "stats": (70, 110, 180, 60, 60, 50),
        "types": ("steel", "rock"),
        "abilities": ("sturdy", "rock head", "heavy metal"),
    },
    "SPECIES_MAWILE": {"stats": (50, 85, 85, 55, 55, 50), "types": ("steel", "fairy")},
    "SPECIES_SABLEYE": {
        "stats": (50, 75, 75, 65, 65, 50),
        "types": ("dark", "ghost"),
        "abilities": ("keen eye", "stall", "prankster"),
    },
    "SPECIES_ALTARIA": {
        "stats": (75, 70, 90, 70, 105, 80),
        "types": ("dragon", "flying"),
        "abilities": ("natural cure", "cloud nine"),
    },
    "SPECIES_CAMERUPT": {
        "stats": (70, 100, 70, 105, 75, 40),
        "types": ("fire", "ground"),
        "abilities": ("magma armor", "solid rock", "anger point"),
    },
    "SPECIES_BANETTE": {
        "stats": (64, 115, 65, 83, 63, 65),
        "types": ("ghost",),
        "abilities": ("insomnia", "frisk", "cursed body"),
    },
    "SPECIES_ABSOL": {
        "stats": (65, 130, 60, 75, 60, 75),
        "types": ("dark",),
        "abilities": ("pressure", "super luck", "justified"),
    },
    "SPECIES_KANGASKHAN": {
        "stats": (105, 95, 80, 40, 80, 90),
        "types": ("normal",),
        "abilities": ("early bird", "scrappy", "inner focus"),
    },
    "SPECIES_HERACROSS": {
        "stats": (80, 125, 75, 40, 95, 85),
        "types": ("bug", "fighting"),
        "abilities": ("swarm", "guts", "moxie"),
    },
    "SPECIES_SHARPEDO": {
        "stats": (70, 120, 40, 95, 40, 95),
        "types": ("water", "dark"),
        "abilities": ("rough skin", "speed boost"),
    },
    "SPECIES_ARIADOS": {
        "stats": (70, 90, 70, 60, 70, 40),
        "types": ("bug", "poison"),
        "abilities": ("swarm", "insomnia", "sniper"),
    },
    "SPECIES_LEDIAN": {
        "stats": (55, 35, 50, 55, 110, 85),
        "types": ("bug", "flying"),
        "abilities": ("swarm", "early bird", "iron fist"),
    },
    "SPECIES_MIGHTYENA": {
        "stats": (70, 90, 70, 60, 60, 70),
        "types": ("dark",),
        "abilities": ("intimidate", "quick feet", "moxie"),
    },
    "SPECIES_DELCATTY": {
        "stats": (70, 65, 65, 55, 55, 90),
        "types": ("normal",),
        "abilities": ("cute charm", "normalize", "wonder skin"),
    },
}

# Regional forms are their own rows; mechanical forms (Unown-B, Deoxys-Attack,
# Castform-Sunny, ...) are not.
FORM_SUFFIXES = ("_ALOLA", "_GALAR", "_HISUI", "_PALDEA")
TOTEM_SUFFIX = "_TOTEM"
MEGA_MARKERS = (".isMegaEvolution = TRUE", ".isGigantamax = TRUE")
# Present in species.h with no canon behind it (no such Pokémon).
NOT_A_SPECIES = {"SPECIES_PIKACHU_ALOLA"}

NO_EGG_GROUPS = ("EGG_GROUP_NO_EGGS_DISCOVERED", "EGG_GROUP_UNDISCOVERED")

SPECIES_CONST_RE = re.compile(r"^\s*SPECIES_([A-Z0-9_]+)\s*=\s*(\d+)\s*,", re.M)
ENTRY_RE = re.compile(r"^(\s*)\[(SPECIES_[A-Z0-9_]+)\]\s*=", re.M)
NAME_RE = re.compile(r'\.speciesName\s*=\s*_\("([^"]*)"\)')
DEX_RE = re.compile(r"\.natDexNum\s*=\s*NATIONAL_DEX_([A-Z0-9_]+)")
EGG_RE = re.compile(r"\.eggGroups\s*=\s*MON_EGG_GROUPS\(([^)]*)\)")
EVO_ENTRY_RE = re.compile(r"\{\s*(EVO_[A-Z0-9_]+)\s*,")
CONDITION_RE = re.compile(r"\b(?:IF|TIME)_[A-Z0-9_]+\b")
ICON_PAL_RE = re.compile(r"\.iconPalIndex\s*=\s*([^,\n]+)")
TYPES_RE = re.compile(r"\.types\s*=\s*MON_TYPES\(([^)]*)\)")
ABILITY_RE = re.compile(r"\.abilities\s*=\s*\{([^}]*)\}", re.S)
TYPE_DEFINE_RE = re.compile(r"#define\s+([A-Za-z0-9_]+)\s+([^\n]*)")
TYPE_REF_RE = re.compile(r"\.types\s*=\s*([A-Za-z0-9_]+)\s*,")

FISHING_DENOM = 300  # All three rod tables are rolled together (wild_encounter.c).


def read(path):
    return (ROOT / path).read_text(encoding="utf-8", errors="replace")


def display_name(map_name):
    """Route119 -> Route 119, GraniteCave_B1F -> Granite Cave B1F."""
    spaced = re.sub(r"(?<=[a-z])(?=[A-Z0-9])", " ", map_name)
    return spaced.replace("_", " ")


def parse_species():
    """Species constant -> number, capped at the last real species."""
    constants = {}
    for match in SPECIES_CONST_RE.finditer(read("include/constants/species.h")):
        constants["SPECIES_" + match.group(1)] = int(match.group(2))
    return constants


def parse_dex_numbers():
    """The national dex list is a bare enum, so position is the number."""
    text = read("include/constants/pokedex.h")
    start = text.find("enum NationalDexOrder")
    body = text[start:text.find("};", start)]
    return {name: index for index, name in enumerate(re.findall(r"NATIONAL_DEX_([A-Z0-9_]+)", body))}


MACRO_DEFINE_RE = re.compile(r"#define\s+([A-Za-z0-9_]+)\s+MON_EGG_GROUPS\(([^)]*)\)")


MACRO_BODY_RE = re.compile(
    r"^#define\s+([A-Z0-9_]+)\([^\n]*?\)\s*((?:[^\n]*\\\n)*[^\n]*)", re.M
)


def species_entries():
    """Yield (species, block, define timeline, entry position) per entry."""
    files = sorted((ROOT / "src/data/pokemon/species_info").glob("*_families.h"))
    for path in files:
        text = path.read_text(encoding="utf-8", errors="replace")
        matches = list(ENTRY_RE.finditer(text))
        defines = [(m.start(), m.group(1), m.group(2)) for m in MACRO_DEFINE_RE.finditer(text)]
        bodies = {m.group(1): m.group(2) for m in MACRO_BODY_RE.finditer(text)}
        for i, match in enumerate(matches):
            start = match.end()
            end = matches[i + 1].start() if i + 1 < len(matches) else len(text)
            block = text[start:end]
            # Unown's 28 letters are one macro: their name, dex number and egg
            # groups live in the macro body, not in the entry text.
            call = re.match(r"\s*([A-Z0-9_]+)\s*\(", block)
            if call and call.group(1) in bodies:
                block += "\n" + bodies[call.group(1)]
            yield match.group(2), block, defines, match.start()


def parse_egg_macros():
    """The fork hides egg groups behind per-family macros, e.g.
    TRAPINCH_FAMILY_EGG_GROUPS; resolve them to their group list."""
    macros = {}
    for folder in ("src/data/pokemon/species_info", "include"):
        for path in (ROOT / folder).rglob("*.h"):
            text = path.read_text(encoding="utf-8", errors="replace")
            for name, groups in re.findall(
                r"#define\s+([A-Za-z0-9_]+)\s+MON_EGG_GROUPS\(([^)]*)\)", text
            ):
                macros[name] = groups
    return macros


EGG_ASSIGN_RE = re.compile(r"\.eggGroups\s*=\s*(?:MON_EGG_GROUPS\(([^)]*)\)|([A-Za-z0-9_]+))")


def egg_groups(block, defines, position, macros):
    match = EGG_ASSIGN_RE.search(block)
    if not match:
        return None
    if match.group(1) is not None:
        return match.group(1)
    name = match.group(2)
    resolved = None
    for define_position, define_name, groups in defines:
        if define_position > position:
            break
        if define_name == name:
            resolved = groups
    return resolved if resolved is not None else macros.get(name)


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return re.sub(r"^\s*#.*$", "", text, flags=re.M)


def split_fields(text):
    """Comma separated fields, ignoring commas nested in braces or calls."""
    fields, depth, start = [], 0, 0
    for index, char in enumerate(text):
        if char in "({[":
            depth += 1
        elif char in ")}]":
            depth -= 1
        elif char == "," and depth == 0:
            fields.append(text[start:index])
            start = index + 1
    fields.append(text[start:])
    return [field.strip() for field in fields if field.strip()]


def icon_pal_index(block):
    """Species icons share gMonIconPalettes[iconPalIndex] (pal0..pal6)."""
    match = ICON_PAL_RE.search(block)
    if not match:
        return 0
    expression = match.group(1)
    if "?" in expression and ":" in expression:
        # P_GBA_STYLE_SPECIES_ICONS is FALSE, so the sprite art is the newer one.
        expression = expression.split(":", 1)[1]
    digits = re.findall(r"\d+", expression)
    return int(digits[0]) if digits else 0


def evolution_edges(block):
    """One entry per EVOLUTION(...) item: method, target, level, item, conditions."""
    text = strip_comments(block)
    start = text.find(".evolutions")
    if start < 0:
        return []
    edges = []
    for match in EVO_ENTRY_RE.finditer(text, start):
        depth, index = 0, match.start()
        while index < len(text):
            if text[index] == "{":
                depth += 1
            elif text[index] == "}":
                depth -= 1
                if depth == 0:
                    break
            index += 1
        inner = text[match.start() + 1:index]
        fields = split_fields(inner)
        # Conditions can name items too, and they never carry the target.
        values = [field for field in fields[1:] if not field.startswith("CONDITIONS")]
        item = next((field for field in values if field.startswith("ITEM_")), None)
        if item is None:
            found = re.search(r"\bITEM_[A-Z0-9_]+", inner)
            item = found.group(0) if found else None
        edges.append(
            {
                "method": fields[0],
                # EVO_SPLIT_FROM_EVO names the source first (Ninjask, Shedinja),
                # so the target is the last species in the entry.
                "species": next((f for f in reversed(values) if f.startswith("SPECIES_")), None),
                "item": item,
                "level": next((int(f) for f in values if f.isdigit()), None),
                "conditions": CONDITION_RE.findall(inner),
            }
        )
    return [edge for edge in edges if edge["species"]]


CONDITION_TEXT = {
    "IF_MIN_FRIENDSHIP": "friendship",
    "IF_ATK_LT_DEF": "Atk < Def",
    "IF_ATK_GT_DEF": "Atk > Def",
    "IF_ATK_EQ_DEF": "Atk = Def",
    "IF_TIME": "at night",
    "IF_NOT_TIME": "during the day",
}

_ITEM_TABLE = None


def item_table():
    """Item constant -> name, bag pocket and sort type, read from items.h."""
    global _ITEM_TABLE
    if _ITEM_TABLE is not None:
        return _ITEM_TABLE
    text = read("src/data/items.h")
    table = {}
    for match in re.finditer(r"\[(ITEM_[A-Z0-9_]+)\]\s*=\s*\n\s*\{", text):
        end = text.find("\n    }", match.end())
        block = text[match.end():end]
        found = re.search(
            r"\.name\s*=\s*(?:ITEM_NAME|COMPOUND_STRING|_)\s*\(\s*\"([^\"]*)\"",
            block,
        )
        pocket = re.search(r"\.pocket\s*=\s*(\w+)", block)
        sort_type = re.search(r"\.sortType\s*=\s*(\w+)", block)
        icon = re.search(r"\.iconPic\s*=\s*([A-Za-z0-9_]+)", block)
        palette = re.search(r"\.iconPalette\s*=\s*([A-Za-z0-9_]+)", block)
        table[match.group(1)] = {
            "name": found.group(1) if found else None,
            "pocket": pocket.group(1) if pocket else "",
            "sort": sort_type.group(1) if sort_type else "",
            "icon": icon.group(1) if icon else "",
            "palette": palette.group(1) if palette else "",
        }
    _ITEM_TABLE = table
    return table


def item_names():
    """ITEM_THUNDER_STONE -> "Thunder Stone", read from the item table."""
    return {item: meta["name"] for item, meta in item_table().items() if meta["name"]}


def item_label(item, names):
    if not item:
        return ""
    return names.get(item, item[len("ITEM_"):].replace("_", " ").title())


def evolution_label(edge, names):
    """How the evolution happens: "Lv 30", "Thunder Stone", "Trade"..."""
    method = edge["method"]
    item = item_label(edge["item"], names)
    if method == "EVO_NONE":
        # Form-table link (Marowak's totem entry); nothing evolves into it.
        return ""
    if method.startswith("EVO_SPLIT_FROM_EVO"):
        return f"Level up, spare {item}, free party slot" if item else "Level up"
    if method == "EVO_ITEM" and item:
        return item
    if method == "EVO_TRADE":
        return f"Trade holding {item}" if item else "Trade"
    if method == "EVO_LEVEL":
        label = f"Lv {edge['level']}" if edge["level"] else "Level up"
        extras = [CONDITION_TEXT[c] for c in edge["conditions"] if CONDITION_TEXT.get(c)]
        return ", ".join([label] + extras)
    return method.replace("EVO_", "").replace("_", " ").title()


STAT_FIELDS = ("baseHP", "baseAttack", "baseDefense", "baseSpAttack", "baseSpDefense", "baseSpeed")


LEVEL_UP_ENTRY_RE = re.compile(
    r"static const struct LevelUpMove s([A-Za-z0-9_]+)LevelUpLearnset\[\] = \{(.*?)\n\};", re.S
)
LEVEL_UP_MOVE_RE = re.compile(r"LEVEL_UP_MOVE\(\s*(\d+)\s*,\s*(MOVE_[A-Z0-9_]+)\s*\)")
EGG_ENTRY_RE = re.compile(r"static const u16 s([A-Za-z0-9_]+)EggMoveLearnset\[\] = \{(.*?)\n\};", re.S)
EGG_MOVE_RE = re.compile(r"\b(MOVE_[A-Z0-9_]+)\b")
MOVE_NAME_RE = re.compile(
    r"\[(MOVE_[A-Z0-9_]+)\]\s*=\s*\n\s*\{\s*\n\s*\.name\s*=\s*COMPOUND_STRING\(\"([^\"]*)\"\)"
)


def parse_stat_defines():
    """A few base stats are written as macros (PIKACHU_DEFENSE, ALAKAZAM_SP_DEF).

    They are redefined once per generation inside an #if chain, newest first, so
    the first definition is the one P_UPDATED_STATS >= GEN_LATEST compiles."""
    defines = {}
    for path in (ROOT / "src/data/pokemon/species_info").rglob("*.h"):
        text = path.read_text(encoding="utf-8", errors="replace")
        for name, value in re.findall(r"#define\s+([A-Z0-9_]+)\s+([^\n]+)", text):
            defines.setdefault(name, value.strip())
    return defines


def stat_value(expression, defines, depth=0):
    """Resolve a stat expression to the newest-generation number it yields."""
    value = expression.strip().strip("()")
    if value.isdigit():
        return int(value)
    if "?" in value and ":" in value:
        return stat_value(value.split("?", 1)[1].split(":", 1)[0], defines, depth)
    if value in defines and depth < 4:
        return stat_value(defines[value], defines, depth + 1)
    found = re.search(r"\d+", value)
    return int(found.group()) if found else 0


def number_field(block, name, defines):
    """Base stats can be a literal, a macro, or a P_UPDATED_STATS ternary."""
    match = re.search(rf"\.{name}\s*=\s*([^,\n]+)", block)
    return stat_value(match.group(1), defines) if match else 0


def learnset_symbol(species):
    """SPECIES_RAICHU_ALOLA -> RaichuAlola, as the data files spell it."""
    return "".join(part.title() for part in species[len("SPECIES_"):].split("_"))


def shorten(species):
    """SPECIES_RAICHU_ALOLA -> SPECIES_RAICHU; None once the prefix is bare."""
    return species.rsplit("_", 1)[0] if "_" in species.replace("SPECIES_", "") else None


def lookup_learnset(table, species):
    """Forms fall back to their base species when they have no own list."""
    lookup = species
    while lookup:
        found = table.get(learnset_symbol(lookup))
        if found is not None:
            return found
        lookup = shorten(lookup)
    return []


def lookup_learnables(table, species):
    lookup = species
    while lookup:
        found = table.get(lookup[len("SPECIES_"):])
        if found is not None:
            return found
        lookup = shorten(lookup)
    return []


def parse_level_up():
    """The build takes the newest learnset file (P_LVL_UP_LEARNSETS >= GEN_9)."""
    text = read("src/data/pokemon/level_up_learnsets/gen_9.h")
    return {
        match.group(1): [
            (int(level), move) for level, move in LEVEL_UP_MOVE_RE.findall(match.group(2))
        ]
        for match in LEVEL_UP_ENTRY_RE.finditer(text)
    }


def parse_egg_moves():
    text = read("src/data/pokemon/egg_moves.h")
    return {
        match.group(1): set(EGG_MOVE_RE.findall(match.group(2)))
        for match in EGG_ENTRY_RE.finditer(text)
    }


def parse_move_names():
    return {move: name for move, name in MOVE_NAME_RE.findall(read("src/data/moves_info.h"))}


def teachable_moves(species, level_up, egg_moves, learnables):
    """all_learnables is level-up + TM/HM + egg + tutor, so the difference is
    what the generated teachable table teaches."""
    learned = lookup_learnables(learnables, species)
    level_moves = {move for _, move in lookup_learnset(level_up, species)}
    egg = lookup_learnset(egg_moves, species)
    return [move for move in learned if move not in level_moves and move not in egg]


def move_label(move, names):
    return names.get(move, move[len("MOVE_"):].replace("_", " ").title())


MACHINE_LIST_RE = re.compile(r"#define FOREACH_(TM|HM)\(F\)(.*?)(?=\n#define|\Z)", re.S)


def parse_machines():
    """Machine move -> "TM01"/"HM01", from the FOREACH_TM/FOREACH_HM lists."""
    machines = {}
    for match in MACHINE_LIST_RE.finditer(read("include/constants/tms_hms.h")):
        kind, body = match.group(1), match.group(2)
        for index, move in enumerate(re.findall(r"F\(([A-Z0-9_]+)\)", body), 1):
            machines["MOVE_" + move] = f"{kind}{index:02d}"
    return machines


def learn_labels(moves, names, machines):
    """TM/HM number where a machine teaches the move, "Tutor" otherwise."""
    entries = []
    for move in moves:
        machine = machines.get(move)
        label = move_label(move, names)
        rank = 0 if machine and machine.startswith("TM") else 1 if machine else 2
        shown = f"{machine} {label}" if machine else f"Tutor {label}"
        entries.append((rank, machine or "", label, shown))
    entries.sort(key=lambda entry: (entry[0], entry[1], entry[2]))
    return [entry[3] for entry in entries]


def evolution_routes(species, info, names):
    """(target, method) pairs out of and into the species, for the dex entry."""
    outgoing, incoming = [], []
    for edge in info[species]["evolution_edges"]:
        target = info.get(edge["species"])
        label = evolution_label(edge, names)
        if target and label:
            outgoing.append((target["name"], label))
    for other, meta in info.items():
        if other == species or meta["name"] == info[species]["name"]:
            continue
        for edge in meta["evolution_edges"]:
            if edge["species"] == species:
                label = evolution_label(edge, names)
                if label:
                    incoming.append((meta["name"], label))
                break
    return list(dict.fromkeys(outgoing)), list(dict.fromkeys(incoming))



def resolve_type_spec(spec, macros, depth=0):
    """Type names out of a MON_TYPES() list, a { ... } shorthand, or a macro."""
    names = []
    for part in spec.replace("{", " ").replace("}", " ").split(","):
        part = part.strip()
        if not part:
            continue
        found = re.findall(r"TYPE_[A-Z]+", part)
        if found:
            # A conditional (P_UPDATED_TYPES >= GEN_6 ? X : Y) lists the modern
            # typing first, which is the branch this fork compiles.
            names.append(found[0][len("TYPE_"):].lower())
        elif re.fullmatch(r"[A-Za-z0-9_]+", part) and part in macros and depth < 3:
            names.extend(resolve_type_spec(macros[part], macros, depth + 1))
    return list(dict.fromkeys(names))


def parse_type_macros():
    """Every #define whose body names a type, e.g. CLEFAIRY_FAMILY_TYPES."""
    macros = {}
    paths = list((ROOT / "src/data/pokemon/species_info").glob("*.h"))
    paths.append(ROOT / "src/data/pokemon/species_info.h")
    for path in paths:
        if not path.is_file():
            continue
        # Definitions wrap across lines with backslashes, so join them first.
        text = path.read_text(encoding="utf-8", errors="replace").replace("\\\n", " ")
        for match in TYPE_DEFINE_RE.finditer(text):
            if "TYPE_" in match.group(2):
                macros.setdefault(match.group(1), match.group(2))
    return macros


def entry_types(block, macros):
    match = TYPES_RE.search(block)
    if match:
        return resolve_type_spec(match.group(1), macros)
    reference = TYPE_REF_RE.search(block)
    return resolve_type_spec(reference.group(1), macros) if reference else []

def entry_abilities(block):
    """Ability slots in declaration order; ABILITY_NONE is filler, not a slot."""
    match = ABILITY_RE.search(block)
    if not match:
        return ()
    return tuple(
        ability.replace("ABILITY_", "").lower().replace("_", " ")
        for ability in re.findall(r"ABILITY_[A-Z0-9_]+", match.group(1))
        if ability != "ABILITY_NONE"
    )


def parse_species_info():
    dex_numbers = parse_dex_numbers()
    egg_macros = parse_egg_macros()
    stat_defines = parse_stat_defines()
    type_macros = parse_type_macros()
    info = {}
    for species, block, defines, position in species_entries():
        if species in NOT_A_SPECIES:
            continue
        if any(marker in block for marker in MEGA_MARKERS):
            continue
        name_match = NAME_RE.search(block)
        dex_match = DEX_RE.search(block)
        groups = egg_groups(block, defines, position, egg_macros)
        # One edge per target: prefer the item method, then a conditional one,
        # so the #if/#else pair behind Shedinja reads as a single route.
        unique = {}
        for edge in evolution_edges(block):
            if edge["species"] == species:
                continue
            rank = 2 if edge["method"] == "EVO_ITEM" and edge["item"] else int(
                bool(edge["item"] or edge["conditions"])
            )
            previous = unique.get(edge["species"])
            if previous is None or rank > previous[0]:
                unique[edge["species"]] = (rank, edge)
        edges = [edge for _, edge in unique.values()]
        types = entry_types(block, type_macros)
        info[species] = {
            "icon_pal": icon_pal_index(block),
            "name": name_match.group(1) if name_match else species.replace("SPECIES_", "").title(),
            "dex": dex_numbers.get(dex_match.group(1), 0) if dex_match else 0,
            "breedable": groups is not None and not any(g in groups for g in NO_EGG_GROUPS),
            "evolutions": [edge["species"] for edge in edges],
            "evolution_edges": edges,
            "stats": [number_field(block, field, stat_defines) for field in STAT_FIELDS],
            "types": types,
            "abilities": entry_abilities(block),
        }
    return info


STAT_LABELS = ("HP", "Attack", "Defense", "Sp. Atk", "Sp. Def", "Speed")
# The long-standing per-stat colours, darkened for the dark page background.
STAT_COLORS = ("#e5534b", "#f0883e", "#e8c547", "#5b8fd6", "#56b96a", "#e879a8")
CHANGE_BAR_SCALE = 200  # Longest bar, the same ceiling the dex pentagon uses.
# A total sits on its own ceiling: the biggest BST in the dex is just under 720.
TOTAL_BAR_SCALE = 720
TOTAL_COLOR = "#8b9bb0"


def type_tuple(value):
    """A lone type written as a string would otherwise unpack into letters."""
    return (value,) if isinstance(value, str) else tuple(value)


def species_changes():
    """Species whose compiled stats, typing or abilities differ from vanilla."""
    changes = []
    for species, meta in parse_species_info().items():
        vanilla = VANILLA_SPECIES.get(species)
        if vanilla is None:
            continue
        stats = tuple(meta["stats"])
        types = type_tuple(meta["types"])
        abilities = tuple(meta["abilities"])
        old_stats = vanilla["stats"]
        old_types = type_tuple(vanilla.get("types", types))
        old_abilities = tuple(vanilla.get("abilities", abilities))
        if stats == old_stats and types == old_types and abilities == old_abilities:
            continue
        changes.append(
            {
                "species": species,
                "name": meta["name"],
                "dex": meta["dex"],
                "icon_pal": meta["icon_pal"],
                "stats": stats,
                "types": types,
                "abilities": abilities,
                "old_stats": old_stats,
                "old_types": old_types,
                "old_abilities": old_abilities,
            }
        )
    changes.sort(key=lambda change: (change["dex"] or 9999, change["name"]))
    return changes


def changes_block(changes):
    """One collapsible row per changed species: icon and name, then the summary
    sprite, the typing (vanilla, arrow, new), six base-stat bars and a BST
    total. A changed stat keeps a hatched ghost bar where the vanilla value
    sat."""

    def percent(value, scale):
        return 100 * min(value, scale) / scale

    def type_pills(names):
        return "".join(
            f'<span class="type type-{name}">{html.escape(name)}</span>' for name in names
        )

    def value_cell(value, old):
        """Changed stats read vanilla -> current, like the typing row."""
        if value == old:
            return f'<span class="chgval">{value}</span>'
        return (
            f'<span class="chgval"><span class="chgold">{old}</span>'
            f'<span class="chgarrow">&rarr;</span>{value}</span>'
        )

    def bar(value, old, scale=CHANGE_BAR_SCALE):
        ghost = ""
        direction = ""
        if value != old:
            direction = " chgup" if value > old else " chgdown"
            low, high = sorted((value, old))
            ghost = (
                f'<span class="chgghost" style="left:{percent(low, scale):.2f}%;'
                f'width:{percent(high, scale) - percent(low, scale):.2f}%"></span>'
            )
        return (
            f'<div class="chgtrack{direction}"><span class="chgbar" style="width:{percent(value, scale):.2f}%">'
            f"</span>{ghost}</div>"
        )

    blocks = []
    for change in changes:
        icon = species_icon_uri(change["species"], change["icon_pal"])
        art = front_sprite_uri(change["species"])
        icon_html = f'<img class="ico" src="{icon}" alt="">' if icon else ""
        art_html = f'<img src="{art}" alt="">' if art else ""
        typing = type_pills(change["old_types"])
        if change["types"] != change["old_types"]:
            typing += '<span class="chgarrow">&rarr;</span>' + type_pills(change["types"])
        abilities = ""
        if change["abilities"] != change["old_abilities"]:
            old_slots = ", ".join(name.title() for name in change["old_abilities"])
            new_slots = ", ".join(name.title() for name in change["abilities"])
            abilities = (
                '          <div class="chgabil">'
                '<span class="chglabel">Abilities</span>'
                f'<span class="chgold">{html.escape(old_slots)}</span>'
                '<span class="chgarrow">&rarr;</span>'
                f'<span>{html.escape(new_slots)}</span></div>\n'
            )
        rows = "".join(
            f'            <div class="chgrow" style="--stat:{STAT_COLORS[index]}">'
            f'<span class="chglabel">{label}</span>'
            f'{value_cell(value, change["old_stats"][index])}'
            f'{bar(value, change["old_stats"][index])}</div>\n'
            for index, (label, value) in enumerate(zip(STAT_LABELS, change["stats"]))
        )
        total, old_total = sum(change["stats"]), sum(change["old_stats"])
        rows += (
            f'            <div class="chgrow chgtotal" style="--stat:{TOTAL_COLOR}">'
            f'<span class="chglabel">BST</span>{value_cell(total, old_total)}'
            f'{bar(total, old_total, TOTAL_BAR_SCALE)}</div>\n'
        )
        blocks.append(
            f'    <details class="chg" data-search="{html.escape(change["name"].lower())}">\n'
            f'      <summary>{icon_html}<span>{html.escape(change["name"])}</span></summary>\n'
            '      <div class="chgbody">\n'
            f'        <div class="chgart">{art_html}</div>\n'
            '        <div class="chginfo">\n'
            f'          <div class="chgtypes">{typing}</div>\n'
            f'{abilities}'
            '          <div class="chgbars">\n'
            f"{rows}"
            '          </div>\n'
            '        </div>\n'
            '      </div>\n'
            '    </details>'
        )
    return "\n".join(blocks)


ROSTER_CLASSES = {
    "Leader": "Gym Leader",
    "Elite Four": "Elite Four",
    "Champion": "Champion",
}
# TRAINER_STEVEN is tagged Class: Rival for prize money, but his METEOR FALLS
# fight is the fork's post-game champion, so keep him in the tab and show it.
ROSTER_EXTRA_PICS = {"Steven"}
ROSTER_CLASS_OVERRIDES = {"Steven": "Champion"}
# WALLACE's post-game rematch is a Double Battle fought alongside JUAN, so both
# pills show the pair: the two battle sprites over one card per trainer.
ROSTER_PARTNERS = {
    "Champion Wallace": "Leader Juan",
    "Leader Juan": "Champion Wallace",
}

# Pill order: the Hoenn gyms in badge order, the Johto leaders the fork adds,
# then the Elite Four and the champions. Keyed by the party's Pic field.
ROSTER_ORDER = [
    "Leader Roxanne",
    "Leader Brawly",
    "Leader Wattson",
    "Leader Flannery",
    "Leader Norman",
    "Leader Winona",
    "Leader Tate And Liza",
    "Leader Juan",
    "Leader Bugsy",
    "Leader Whitney",
    "Elite Four Sidney",
    "Elite Four Phoebe",
    "Elite Four Glacia",
    "Elite Four Drake",
    "Champion Wallace",
    "Steven",
]

# TRAINER_ROXANNE_1 -> (TRAINER_ROXANNE, "1"); TRAINER_SIDNEY -> (.., None).
TRAINER_ID_RE = re.compile(
    r"^(?P<base>TRAINER_[A-Z0-9_]+?)(?:_(?P<version>\d+|ALT|REMATCH|OVERWORLD))?$"
)
TEAM_VERSION_LABELS = {
    "ALT": "Updated roster",
    "REMATCH": "Rematch",
    "OVERWORLD": "Overworld battle",
}


def slugify(text):
    """Leader Tate And Liza -> leader_tate_and_liza, matching the art files."""
    return re.sub(r"[^a-z0-9]+", "_", text.lower()).strip("_")


def constant_name(prefix, text):
    """Sitrus Berry -> ITEM_SITRUS_BERRY; Geodude-Alola -> SPECIES_GEODUDE_ALOLA."""
    return f"{prefix}_" + slugify(text).upper()


def trainer_version(trainer_id):
    match = TRAINER_ID_RE.match(trainer_id)
    if not match:
        return trainer_id, None
    return match.group("base"), match.group("version")


def team_label(version):
    if version is None or version == "1":
        return "Vanilla team"
    if version.isdigit():
        return "Rematch"
    return TEAM_VERSION_LABELS.get(version, version.title())


def team_order(team):
    version = team["version"]
    if version is None or version == "1":
        return 0
    if version == "ALT":
        return 1
    if version == "OVERWORLD":
        return 3
    return 2


def pruned_teams(teams):
    """Keep the three teams the fork actually ships: the vanilla party, the
    updated roster and the post-Elite Four rematch. The _2.._4 ids are the
    level-stepped rematch stages in between, so drop them."""
    stages = [team for team in teams if team["version"] and team["version"].isdigit()]
    if len(stages) <= 2:
        return teams
    keep = {stages[0]["id"], stages[-1]["id"]}
    return [
        team
        for team in teams
        if not (team["version"] and team["version"].isdigit()) or team["id"] in keep
    ]


def parse_trainers():
    """Gym Leader, Elite Four and Champion parties out of trainers.party.

    That file is what src/data/trainers.h is generated from, so it carries the
    fork's rosters. Trainer ids are grouped by their Pic, so the _2.._5 rematch
    teams and the ALT teams share one pill.
    """
    text = read("src/data/trainers.party")
    info = parse_species_info()
    blocks = re.split(r"^=== (TRAINER_[A-Z0-9_]+) ===$", text, flags=re.M)
    groups = {}
    for index in range(1, len(blocks), 2):
        trainer_id, body = blocks[index], blocks[index + 1]
        fields, _, party = body.strip("\n").partition("\n\n")
        class_match = re.search(r"^Class: (.+)$", fields, re.M)
        pic_match = re.search(r"^Pic: (.+)$", fields, re.M)
        if not class_match or not pic_match:
            continue
        class_name = class_match.group(1).strip()
        pic = pic_match.group(1).strip()
        if class_name not in ROSTER_CLASSES and pic not in ROSTER_EXTRA_PICS:
            continue
        mons = []
        for chunk in re.split(r"\n\s*\n", party):
            lines = [line.strip() for line in chunk.splitlines() if line.strip()]
            if not lines:
                continue
            header, held = lines[0], None
            if " @ " in header:
                header, held = header.split(" @ ", 1)
            bracketed = re.match(r"^.+? \((?P<species>[^)]+)\)$", header)
            species_name = bracketed.group("species") if bracketed else header
            species = constant_name("SPECIES", species_name)
            meta = info.get(species)
            moves, level = [], None
            for line in lines[1:]:
                if line.startswith("- "):
                    moves.append(constant_name("MOVE", line[2:].strip()))
                elif line.startswith("Level:"):
                    digits = re.search(r"\d+", line)
                    level = int(digits.group(0)) if digits else None
            mons.append(
                {
                    "species": species,
                    "name": meta["name"] if meta else species_name,
                    "pal": meta["icon_pal"] if meta else 0,
                    "level": level,
                    "item": constant_name("ITEM", held) if held else None,
                    "moves": moves,
                }
            )
        name_match = re.search(r"^Name: (.+)$", fields, re.M)
        group = groups.setdefault(
            pic,
            {
                "pic": pic,
                "class": ROSTER_CLASS_OVERRIDES.get(
                    pic, ROSTER_CLASSES.get(class_name, class_name)
                ),
                "teams": [],
            },
        )
        _, version = trainer_version(trainer_id)
        group["teams"].append(
            {
                "id": trainer_id,
                "version": version,
                "label": team_label(version),
                "mons": mons,
            }
        )
        if name_match:
            group["name"] = name_match.group(1).replace("&", " & ").title()
    ordered = [
        groups[pic]
        for pic in ROSTER_ORDER + sorted(set(groups) - set(ROSTER_ORDER))
        if pic in groups
    ]
    for group in ordered:
        group.setdefault("name", group["pic"])
        group["teams"].sort(key=team_order)
        group["teams"] = pruned_teams(group["teams"])
        words = [group["name"], group["class"]]
        for team in group["teams"]:
            words += [team["label"], team["id"].replace("_", " ").lower()]
            for mon in team["mons"]:
                words.append(mon["name"])
                if mon["item"]:
                    words.append(mon["item"].replace("_", " ").lower())
                words += [move.replace("_", " ").lower() for move in mon["moves"]]
        group["search"] = " ".join(words).lower()
    return ordered


def trainer_sprite_paths(pic):
    """(battle front pic, overworld sprite) PNGs for a Pic such as Leader Juan."""
    slug = slugify(pic)
    people = ROOT / "graphics/object_events/pics/people"
    front = ROOT / "graphics/trainers/front_pics" / f"{slug}.png"
    bare = re.sub(r"^(leader|elite_four|champion)_", "", slug)
    candidates = []
    if bare == "tate_and_liza":
        candidates.append(people / "gym_leaders" / "tate.png")
    if slug.startswith("elite_four_"):
        candidates.append(people / "elite_four" / f"{bare}.png")
    elif slug.startswith("leader_"):
        candidates.append(people / "gym_leaders" / f"{bare}.png")
    candidates += [people / f"{bare}.png", people / f"{slug}.png"]
    overworld = next((path for path in candidates if path.is_file()), None)
    return front, overworld


def trainer_sprite_uri(path, size):
    if path is None or not path.is_file():
        return None
    return indexed_png_uri(path, path.with_suffix(".pal"), size)


def rosters_block(groups, move_names, items, item_icons):
    """One collapsible pill per trainer: overworld sprite while closed, the
    battle front pic and every team the game can field once open."""

    def mon_row(mon):
        if mon["item"]:
            icon = (
                f'<img class="ico item" data-ico="{mon["item"]}" alt="">'
                if mon["item"] in item_icons
                else ""
            )
            held = (
                f'<span class="hold">{icon}'
                f'{html.escape(item_label(mon["item"], items))}</span>'
            )
        else:
            held = '<span class="hold none">&mdash;</span>'
        level = f'<span class="lvl">Lv {mon["level"]}</span>' if mon["level"] else ""
        moves = "".join(
            f'<li>{html.escape(move_label(move, move_names))}</li>' for move in mon["moves"]
        )
        return (
            '<div class="mon">'
            f'<img class="ico pico" data-ico="{mon["species"]}" alt="">'
            '<div class="moninfo"><div class="monhead">'
            f'<span class="monname">{html.escape(mon["name"])}</span>{level}{held}'
            f'</div><ul class="moves">{moves}</ul></div></div>\n'
        )

    by_pic = {group["pic"]: group for group in groups}
    blocks = []
    for group in groups:
        front, overworld = trainer_sprite_paths(group["pic"])
        ow_uri = trainer_sprite_uri(overworld, (16, 32))
        front_uri = trainer_sprite_uri(front, (64, 64))
        ow_html = f'<img class="ow" src="{ow_uri}" alt="">' if ow_uri else ""
        front_html = f'<img class="front" src="{front_uri}" alt="">' if front_uri else ""
        def team_card(team, label=None):
            levels = [mon["level"] for mon in team["mons"] if mon["level"]]
            span = f"Levels {min(levels)}&ndash;{max(levels)}" if levels else ""
            return (
                '          <div class="team">\n'
                f'            <h5>{html.escape(label or team["label"])}'
                f'<span class="note">{span}</span></h5>\n'
                '            <div class="mons">\n'
                + "".join(mon_row(mon) for mon in team["mons"])
                + "            </div>\n"
                "          </div>\n"
            )

        count = len(group["teams"])
        plural = "team" if count == 1 else "teams"
        rematch = next(
            (team for team in group["teams"] if team_label(team["version"]) == "Rematch"),
            None,
        )
        partner = by_pic.get(ROSTER_PARTNERS.get(group["pic"]))
        partner_rematch = (
            next(
                (team for team in partner["teams"] if team_label(team["version"]) == "Rematch"),
                None,
            )
            if partner
            else None
        )
        cards = [team_card(team) for team in group["teams"]]
        # The vanilla and updated-roster parties sit side by side behind a
        # divider; the rematch is centred underneath them.
        if rematch and partner_rematch:
            # Double battle: both trainers field three, so the rematch card
            # carries the partner's party beside our own.
            pfront, _ = trainer_sprite_paths(partner["pic"])
            pfront_uri = trainer_sprite_uri(pfront, (64, 64))
            partner_html = (
                f'<img class="front" src="{pfront_uri}" alt="">' if pfront_uri else ""
            )
            teams = ""
            others = [team_card(team) for team in group["teams"] if team is not rematch]
            if others:
                teams += '        <div class="teamrow">\n' + "".join(others) + "        </div>\n"
            teams += (
                '        <div class="teamrest duo">\n'
                f'          <div class="duohead">{front_html}{partner_html}'
                f'<span>Double battle with {html.escape(partner["name"])}</span></div>\n'
                '          <div class="duocards">\n'
                + team_card(rematch)
                + team_card(partner_rematch, f"{partner['name']}'s team")
                + "          </div>\n"
                "        </div>\n"
            )
        elif len(cards) >= 2:
            teams = '        <div class="teamrow">\n' + "".join(cards[:2]) + "        </div>\n"
            if cards[2:]:
                teams += (
                    '        <div class="teamrest">\n'
                    + "".join(cards[2:])
                    + "        </div>\n"
                )
        else:
            teams = "".join(cards)
        blocks.append(
            f'    <details class="rost" data-search="{html.escape(group["search"])}">\n'
            f'      <summary>{ow_html}<span>{html.escape(group["name"])}</span>'
            f'<span class="chip">{count} {plural}</span></summary>\n'
            '      <div class="rostbody">\n'
            f'        <div class="rosthead">{front_html}<div>'
            f'<div class="rostname">{html.escape(group["name"])}</div>'
            f'<div class="rostclass">{html.escape(group["class"])} &middot; {count} {plural}</div>'
            "</div></div>\n"
            + teams
            + "      </div>\n"
            "    </details>"
        )
    return "\n".join(blocks)


def form_base(species, known):
    """SPECIES_MEOWTH_GALAR -> SPECIES_MEOWTH; None for a stand-alone species."""
    base = species
    while "_" in base.replace("SPECIES_", ""):
        base = base.rsplit("_", 1)[0]
        if base in known:
            return base
    return None


def parse_maps():
    """Map id -> (display name, is_hoenn)."""
    maps = {}
    for path in (ROOT / "data/maps").iterdir():
        map_json = path / "map.json"
        if not map_json.is_file():
            continue
        data = json.loads(map_json.read_text(encoding="utf-8"))
        maps[data["id"]] = {
            "name": display_name(data.get("name", path.name)),
            "folder": path.name,
            "hoenn": data.get("region", REGION_IN_SCOPE) == REGION_IN_SCOPE,
        }
    return maps


# Hoenn in walkthrough order. Neither the map graph nor the wild tables carry
# this: the graph is shortest-path (Route 110 is two hops from Oldale) and the
# tables list routes first, towns last. An area is matched by name or by the
# parent name it starts with, so "Fallarbor Town Mart" rides with "Fallarbor
# Town" and "Underwater Route 126" with "Route 126".
STORY_ORDER = [
    "Littleroot Town",
    "Route 101",
    "Oldale Town",
    "Route 103",
    "Route 102",
    "Petalburg City",
    "Petalburg Grove",
    "Route 104",
    "Petalburg Woods",
    "Rustboro City",
    "Route 116",
    "Rusturf Tunnel",
    "Route 115",
    "Dewford Town",
    "Route 106",
    "Granite Cave",
    "Route 105",
    "Route 107",
    "Route 108",
    "Abandoned Ship",
    "Route 109",
    "Slateport City",
    "SSTidal",
    "Route 110",
    "New Mauville",
    "Mauville City",
    "Route 117",
    "Verdanturf Town",
    "Route 111",
    "Trainer Hill",
    "Mirage Tower",
    "Route 112",
    "Fiery Path",
    "Mt Chimney",
    "Jagged Pass",
    "Lavaridge Town",
    "Route 113",
    "Fallarbor Town",
    "Route 114",
    "Desert Underpass",
    "Meteor Falls",
    "Route 118",
    "Route 119",
    "Fortree City",
    "Route 120",
    "Scorched Slab",
    "Route 121",
    "Safari Zone",
    "Lilycove City",
    "Route 122",
    "Mt Pyre",
    "Route 123",
    "Magma Hideout",
    "Route 124",
    "Aqua Hideout",
    "Mossdeep City",
    "Route 125",
    "Shoal Cave",
    "Route 126",
    "Sootopolis City",
    "Cave Of Origin",
    "Route 127",
    "Route 128",
    "Seafloor Cavern",
    "Route 129",
    "Route 130",
    "Route 131",
    "Pacifidlog Town",
    "Sky Pillar",
    "Route 132",
    "Route 133",
    "Route 134",
    "Ever Grande City",
    "Victory Road",
    "Artisan Cave",
    "Battle Frontier",
    "Navel Rock",
]


def story_parent(area):
    """The walkthrough entry an area belongs to: "Dewford Town Gym" -> "Dewford
    Town", "Underwater Route 126" -> "Route 126". None when nothing matches."""
    key = area[len("Underwater "):] if area.startswith("Underwater ") else area
    for parent in STORY_ORDER:
        if key == parent or key.startswith(parent + " "):
            return parent
    return None


def story_rank(area):
    """Walkthrough position; a parent's own area comes before its children."""
    parent = story_parent(area)
    if parent is None:
        return None
    index = STORY_ORDER.index(parent)
    return index * 1000 + (0 if area == parent else 1)


def story_order(maps):
    """Area name -> walkthrough position, for the by-route tabs."""
    order = {}
    for meta in maps.values():
        if not meta["hoenn"]:
            continue
        rank = story_rank(meta["name"])
        if rank is not None:
            order[meta["name"]] = min(order.get(meta["name"], rank), rank)
    return order


def encounter_sources(maps):
    data = json.loads(read("src/data/wild_encounters.json"))
    group = data["wild_encounter_groups"][0]
    rates = {field["type"]: field["encounter_rates"] for field in group["fields"]}
    methods = {
        "land_mons": "Grass",
        "water_mons": "Surfing",
        "rock_smash_mons": "Rock Smash",
        "fishing_mons": "Fishing",
    }
    sources, warnings = [], []
    for encounter in group["encounters"]:
        map_id = encounter["map"]
        if map_id not in maps or not maps[map_id]["hoenn"]:
            continue
        for field, label in methods.items():
            table = encounter.get(field)
            if not table:
                continue
            slots = table["mons"]
            field_rates = rates[field]
            if len(slots) != len(field_rates):
                warnings.append(f"{map_id} {field}: {len(slots)} slots vs {len(field_rates)} rates")
            for slot, rate in zip(slots, field_rates):
                if slot["species"] in ("SPECIES_NONE", "SPECIES_EGG"):
                    continue
                if field == "fishing_mons":
                    chance = rate * 100.0 / FISHING_DENOM
                else:
                    chance = float(rate)
                sources.append(
                    {
                        "species": slot["species"],
                        "map": map_id,
                        "area": maps[map_id]["name"],
                        "method": label,
                        "min": slot["min_level"],
                        "max": slot["max_level"],
                        "chance": chance,
                        "rate": table.get("encounter_rate"),
                        "safari": "SAFARI" in map_id,
                    }
                )
    return sources, warnings


GIFT_RE = re.compile(r"^\s*(givemon|giveegg)\s+([A-Z0-9_]+)(?:\s*,\s*(\d+))?", re.M)
STATIC_RE = re.compile(r"^\s*setwildbattle\s+(SPECIES_[A-Z0-9_]+)(?:\s*,\s*(\d+))?", re.M)
EVENT_MON_RE = re.compile(r"^\s*seteventmon\s+(SPECIES_[A-Z0-9_]+)(?:\s*,\s*(\d+))?", re.M)


def script_sources(maps):
    sources, warnings = [], []
    for map_id, meta in maps.items():
        if not meta["hoenn"]:
            continue
        path = ROOT / "data/maps" / meta["folder"] / "scripts.inc"
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for match in GIFT_RE.finditer(text):
            species, level = match.group(2), match.group(3)
            if species == "PLAYER_STARTER_SPECIES":
                for starter in STARTER_SET:
                    sources.append(entry(starter, map_id, meta, "Starter", level))
                continue
            if not species.startswith("SPECIES_"):
                warnings.append(f"{map_id}: unresolved givemon argument {species}")
                continue
            method = "Gift" if match.group(1) == "givemon" else "Egg"
            sources.append(entry(species, map_id, meta, method, level))
        for match in STATIC_RE.finditer(text):
            sources.append(entry(match.group(1), map_id, meta, "Static", match.group(2)))
        # seteventmon spawns the legendary before BattleSetup_StartLegendaryBattle
        # (Navel Rock's Ho-Oh and Lugia, Birth Island's Deoxys, Faraway's Mew).
        for match in EVENT_MON_RE.finditer(text):
            sources.append(entry(match.group(1), map_id, meta, "Static", match.group(2)))
    return sources, warnings


def entry(species, map_id, meta, method, level):
    return {
        "species": species,
        "map": map_id,
        "area": meta["name"],
        "method": method,
        "min": int(level) if level else None,
        "max": int(level) if level else None,
        "chance": None,
        "rate": None,
        "safari": "SAFARI" in map_id,
    }


TRADE_ENTRY_RE = re.compile(r"\[INGAME_TRADE_([A-Z0-9_]+)\]\s*=\s*\{(.*?)\n    \},", re.S)
TRADE_ID_RE = re.compile(r"\b(INGAME_TRADE_[A-Z0-9_]+)\b")


def trade_sources(maps):
    """Trade id -> species, attributed to the map whose script offers it.

    The trade table alone names no location, and it also carries the Kanto
    (FRLG) trades; reading the scripts keeps a trade only where it is reachable
    in Hoenn.
    """
    text = read("src/data/trade.h")
    start = text.find("sIngameTrades[]")
    if start < 0:
        return []
    species = {}
    for entry in TRADE_ENTRY_RE.finditer(text[start:]):
        found = re.search(r"\.species\s*=\s*(SPECIES_[A-Z0-9_]+)", entry.group(2))
        if found:
            species["INGAME_TRADE_" + entry.group(1)] = found.group(1)
    sources = []
    for map_id, meta in maps.items():
        if not meta["hoenn"]:
            continue
        scripts = ROOT / "data/maps" / meta["folder"] / "scripts.inc"
        if not scripts.is_file():
            continue
        offered = set(TRADE_ID_RE.findall(scripts.read_text(encoding="utf-8", errors="replace")))
        for trade_id in sorted(offered):
            if trade_id not in species:
                continue
            sources.append(
                {
                    "species": species[trade_id],
                    "map": map_id,
                    "area": meta["name"],
                    "method": "Trade",
                    "min": None,
                    "max": None,
                    "chance": None,
                    "rate": None,
                    "safari": False,
                }
            )
    return sources


ITEM_BALL_GFX = "OBJ_EVENT_GFX_ITEM_BALL"
BERRY_TREE_GFX = "OBJ_EVENT_GFX_BERRY_TREE"
SET_BERRY_TREE_RE = re.compile(
    r"^\s*setberrytree\s+([A-Z0-9_]+)\s*,\s*BERRY_ID_([A-Z0-9_]+)\s*,", re.M
)
_BERRY_PLANTINGS = None


def berry_plantings():
    """Berry tree constant -> the berry item planted there on a new save."""
    global _BERRY_PLANTINGS
    if _BERRY_PLANTINGS is None:
        # Every berry has an ITEM_<BERRY>_BERRY twin; see ItemIdToBerryType.
        _BERRY_PLANTINGS = {
            tree: f"ITEM_{berry}_BERRY"
            for tree, berry in SET_BERRY_TREE_RE.findall(read("data/scripts/new_game.inc"))
        }
    return _BERRY_PLANTINGS
GIVE_ITEM_RE = re.compile(
    r"^\s*(?:giveitem|additem)\s+(ITEM_[A-Z0-9_]+)(?:\s*,\s*(\d+))?", re.M
)
GIFT_LABEL_RE = re.compile(r"^([A-Za-z0-9_]+)::", re.M)
MART_RE = re.compile(r"^\s*pokemart\s+([A-Za-z0-9_]+)", re.M)
MART_STOCK_RE = re.compile(r"^\s*\.2byte\s+(ITEM_[A-Z0-9_]+)", re.M)

ITEM_SOURCE_LABEL = {
    "ball": "Item ball",
    "hidden": "Hidden",
    "tree": "Berry tree",
    "gift": "Gift",
    "shop": "Shop",
}



def item_sources(maps):
    """Every item pickup on a Hoenn map: balls, hidden items, berries and gifts."""
    sources, seen = [], set()
    for map_id, meta in maps.items():
        if not meta["hoenn"]:
            continue
        folder = ROOT / "data" / "maps" / meta["folder"]

        def add(item, quantity, kind, where=None):
            item = (item or "").strip()
            if not item.startswith("ITEM_") or item == "ITEM_NONE":
                return
            key = (item, map_id, kind, where)
            if key in seen:
                return
            seen.add(key)
            sources.append(
                {
                    "item": item,
                    "map": map_id,
                    "area": meta["name"],
                    "kind": kind,
                    # None means the yield varies per pick; berry trees do that.
                    "quantity": quantity,
                }
            )

        map_json = folder / "map.json"
        if map_json.is_file():
            data = json.loads(map_json.read_text(encoding="utf-8"))
            # Item balls keep the item in trainer_sight_or_berry_tree_id; quantity,
            # when present, follows the constant after a comma.
            for event in data.get("object_events") or []:
                if event.get("graphics_id") == BERRY_TREE_GFX:
                    # A tree object carries a tree id, not an item, and only the
                    # trees planted on a new save hold a known berry; the rest
                    # are empty soil the player plants themselves.
                    tree = (event.get("trainer_sight_or_berry_tree_id") or "").strip()
                    berry = berry_plantings().get(tree)
                    if berry:
                        add(berry, None, "tree", (event.get("x"), event.get("y")))
                    continue
                if event.get("graphics_id") != ITEM_BALL_GFX:
                    continue
                parts = [part.strip() for part in (event.get("trainer_sight_or_berry_tree_id") or "").split(",")]
                quantity = int(parts[1]) if len(parts) > 1 and parts[1].isdigit() else 1
                add(parts[0], quantity, "ball", (event.get("x"), event.get("y")))
            for event in data.get("bg_events") or []:
                if event.get("type") == "hidden_item":
                    add(
                        event.get("item"),
                        int(event.get("quantity") or 1),
                        "hidden",
                        (event.get("x"), event.get("y")),
                    )
        scripts = folder / "scripts.inc"
        if scripts.is_file():
            # Gifts read a literal constant only; VAR_ arguments are runtime values.
            # One row per giving script, so two NPCs handing out the same berry stay two.
            text = scripts.read_text(encoding="utf-8", errors="replace")
            for match in GIVE_ITEM_RE.finditer(text):
                owner = None
                for label in GIFT_LABEL_RE.finditer(text, 0, match.start()):
                    owner = label.group(1)
                add(match.group(1), int(match.group(2) or 1), "gift", owner)
            # Shop stock: pokemart points at a .2byte list closed by
            # pokemartlistend. One row per item per map, so two clerks on the
            # same floor do not double a line.
            for mart in MART_RE.finditer(text):
                label = re.search(r"^\s*%s:" % re.escape(mart.group(1)), text, re.M)
                if label is None:
                    continue
                end = text.find("pokemartlistend", label.end())
                if end < 0:
                    continue
                for stock in MART_STOCK_RE.finditer(text, label.end(), end):
                    add(stock.group(1), 1, "shop")
    return sources


POCKET_LABEL = {
    "POCKET_POKE_BALLS": "Poké Balls",
    "POCKET_TM_HM": "TMs & HMs",
    "POCKET_BERRIES": "Berries",
    "POCKET_KEY_ITEMS": "Key items",
}

ITEM_SORT_LABEL = {
    "ITEM_TYPE_EVOLUTION_STONE": "Evolution stones",
    "ITEM_TYPE_EVOLUTION_ITEM": "Evolution items",
    # Potions, status and PP cures, vitamins, X items and one-shot battle items
    # are all used the same way, so they share one group.
    "ITEM_TYPE_HEALTH_RECOVERY": "Medicine & battle items",
    "ITEM_TYPE_STATUS_RECOVERY": "Medicine & battle items",
    "ITEM_TYPE_PP_RECOVERY": "Medicine & battle items",
    "ITEM_TYPE_STAT_BOOST_DRINK": "Medicine & battle items",
    "ITEM_TYPE_X_ITEM": "Medicine & battle items",
    "ITEM_TYPE_BATTLE_ITEM": "Medicine & battle items",
    "ITEM_TYPE_GROWTH": "Mulch",
    "ITEM_TYPE_FIELD_USE": "Field items",
    "ITEM_TYPE_HELD_ITEM": "Held items",
    "ITEM_TYPE_SPECIAL_HELD_ITEM": "Special held items",
    # Mail, contest scarves and the type/EV boosters are all just held items.
    "ITEM_TYPE_TYPE_BOOST_HELD_ITEM": "Held items",
    "ITEM_TYPE_EV_BOOST_HELD_ITEM": "Held items",
    "ITEM_TYPE_CONTEST_HELD_ITEM": "Held items",
    "ITEM_TYPE_MAIL": "Held items",
    "ITEM_TYPE_LEVEL_UP_ITEM": "Candies",
    "ITEM_TYPE_SELLABLE": "Valuables",
    "ITEM_TYPE_FOSSIL": "Fossils",
    "ITEM_TYPE_SHARD": "Shards",
    "ITEM_TYPE_FLUTE": "Flutes",
    "ITEM_TYPE_MEGA_STONE": "Mega stones",
    "ITEM_TYPE_Z_CRYSTAL": "Z-Crystals",
    "ITEM_TYPE_TERA_SHARD": "Tera shards",
    "ITEM_TYPE_GEM": "Gems",
    "ITEM_TYPE_PLATE": "Plates",
    "ITEM_TYPE_MEMORY": "Memories",
    "ITEM_TYPE_DRIVE": "Drives",
    "ITEM_TYPE_NECTAR": "Nectars",
    "ITEM_TYPE_INCENSE": "Held items",
    "ITEM_TYPE_RELIC": "Relics",
    "ITEM_TYPE_AUX_ITEM": "Aux items",
    "ITEM_TYPE_NATURE_MINT": "Mints",
    "ITEM_TYPE_STAT_BOOST_FEATHER": "Feathers",
    "ITEM_TYPE_STAT_BOOST_MOCHI": "Mochi",
}

# Common categories first, then whatever else the maps hand out, alphabetically.
ITEM_CATEGORY_ORDER = [
    "Poké Balls",
    "TMs & HMs",
    "Evolution stones",
    "Evolution items",
    "Medicine & battle items",
    "Field items",
    "Held items",
    "Berries",
    "Key items",
]


# A few items read better in a neighbouring group than in their own sortType.
# The two X items below carry no sortType at all in items.h, so they would land
# in "Other items" despite being ordinary battle items.
ITEM_CATEGORY_OVERRIDE = {
    "ITEM_STRANGE_SOUVENIR": "Evolution items",
    "ITEM_X_DEFEND": "Medicine & battle items",
    "ITEM_X_SPECIAL": "Medicine & battle items",
}


def item_category(item):
    """Bag pocket first; the finer sortType splits the plain Items pocket."""
    if item in ITEM_CATEGORY_OVERRIDE:
        return ITEM_CATEGORY_OVERRIDE[item]
    meta = item_table().get(item, {})
    pocket = meta.get("pocket", "")
    if pocket in POCKET_LABEL:
        return POCKET_LABEL[pocket]
    return ITEM_SORT_LABEL.get(meta.get("sort", ""), "Other items")


def item_category_key(name):
    if name in ITEM_CATEGORY_ORDER:
        return (ITEM_CATEGORY_ORDER.index(name), name)
    return (len(ITEM_CATEGORY_ORDER), name)


def count_items(amount):
    return f"{amount} item" if amount == 1 else f"{amount} items"


def item_source_text(source):
    label = ITEM_SOURCE_LABEL[source["kind"]]
    if source["quantity"] and source["quantity"] > 1:
        return f"{label} \u00d7{source['quantity']}"
    return label


def item_blocks(sources, area_order):
    """Markup for the two item tabs: one grouped by area, one by category."""
    names = item_names()
    moves = parse_move_names()
    # The item is named after the machine number ("TM09"), so the FOREACH_TM /
    # FOREACH_HM order is what ties it back to the move it teaches.
    machine_by_label = {machine: move for move, machine in parse_machines().items()}

    def label(item):
        return item_label(item, names)

    def taught(item):
        move = machine_by_label.get(label(item))
        return move_label(move, moves) if move else ""

    def icon(item):
        return f'<img class="ico" data-ico="{item}" alt="">'

    def note(s, category=False):
        text = taught(s["item"]) or (item_category(s["item"]) if category else "")
        return f'<span class="note">{html.escape(text)}</span>' if text else ""

    def row(s):
        # A berry tree gives a varying handful, so its count stays blank.
        amount = "" if s["quantity"] is None else s["quantity"]
        return (
            f'          <tr><td class="name">{icon(s["item"])}{html.escape(label(s["item"]))}'
            f'{note(s, category=True)}</td>'
            f'<td>{html.escape(ITEM_SOURCE_LABEL[s["kind"]])}</td>'
            f'<td class="c">{amount}</td></tr>\n'
        )

    def table(spots):
        return "      <table><tbody>\n" + "".join(row(s) for s in spots) + "      </tbody></table>"

    def sort_spots(spots):
        return sorted(
            spots,
            key=lambda s: (item_category_key(item_category(s["item"])), label(s["item"])),
        )

    def search_text(spots):
        return " ".join(
            f'{label(s["item"])} {taught(s["item"])} {item_category(s["item"])} {ITEM_SOURCE_LABEL[s["kind"]]}'
            for s in spots
        )

    areas = defaultdict(list)
    for source in sources:
        areas[source["area"]].append(source)

    # Interiors hang under the town or route they belong to: "Dewford Town"
    # holds the Gym, Hall and House 2, "Granite Cave" holds its floors.
    groups = defaultdict(lambda: {"own": [], "children": []})
    for area in areas:
        parent = story_parent(area)
        if parent is None:
            groups[area]["own"].append(area)
        elif area == parent:
            groups[parent]["own"].append(area)
        else:
            groups[parent]["children"].append(area)

    route_blocks = []
    for parent, parts in sorted(
        groups.items(),
        key=lambda pair: (
            story_rank(pair[0]) if story_rank(pair[0]) is not None else 10 ** 6,
            pair[0],
        ),
    ):
        own = sort_spots([spot for area in parts["own"] for spot in areas[area]])
        children = sorted(parts["children"])
        total = len(own) + sum(len(areas[child]) for child in children)
        search = [search_text(own)] + [search_text(areas[child]) for child in children]

        body = []
        if own:
            body.append(table(own))
        for child in children:
            child_spots = sort_spots(areas[child])
            # Underwater routes share their route's name; keep the qualifier so
            # "Route 126" does not list a second entry called "Route 126".
            key = child[len("Underwater "):] if child.startswith("Underwater ") else child
            rest = key[len(parent):].strip()
            short = f"Underwater {rest}".strip() if child.startswith("Underwater ") else (rest or child)
            body.append(
                f'      <details class="area sub" data-search="{html.escape(search_text(child_spots).lower())}">'
                f'<summary>{html.escape(short)}<span class="chip">{count_items(len(child_spots))}</span></summary>\n'
                + table(child_spots)
                + "\n      </details>"
            )
        route_blocks.append(
            f'    <details class="area" data-search="{html.escape(" ".join(search).lower())}">'
            f'<summary>{html.escape(parent)}<span class="chip">{count_items(total)}</span></summary>\n'
            + "\n".join(body)
            + "\n    </details>"
        )

    grouped = defaultdict(lambda: defaultdict(list))
    for source in sources:
        grouped[item_category(source["item"])][source["item"]].append(source)
    type_blocks = []
    for category, items in sorted(grouped.items(), key=lambda pair: item_category_key(pair[0])):
        rows = []
        for item, spots in sorted(items.items(), key=lambda pair: label(pair[0])):
            spots.sort(key=lambda s: (area_order.get(s["area"], 10 ** 6), s["area"]))
            locations = "".join(
                f'<li>{html.escape(s["area"])} '
                f'<span class="note">{html.escape(item_source_text(s))}</span></li>'
                for s in spots
            )
            rows.append(
                f'          <tr><td class="name">{icon(item)}{html.escape(label(item))}'
                f'{note(spots[0])}</td>'
                f'<td><ul>{locations}</ul></td><td class="c">{len(spots)}</td></tr>\n'
            )
        search = " ".join([category] + [f"{label(item)} {taught(item)}" for item in items])
        type_blocks.append(
            f'    <details class="area" data-search="{html.escape(search.lower())}">'
            f'<summary>{html.escape(category)}<span class="chip">{count_items(len(items))}</span></summary>\n'
            '      <table><thead><tr><th>Item</th><th>Locations</th>'
            '<th class="c">Found</th></tr></thead><tbody>\n'
            + "".join(rows)
            + "      </tbody></table>\n    </details>"
        )
    return "\n".join(route_blocks), "\n".join(type_blocks)


def families(info):
    """Connected components of the evolution graph."""
    parent = {species: species for species in info}

    def find(species):
        while parent[species] != species:
            parent[species] = parent[parent[species]]
            species = parent[species]
        return species

    def union(a, b):
        if a in parent and b in parent:
            ra, rb = find(a), find(b)
            if ra != rb:
                parent[rb] = ra

    for species, meta in info.items():
        for target in meta["evolutions"]:
            union(species, target)

    # A regional form belongs to its base species' family, not to its own.
    for species in info:
        base = form_base(species, info)
        if base:
            union(base, species)

    # Form constants that share one display name are one entry; Castform's
    # weather forms have no base constant to hang off, so this is the only link.
    by_name = defaultdict(list)
    for species, meta in info.items():
        by_name[meta["name"]].append(species)
    for group in by_name.values():
        for other in group[1:]:
            union(group[0], other)

    groups = defaultdict(list)
    for species in info:
        groups[find(species)].append(species)
    return list(groups.values())


def obtainable_species(family_members, info, by_species):
    """Direct sources, plus every descendant of a breedable line.

    Breeding yields the family's base stage, so a breedable source makes the
    base and everything evolving out of it reachable; an unbreedable source
    (legendary, paradox mon) only covers itself.
    """
    obtainable = {m for m in family_members if m in by_species}
    incoming = defaultdict(set)
    for species in family_members:
        for target in info[species]["evolutions"]:
            if target in family_members:
                incoming[target].add(species)

    def root(species):
        seen = set()
        while incoming[species] and species not in seen:
            seen.add(species)
            species = sorted(incoming[species])[0]
        return species

    def descendants(species):
        seen, stack = set(), [species]
        while stack:
            current = stack.pop()
            for target in info[current]["evolutions"]:
                if target in family_members and target not in seen:
                    seen.add(target)
                    stack.append(target)
        return seen

    for species in family_members:
        if species not in by_species:
            continue
        # Catching one is enough for everything it evolves into, even where the
        # species itself cannot breed (Magby, Elekid, most later-gen babies).
        obtainable |= descendants(species) | {species}
        if info[species]["breedable"]:
            obtainable |= descendants(root(species)) | {root(species)}
    return obtainable


def collapse_names(members, info, by_species):
    """One constant per display name (Unown's letters, Castform's forms)."""
    grouped = defaultdict(list)
    for member in members:
        grouped[info[member]["name"]].append(member)
    collapsed = []
    for group in grouped.values():
        group.sort(key=lambda m: (m not in by_species, len(m)))
        collapsed.append(group[0])
    return collapsed


def display_families(members, info, by_species):
    """(members, mirrored babies) per family entry.

    Pichu (172) evolves into Pikachu (25), so the baby is its own family entry
    and the older line keeps the base stage it shipped with as its heading. The
    baby is listed inside the older line as well, marked as its own entry;
    availability still counts across the split.
    """
    # Cosmetic forms collapse onto one constant per display name first, so a
    # form of a baby (Spiky-eared Pichu) follows its base into the split.
    by_name = defaultdict(list)
    for member in members:
        by_name[info[member]["name"]].append(member)
    rep_of, reps = {}, []
    for group in by_name.values():
        group.sort(key=lambda m: (m not in by_species, len(m)))
        for member in group:
            rep_of[member] = group[0]
        reps.append(group[0])

    def targets_of(member):
        return {rep_of.get(target, target) for target in info[member]["evolutions"]}

    babies = {
        member
        for member in reps
        if any(
            target in info
            and info[member]["dex"]
            and info[target]["dex"]
            and info[member]["dex"] > info[target]["dex"]
            for target in targets_of(member)
        )
    }
    assigned = [member for member in reps if member not in babies]
    parent = {member: member for member in assigned}

    def find(species):
        while parent[species] != species:
            parent[species] = parent[parent[species]]
            species = parent[species]
        return species

    def union(a, b):
        root_a, root_b = find(a), find(b)
        if root_a != root_b:
            parent[root_b] = root_a

    for member in assigned:
        for target in targets_of(member):
            if target in parent:
                union(member, target)
        base = form_base(member, info)
        if base in parent:
            union(base, member)

    # A baby with several evolutions (Tyrogue) keeps their lines together.
    for baby in babies:
        targets = [target for target in targets_of(baby) if target in parent]
        for other in targets[1:]:
            union(targets[0], other)

    groups = defaultdict(list)
    for member in assigned:
        groups[find(member)].append(member)
    families_out = []
    for group in groups.values():
        mirrored = [baby for baby in babies if any(target in group for target in targets_of(baby))]
        families_out.append((group, mirrored, []))
    for baby in babies:
        # The baby's own entry carries the forms it evolves into, so expanding
        # Wynaut still shows Wobbuffet.
        evolved = [target for target in targets_of(baby) if target in parent]
        families_out.append(([baby], [], evolved))
    return families_out


def family_base(family_members, info):
    """Heading species: the one nothing else in the group evolves from."""
    incoming = set()
    for member in family_members:
        for target in info[member]["evolutions"]:
            if target in family_members:
                incoming.add(target)
    candidates = [m for m in family_members if m not in incoming] or family_members
    return min(candidates, key=lambda m: (info[m]["dex"] or 9999, info[m]["name"]))


def build():
    maps = parse_maps()
    info = parse_species_info()
    wild, wild_warnings = encounter_sources(maps)
    scripts, script_warnings = script_sources(maps)
    sources = wild + scripts + trade_sources(maps)

    by_species = defaultdict(list)
    for source in sources:
        if source["species"] not in info:
            wild_warnings.append(f"unknown species constant {source['species']}")
            continue
        by_species[source["species"]].append(source)

    rows = []
    family_list = families(info)

    # Availability is decided on the whole evolution graph, so a later-added
    # baby still makes its evolved forms obtainable.
    obtainable_all = set()
    for members in family_list:
        obtainable_all |= obtainable_species(members, info, by_species)

    for members in family_list:
        directly = [m for m in members if m in by_species]
        if not directly and not any(info[m]["dex"] and info[m]["dex"] <= 386 for m in members):
            continue
        # Safari is a property of the whole evolution line, split entries
        # included: Pichu's Route 110 slot keeps Pikachu out of it, Psyduck's
        # Route 114 slot keeps Golduck out of it.
        line_sources = [s for m in members for s in by_species.get(m, [])]
        only_safari = bool(line_sources) and all(s["safari"] for s in line_sources)
        for family_members, babies, evolved in display_families(members, info, by_species):
            base = family_base(family_members, info)
            # Mirrored rows read in evolution order: a baby before the line it
            # belongs to, the forms it evolves into after it.
            listed = [(0, member, True) for member in babies]
            listed += [(1, member, False) for member in family_members]
            listed += [(2, member, True) for member in evolved]
            listed.sort(key=lambda item: (item[0], info[item[1]]["dex"] or 9999,
                                          info[item[1]]["name"]))
            for order, (_, member, mirrored_row) in enumerate(listed):
                meta = info[member]
                direct = by_species.get(member, [])
                if member in obtainable_all:
                    status = "safari" if only_safari else "complete"
                else:
                    status = "unobtainable"
                routes = {}
                for source_species in family_members + babies:
                    if source_species == member:
                        continue
                    for edge in info[source_species]["evolution_edges"]:
                        if edge["species"] != member:
                            continue
                        label = evolution_label(edge, item_names())
                        if not label:
                            continue
                        routes[(info[source_species]["name"], label)] = {
                            "from": info[source_species]["name"],
                            "label": label,
                            "item": edge["item"],
                        }
                outgoing, incoming = evolution_routes(member, info, item_names())
                rows.append(
                    {
                        "family": info[base]["name"],
                        "family_key": base,
                        "family_dex": info[base]["dex"],
                        "species": member,
                        "name": meta["name"],
                        "dex": meta["dex"],
                        "status": status,
                        "breedable": meta["breedable"],
                        "icon_pal": meta["icon_pal"],
                        "stats": meta["stats"],
                        "types": meta["types"],
                        "sources": direct,
                        "evolutions": [f"\u2192 {name}: {label}" for name, label in outgoing]
                        + [f"\u2190 {name}: {label}" for name, label in incoming],
                        "evolves_from": [f"{name} \u2192 {label}" for name, label in incoming],
                        "routes": list(routes.values()),
                        "mirrored": mirrored_row,
                        "order": order,
                        "note": SPECIES_NOTES.get(member),
                    }
                )

    member_statuses = defaultdict(set)
    for row in rows:
        if not row["mirrored"]:
            member_statuses[row["family_key"]].add(row["status"])
    family_status = {}
    for key, values in member_statuses.items():
        if values == {"complete"}:
            family_status[key] = "complete"
        elif values == {"safari"}:
            family_status[key] = "safari"
        elif values == {"unobtainable"}:
            family_status[key] = "unobtainable"
        else:
            family_status[key] = "partial"
    for row in rows:
        row["family_status"] = family_status[row["family_key"]]

    rows.sort(key=lambda r: (r["family_dex"] or 9999, r["family"], r["order"]))

    # Areas read in the order the player first reaches them (towns between the
    # routes that lead to them); anything the walk cannot reach falls back to
    # encounter-table order, then to the name.
    area_order = story_order(maps)
    for source in wild:
        area_order.setdefault(source["area"], 10 ** 6)
    warnings = wild_warnings + script_warnings
    return rows, warnings, area_order


STATUS_LABEL = {
    "complete": "Obtainable",
    "safari": "Safari only",
    "partial": "Partly obtainable",
    "unobtainable": "Unobtainable",
}


def level_text(source):
    if source["min"] is None:
        return ""
    if source["max"] and source["max"] != source["min"]:
        return f"Lv {source['min']}-{source['max']}"
    return f"Lv {source['min']}"


def chance_text(source):
    if source["chance"] is None:
        return ""
    value = round(source["chance"], 1)
    return f"{value:g}%"


def method_text(method):
    icon = METHOD_ICON.get(method)
    return f"{icon} {method}" if icon else method


def location_text(source):
    parts = [source["area"], method_text(source["method"])]
    level = level_text(source)
    if level:
        parts.append(level)
    chance = chance_text(source)
    if chance:
        parts.append(chance)
    return " - ".join(parts)


_PNG_CACHE = {}


def jasc_palette(path):
    lines = [
        line.strip()
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines()
        if line.strip()
    ]
    if len(lines) < 4 or not lines[0].startswith("JASC-PAL"):
        return None
    colors = []
    for line in lines[3:]:
        parts = line.split()
        if len(parts) >= 3:
            colors.append(tuple(int(part) for part in parts[:3]))
    return colors


def indexed_png_uri(png_path, palette_path, size):
    """GBA graphics are indexed PNGs with a JASC palette beside them."""
    if Image is None or not png_path.is_file():
        return None
    key = (str(png_path), size)
    if key in _PNG_CACHE:
        return _PNG_CACHE[key]
    uri = None
    palette = jasc_palette(palette_path) if palette_path.is_file() else None
    image = Image.open(png_path)
    if palette is None and image.mode == "P":
        # Shared sheets (the TM and HM discs) bake their palette into the .smol,
        # so the PNG's own PLTE holds it instead of a .pal beside the file.
        colors = image.getpalette() or []
        palette = [tuple(colors[i:i + 3]) for i in range(0, min(len(colors), 48), 3)]
    if palette:
        # Icon pixels are 16 palette entries; entry 0 is the GBA backdrop. The
        # sprite sheets stack two animation frames, so the crop takes the first.
        table = [(0, 0, 0, 0)] + [(c[0], c[1], c[2], 255) for c in palette[1:]]
        table.extend([(0, 0, 0, 0)] * (256 - len(table)))
        rgba = Image.new("RGBA", image.size)
        rgba.putdata([table[index] for index in image.tobytes()])
        rgba = rgba.crop((0, 0, size[0], size[1]))
        buffer = io.BytesIO()
        rgba.save(buffer, format="PNG", optimize=True)
        uri = "data:image/png;base64," + base64.b64encode(buffer.getvalue()).decode("ascii")
    _PNG_CACHE[key] = uri
    return uri


def icon_in(folder, pal_index):
    """Icons are 4bpp art sharing one of seven icon palettes."""
    shared = ROOT / "graphics/pokemon/icon_palettes" / f"pal{pal_index}.pal"
    if (folder / "icon.png").is_file():
        return indexed_png_uri(folder / "icon.png", shared, (32, 32))
    if (folder / "icon_gba.png").is_file():
        # GBA-style art uses the long-standing icon palette (pal1).
        gba = ROOT / "graphics/pokemon/icon_palettes/pal1.pal"
        return indexed_png_uri(folder / "icon_gba.png", gba, (32, 32))
    return None


def species_icon_uri(species, pal_index=0):
    """Party menu icon; regional forms live in a subfolder of the base species."""
    name = species[len("SPECIES_"):].lower()
    for suffix in ("_alola", "_galar", "_hisui", "_paldea"):
        if name.endswith(suffix):
            folder = ROOT / "graphics/pokemon" / name[: -len(suffix)] / suffix[1:]
            if (folder / "icon.png").is_file() or (folder / "icon_gba.png").is_file():
                return icon_in(folder, pal_index)
    parts = name.split("_")
    while parts:
        folder = ROOT / "graphics/pokemon" / "_".join(parts)
        if (folder / "icon.png").is_file() or (folder / "icon_gba.png").is_file():
            return icon_in(folder, pal_index)
        parts.pop()
    return None


def front_in(folder):
    """Battle front sprite; anim_front.png stacks its frames, so take the first."""
    for filename in ("anim_front.png", "front.png"):
        art = folder / filename
        if art.is_file():
            return indexed_png_uri(art, folder / "normal.pal", (64, 64))
    return None


def front_sprite_uri(species):
    name = species[len("SPECIES_"):].lower()
    for suffix in ("_alola", "_galar", "_hisui", "_paldea"):
        if name.endswith(suffix):
            uri = front_in(ROOT / "graphics/pokemon" / name[: -len(suffix)] / suffix[1:])
            if uri:
                return uri
    parts = name.split("_")
    while parts:
        uri = front_in(ROOT / "graphics/pokemon" / "_".join(parts))
        if uri:
            return uri
        parts.pop()
    return None


def camel_to_snake(name):
    """gItemIcon_StatusHeal -> status_heal, matching the graphics/items filenames."""
    name = re.sub(r"(?<=[a-z0-9])(?=[A-Z])", "_", name)
    return re.sub(r"(?<=[A-Z])(?=[A-Z][a-z])", "_", name).lower()


def item_icon_uri(item):
    """Items share icons, so the .iconPic symbol names the art, not the constant."""
    meta = item_table().get(item, {})

    def stem(field, prefix):
        symbol = meta.get(field) or ""
        return camel_to_snake(symbol[len(prefix):]) if symbol.startswith(prefix) else ""

    icon = stem("icon", "gItemIcon_")
    palette = stem("palette", "gItemIconPalette_")
    default = item[len("ITEM_"):].lower()
    candidates = [
        (icon, palette),
        (icon, icon),
        (default, palette),
        (default, default),
        (palette, palette),
    ]
    # Every TM shares graphics/items/icons/tm.png, every HM hm.png.
    if meta.get("pocket") == "POCKET_TM_HM":
        shared = "hm" if item.startswith("ITEM_HM_") else "tm"
        candidates.insert(0, (shared, shared))
    for png_name, pal_name in candidates:
        if not png_name or not pal_name:
            continue
        uri = indexed_png_uri(
            ROOT / "graphics/items/icons" / f"{png_name}.png",
            ROOT / "graphics/items/icon_palettes" / f"{pal_name}.pal",
            (24, 24),
        )
        if uri:
            return uri
    return ""


def write_tables(rows):
    header = ["family", "species", "dex", "status", "area", "method", "levels", "chance_pct", "sources"]
    table = []
    for row in rows:
        if row["mirrored"]:
            continue
        if not row["sources"]:
            table.append([row["family"], row["name"], row["dex"], STATUS_LABEL[row["status"]], "", "", "", "", 0])
            continue
        for source in row["sources"]:
            table.append(
                [
                    row["family"],
                    row["name"],
                    row["dex"],
                    STATUS_LABEL[row["status"]],
                    source["area"],
                    source["method"],
                    level_text(source),
                    chance_text(source).rstrip("%"),
                    1,
                ]
            )
    with (ART / "pokemon-locations.csv").open("w", newline="", encoding="utf-8") as fh:
        writer = csv.writer(fh, lineterminator="\n")
        writer.writerow(header)
        writer.writerows(table)
    with (ART / "pokemon-locations.tsv").open("w", newline="", encoding="utf-8") as fh:
        writer = csv.writer(fh, delimiter="\t", lineterminator="\n")
        writer.writerow(header)
        writer.writerows(table)


def route_groups(rows, area_order):
    """Area name -> method -> (row, source), in story order then by name."""
    areas = defaultdict(lambda: defaultdict(list))
    for row in rows:
        for source in row["sources"]:
            areas[source["area"]][source["method"]].append((row, source))
    return sorted(areas.items(), key=lambda item: (area_order.get(item[0], 10 ** 6), item[0]))


METHOD_ORDER = ["Grass", "Surfing", "Rock Smash", "Fishing", "Starter", "Gift", "Egg", "Static", "Trade"]

# A glyph per encounter method, so the tables can be scanned at a glance.
METHOD_ICON = {
    "Grass": "\U0001F33F",
    "Surfing": "\U0001F30A",
    "Rock Smash": "\U0001FAA8",
    "Fishing": "\U0001F3A3",
    "Starter": "\U0001F392",
    "Gift": "\U0001F381",
    "Egg": "\U0001F95A",
    "Static": "\u26A1",
    "Trade": "\U0001F501",
}


def render(rows, warnings, area_order):
    counts = defaultdict(int)
    for row in rows:
        counts[row["status"]] += 1
    family_count = len({row["family_key"] for row in rows})
    revision = subprocess.run(
        ["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, capture_output=True, text=True
    ).stdout.strip() or "unknown"
    today = datetime.date.today().isoformat()

    families_block = []
    current = None
    for row in rows:
        if row["family_key"] != current:
            if current is not None:
                families_block.append("      </tbody></table></details>")
            current = row["family_key"]
            status = row["family_status"]
            families_block.append(
                f'    <details class="fam" data-status="{status}" '
                f'data-search="{html.escape(row["family"].lower())}">\n'
                f'      <summary><span class="dot {status}"></span>{html.escape(row["family"])}'
                f'<span class="chip {status}">{STATUS_LABEL[status]}</span></summary>\n'
                "      <table><thead><tr><th>#</th><th>Species</th><th>Locations</th>"
                "<th class=\"c\">Breed</th></tr></thead><tbody>\n"
            )
        if row["sources"]:
            locations = "".join(
                f"<li>{html.escape(location_text(s))}</li>" for s in row["sources"]
            )
        elif row["routes"]:
            locations = "".join(
                f'<li class="evo">{html.escape(route["from"])}'
                f'<span class="arrow"> &rarr; </span>{html.escape(route["label"])}'
                + (
                    f'<img class="ico item" data-ico="{route["item"]}" alt="">'
                    if route["item"]
                    else ""
                )
                + "</li>"
                for route in row["routes"]
            )
        else:
            locations = '<li class="none">No source in Hoenn</li>'
        own_entry = ' <span class="note">own entry</span>' if row["mirrored"] else ""
        footnote = f'<div class="sub-note">{html.escape(row["note"])}</div>' if row["note"] else ""
        row_id = "" if row["mirrored"] else f' id="sp-{row["species"].lower()}"'
        families_block.append(
            f'        <tr{row_id} class="sp {row["status"]}" data-search="{html.escape(row["name"].lower())}">'
            f'<td class="dex">{row["dex"] or ""}</td>'
            f'<td class="name"><img class="ico" data-ico="{row["species"]}" alt="">'
            f'{html.escape(row["name"])}{own_entry}{footnote}</td>'
            f'<td><ul>{locations}</ul></td>'
            f'<td class="c">{"yes" if row["breedable"] else "no"}</td></tr>\n'
        )
    if current is not None:
        families_block.append("      </tbody></table></details>")

    routes_block = []
    for area, methods in route_groups(rows, area_order):
        body = []
        for method in METHOD_ORDER:
            if method not in methods:
                continue
            entries = sorted(methods[method], key=lambda item: (item[1]["chance"] or 0), reverse=True)
            rate = entries[0][1]["rate"]
            heading = method_text(method)
            if rate:
                heading += f'<span class="rate">{rate}% per step</span>'
            body.append(f'        <h3>{heading}</h3><table><tbody>')
            for row, source in entries:
                body.append(
                    f'          <tr class="sp {row["status"]}"><td class="dex">{row["dex"] or ""}</td>'
                    f'<td class="name"><img class="ico" data-ico="{row["species"]}" alt="">'
                    f'{html.escape(row["name"])}</td>'
                    f'<td>{html.escape(level_text(source))}</td>'
                    f'<td class="c">{html.escape(chance_text(source))}</td></tr>'
                )
            body.append("        </tbody></table>")
        routes_block.append(
            f'    <details class="area" data-search="{html.escape(area.lower())}">'
            f'<summary>{html.escape(area)}<span class="chip">{len(methods)} methods</span></summary>\n'
            + "\n".join(body)
            + "\n    </details>"
        )

    warning_block = ""
    if warnings:
        items = "".join(f"<li>{html.escape(w)}</li>" for w in warnings)
        warning_block = f'<details class="warn"><summary>{len(warnings)} data warnings</summary><ul>{items}</ul></details>'

    species_icons = {}
    for species, pal_index in sorted({(row["species"], row["icon_pal"]) for row in rows}):
        uri = species_icon_uri(species, pal_index)
        if uri:
            species_icons[species] = uri
    item_spots = item_sources(parse_maps())
    item_icon_names = {route["item"] for row in rows for route in row["routes"] if route["item"]}
    item_icon_names |= {spot["item"] for spot in item_spots}
    item_icons = {}
    for item in sorted(item_icon_names):
        uri = item_icon_uri(item)
        if uri:
            item_icons[item] = uri

    items_by_route, items_by_type = item_blocks(item_spots, area_order)

    # National dex tab: one tile per species, with the stats, learnsets and
    # locations the game data holds for it.
    dex_rows = []
    seen_species = set()
    for row in rows:
        if row["mirrored"] or row["species"] in seen_species:
            continue
        seen_species.add(row["species"])
        dex_rows.append(row)
    dex_rows.sort(key=lambda r: (r["dex"] or 9999, r["name"]))

    level_up = parse_level_up()
    egg_moves = parse_egg_moves()
    learnables = json.loads(read("src/data/pokemon/all_learnables.json"))
    move_names = parse_move_names()
    machines = parse_machines()

    dex_data, dex_cards = {}, []
    for row in dex_rows:
        species = row["species"]
        dex_data[species] = {
            "name": row["name"],
            "dex": row["dex"],
            "stats": row["stats"],
            "types": row["types"],
            "levelUp": [
                [level, move_label(move, move_names)]
                for level, move in lookup_learnset(level_up, species)
            ],
            "learn": learn_labels(
                teachable_moves(species, level_up, egg_moves, learnables), move_names, machines
            ),
            "locations": [location_text(source) for source in row["sources"]],
            "evolutions": row["evolutions"],
            "evolveFrom": row["evolves_from"],
        }
        art = front_sprite_uri(species)
        art_html = f'<img src="{art}" alt="">' if art else '<span class="noart"></span>'
        dex_cards.append(
            f'<button class="dexcard" data-species="{species}" data-status="{row["status"]}" '
            f'data-search="{html.escape(row["name"].lower())}">{art_html}'
            f'<span class="dexnum">{row["dex"] or ""}</span>'
            f'<span class="dexname">{html.escape(row["name"])}</span></button>'
        )

    changes = species_changes()
    changes_html = changes_block(changes)

    # Updated Rosters: every gym, Elite Four and champion party on the fork, with
    # each team's icons served from the same ICONS/ITEM_ICONS maps as the dex.
    rosters = parse_trainers()
    for group in rosters:
        for team in group["teams"]:
            for mon in team["mons"]:
                if mon["species"] not in species_icons:
                    uri = species_icon_uri(mon["species"], mon["pal"])
                    if uri:
                        species_icons[mon["species"]] = uri
                if mon["item"] and mon["item"] not in item_icons:
                    uri = item_icon_uri(mon["item"])
                    if uri:
                        item_icons[mon["item"]] = uri
    rosters_html = rosters_block(rosters, move_names, item_names(), item_icons)
    teams_total = sum(len(group["teams"]) for group in rosters)

    return f"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Pokemon OAR Documentation</title>
<style>
:root {{
  color-scheme: dark;
  --bg: #10151a; --panel: #161d24; --line: #26313a; --text: #dfe7ee; --muted: #91a2b1;
  --ok: #3fbf7f; --safari: #d8a63c; --bad: #d05f5f; --accent: #6fa8dc;
}}
* {{ box-sizing: border-box; }}
body {{ margin: 0; background: var(--bg); color: var(--text);
  font: 14px/1.5 system-ui, -apple-system, "Segoe UI", sans-serif; }}
header {{ padding: 20px 24px 12px; border-bottom: 1px solid var(--line); }}
h1 {{ margin: 0 0 4px; font-size: 20px; font-weight: 600; }}
.sub {{ color: var(--muted); font-size: 12px; }}
.counts {{ display: flex; gap: 8px; flex-wrap: wrap; margin-top: 12px; }}
.counts span {{ border: 1px solid var(--line); background: var(--panel); border-radius: 999px;
  padding: 3px 10px; font-size: 12px; }}
.groups {{ display: flex; gap: 6px; padding: 16px 24px 0; flex-wrap: wrap; }}
.groups button {{ padding: 7px 16px; font-size: 13px; font-weight: 600;
  border-radius: 6px 6px 0 0; }}
.groups button[aria-pressed="true"] {{ background: var(--panel);
  border-bottom-color: var(--panel); }}
.tabs {{ display: flex; gap: 6px; padding: 12px 24px; border-bottom: 1px solid var(--line);
  position: sticky; top: 0; background: var(--bg); z-index: 5; flex-wrap: wrap; }}
button {{ font: inherit; color: var(--text); background: var(--panel); border: 1px solid var(--line);
  border-radius: 6px; padding: 5px 12px; cursor: pointer; }}
button[aria-pressed="true"] {{ border-color: var(--accent); color: var(--accent); }}
input[type=search] {{ font: inherit; color: var(--text); background: var(--panel); flex: 1 1 220px;
  min-width: 160px; border: 1px solid var(--line); border-radius: 6px; padding: 6px 10px; }}
main {{ padding: 16px 24px 60px; max-width: 1100px; }}
details {{ background: var(--panel); border: 1px solid var(--line); border-radius: 8px;
  margin: 0 0 8px; }}
summary {{ cursor: pointer; padding: 8px 12px; display: flex; align-items: center; gap: 8px; }}
summary::marker {{ color: var(--muted); }}
table {{ width: 100%; border-collapse: collapse; }}
th, td {{ text-align: left; padding: 5px 12px; border-top: 1px solid var(--line);
  vertical-align: top; }}
th {{ color: var(--muted); font-weight: 500; font-size: 12px; text-transform: uppercase;
  letter-spacing: .04em; }}
.mico {{ font-size: 13px; margin-right: 2px; }}
td.c, th.c {{ text-align: right; }}
td.dex {{ color: var(--muted); width: 52px; font-variant-numeric: tabular-nums; }}
td.name {{ white-space: nowrap; font-weight: 550; }}
td ul {{ margin: 0; padding-left: 16px; color: var(--muted); }}
td ul li.none {{ list-style: none; margin-left: -16px; color: var(--bad); }}
.dot {{ width: 8px; height: 8px; border-radius: 50%; flex: none; }}
.dot.complete {{ background: var(--ok); }} .dot.safari {{ background: var(--safari); }}
.dot.unobtainable {{ background: var(--bad); }} .dot.partial {{ background: var(--accent); }}
.chip {{ margin-left: auto; font-size: 11px; color: var(--muted); border: 1px solid var(--line);
  border-radius: 999px; padding: 1px 8px; }}
.chip.complete {{ color: var(--ok); border-color: var(--ok); }}
.chip.safari {{ color: var(--safari); border-color: var(--safari); }}
.chip.unobtainable {{ color: var(--bad); border-color: var(--bad); }}
.chip.partial {{ color: var(--accent); border-color: var(--accent); }}
.ico {{ width: 24px; height: 24px; margin-right: 6px; vertical-align: -7px;
  image-rendering: pixelated; }}
.ico.item {{ width: 18px; height: 18px; margin: 0 0 0 4px; vertical-align: -4px; }}
td li.evo {{ list-style: none; margin-left: -16px; color: var(--muted); }}
td li.evo .arrow {{ color: var(--accent); }}
.note {{ color: var(--muted); font-size: 11px; font-weight: 400; }}
.sub-note {{ color: var(--muted); font-size: 11px; font-weight: 400; white-space: normal; }}
.area h3 {{ margin: 12px 12px 0; font-size: 12px; text-transform: uppercase; letter-spacing: .04em;
  color: var(--muted); display: flex; gap: 8px; align-items: baseline; }}
details.area.sub {{ background: rgba(255, 255, 255, .025); border: 0;
  border-top: 1px solid var(--line); border-radius: 0; margin: 0; }}
details.area.sub > summary {{ padding: 7px 12px 7px 20px; color: var(--text);
  font-size: 13px; font-weight: 600; list-style: none; }}
details.area.sub > summary::-webkit-details-marker {{ display: none; }}
details.area.sub > summary::before {{ content: "\\25B8"; color: var(--accent); font-size: 11px;
  width: 10px; margin-right: 0; }}
details.area.sub[open] > summary::before {{ content: "\\25BE"; }}
details.area.sub > summary:hover {{ background: rgba(111, 168, 220, .1); }}
details.area.sub .chip {{ font-weight: 400; }}
details.area.sub table {{ border-top: 1px solid var(--line); }}
.rate {{ text-transform: none; letter-spacing: 0; color: var(--accent); }}
.warn {{ border-color: var(--safari); }}
.dexgrid {{ display: grid; grid-template-columns: repeat(auto-fill, minmax(92px, 1fr)); gap: 8px; }}
.dexcard {{ display: flex; flex-direction: column; align-items: center; gap: 2px; padding: 8px 4px;
  background: var(--panel); border: 1px solid var(--line); border-radius: 8px; cursor: pointer; }}
.dexcard:hover {{ border-color: var(--accent); }}
.dexcard:focus-visible {{ outline: 2px solid var(--accent); outline-offset: 1px; }}
.dexcard img {{ width: 64px; height: 64px; image-rendering: pixelated; }}
.dexcard .noart {{ width: 64px; height: 64px; }}
.dexnum {{ color: var(--muted); font-size: 11px; font-variant-numeric: tabular-nums; }}
.dexname {{ font-size: 12px; font-weight: 550; text-align: center; }}
.dexview {{ position: fixed; inset: 0; z-index: 20; display: flex; align-items: center;
  justify-content: center; padding: 16px; background: rgba(6, 9, 12, .84); }}
.dexmodal {{ position: relative; width: min(1180px, 100%); max-height: 92vh; overflow: auto;
  padding: 18px 20px 22px; background: var(--panel); border: 1px solid var(--line);
  border-radius: 10px; }}
.dexhero {{ display: flex; flex-direction: column; align-items: center; gap: 2px; margin-bottom: 14px; }}
.dexhero img {{ width: 128px; height: 128px; image-rendering: pixelated; }}
.hname {{ font-size: 18px; font-weight: 600; }}
.hdex {{ color: var(--muted); font-size: 12px; font-variant-numeric: tabular-nums; }}
.htypes {{ display: flex; gap: 6px; flex-wrap: wrap; justify-content: center; margin-top: 6px; }}
.htypes:empty {{ display: none; }}
.type {{ display: inline-flex; align-items: center; padding: 2px 11px; border-radius: 999px;
  font-size: 11px; font-weight: 650; letter-spacing: .06em; text-transform: uppercase;
  color: #0d1116; background: var(--line);
  box-shadow: inset 0 0 0 1px rgba(255, 255, 255, .22), 0 1px 2px rgba(0, 0, 0, .35); }}
.type-normal {{ background: #a8a77a; }} .type-fire {{ background: #ee8130; }}
.type-water {{ background: #6390f0; }} .type-electric {{ background: #f7d02c; }}
.type-grass {{ background: #7ac74c; }} .type-ice {{ background: #96d9d6; }}
.type-fighting {{ background: #c22e28; }} .type-poison {{ background: #a33ea1; }}
.type-ground {{ background: #e2bf65; }} .type-flying {{ background: #a98ff3; }}
.type-psychic {{ background: #f95587; }} .type-bug {{ background: #a6b91a; }}
.type-rock {{ background: #b6a136; }} .type-ghost {{ background: #735797; }}
.type-dragon {{ background: #6f35fc; }} .type-dark {{ background: #705746; }}
.type-steel {{ background: #b7b7ce; }} .type-fairy {{ background: #d685ad; }}
.type-fighting, .type-poison, .type-ghost, .type-dragon, .type-dark {{ color: #f4f7fb; }}
.dexpanels {{ display: grid; grid-template-columns: repeat(4, minmax(0, 1fr)); gap: 16px; }}
.dexpanels h4 {{ margin: 0 0 6px; font-size: 12px; text-transform: uppercase; letter-spacing: .04em;
  color: var(--muted); }}
.dexpanels ul {{ margin: 0; padding-left: 16px; font-size: 13px; }}
.dexpanels li.none {{ list-style: none; margin-left: -16px; color: var(--muted); }}
.dexpanels li.evo {{ list-style: none; margin-left: -16px; color: var(--accent); }}
.dexpanels .scroll {{ max-height: 300px; overflow: auto; }}
.dexpanels table td {{ border: 0; padding: 1px 0; font-size: 13px; }}
.dexpanels table td.v {{ text-align: right; font-variant-numeric: tabular-nums; }}
.dexpanels tr.total td {{ border-top: 1px solid var(--line); font-weight: 600; }}
.dexclose {{ position: absolute; top: 6px; right: 8px; padding: 0 8px; line-height: 1.6; }}
a.more {{ display: inline-block; margin-top: 6px; color: var(--accent); }}
.pchart svg {{ display: block; width: 100%; max-width: 150px; margin: 0 auto 8px; }}
.pchart .ring {{ fill: none; stroke: var(--line); }}
.pchart .axis {{ stroke: var(--line); }}
.pchart .shape {{ fill: rgba(111, 168, 220, .35); stroke: var(--accent); }}
.pchart .plabel {{ fill: var(--muted); font-size: 9px; }}
.evo-half {{ width: 50%; margin-top: 12px; }}
@media (max-width: 560px) {{ .evo-half {{ width: 100%; }} }}
tr.flash {{ animation: flash 1.4s ease-out; }}
@keyframes flash {{ from {{ background: rgba(111, 168, 220, .3); }} to {{ background: transparent; }} }}
@media (max-width: 900px) {{ .dexpanels {{ grid-template-columns: repeat(2, minmax(0, 1fr)); }} }}
@media (max-width: 560px) {{ .dexpanels {{ grid-template-columns: 1fr; }} }}
.chg summary span {{ font-weight: 550; }}
.chgbody {{ display: flex; gap: 16px; padding: 2px 12px 12px; align-items: flex-start; }}
.chgart {{ flex: 0 0 72px; }}
.chgart img {{ width: 72px; height: 72px; image-rendering: pixelated; }}
.chginfo {{ flex: 1 1 auto; min-width: 0; }}
.chgtypes {{ display: flex; align-items: center; gap: 6px; flex-wrap: wrap; }}
.chgabil {{ display: flex; align-items: baseline; gap: 6px; flex-wrap: wrap;
  margin-top: 6px; font-size: 13px; }}
.chgarrow {{ color: var(--muted); margin: 0 2px; }}
.chgbars {{ margin-top: 10px; display: grid; gap: 4px; max-width: 480px; }}
.chgrow {{ display: grid; grid-template-columns: 62px 88px 1fr; align-items: center; gap: 8px; }}
.chglabel {{ color: var(--muted); font-size: 12px; }}
.chgval {{ font-size: 12px; text-align: right; font-variant-numeric: tabular-nums; }}
.chgold {{ color: var(--muted); }}
.chgval .chgarrow {{ margin: 0 3px; font-size: 11px; }}
.chgtotal {{ margin-top: 2px; padding-top: 6px; border-top: 1px solid var(--line); }}
.chgtotal .chglabel, .chgtotal .chgval {{ font-weight: 600; }}
.chgtrack {{ position: relative; height: 12px; border-radius: 3px;
  background: rgba(255, 255, 255, .05); overflow: hidden; }}
.chgbar {{ position: absolute; left: 0; top: 0; bottom: 0; background: var(--stat); }}
.chgghost {{ position: absolute; top: 0; bottom: 0;
  box-shadow: inset 0 0 0 1px rgba(255, 255, 255, .55);
  background: repeating-linear-gradient(45deg, rgba(255, 255, 255, .85) 0 4px,
    rgba(255, 255, 255, .12) 4px 8px);
  background: repeating-linear-gradient(45deg,
    color-mix(in srgb, var(--stat) 40%, #fff) 0 4px,
    color-mix(in srgb, var(--stat) 8%, transparent) 4px 8px); }}
/* Any decrease reads as a removal: the old-value span is hollow and outlined
   in the bar's own colour. Increases keep a hatch. */
.chgtrack.chgdown .chgghost {{
  background: transparent;
  box-shadow: inset 0 0 0 1px var(--stat); }}
/* On the BST row an increase is green rising stripes, a loss a red outline. */
.chgtotal .chgtrack.chgup .chgghost {{
  box-shadow: inset 0 0 0 1px rgba(86, 185, 106, .8);
  background: repeating-linear-gradient(45deg, rgba(86, 185, 106, .95) 0 4px,
    rgba(86, 185, 106, .15) 4px 8px); }}
.chgtotal .chgtrack.chgdown .chgghost {{
  box-shadow: inset 0 0 0 1px rgba(229, 83, 75, .8); }}
.rost summary .ow {{ width: 32px; height: 64px; image-rendering: pixelated; margin: -8px 0; }}
.rostbody {{ padding: 0 12px 12px; }}
.rosthead {{ display: flex; gap: 14px; align-items: center; padding-bottom: 4px; }}
.rosthead .front {{ width: 96px; height: 96px; image-rendering: pixelated; }}
.rostname {{ font-size: 16px; font-weight: 600; }}
.rostclass {{ color: var(--muted); font-size: 12px; }}
.team {{ border-top: 1px solid var(--line); margin-top: 8px; padding-top: 8px; }}
.teamrow {{ display: grid; grid-template-columns: 1fr 1fr; margin-top: 8px;
  border-top: 1px solid var(--line); }}
.teamrow .team {{ margin: 0; padding: 8px 14px 0 0; border-top: 0; }}
.teamrow .team + .team {{ border-left: 1px solid var(--line); padding: 8px 0 0 14px; }}
.teamrest {{ max-width: 520px; margin: 8px auto 0; border-top: 1px solid var(--line);
  padding-top: 8px; }}
.teamrest .team {{ margin: 0; padding: 0; border-top: 0; }}
.teamrest .team h5 {{ justify-content: center; }}
.teamrest.duo {{ max-width: none; }}
.duohead {{ display: flex; gap: 6px; align-items: center; justify-content: center; }}
.duohead .front {{ width: 64px; height: 64px; image-rendering: pixelated; }}
.duohead span {{ color: var(--muted); font-size: 11px; text-transform: uppercase;
  letter-spacing: .04em; }}
.duocards {{ display: grid; grid-template-columns: 1fr 1fr; }}
.duocards .team {{ margin: 0; padding: 8px 14px 0 0; border-top: 0; }}
.duocards .team + .team {{ border-left: 1px solid var(--line); padding: 8px 0 0 14px; }}
@media (max-width: 760px) {{
  .teamrow {{ grid-template-columns: 1fr; }}
  .teamrow .team {{ padding: 8px 0 0; }}
  .teamrow .team + .team {{ border-left: 0; border-top: 1px solid var(--line); margin-top: 8px; }}
  .duocards {{ grid-template-columns: 1fr; }}
  .duocards .team {{ padding: 8px 0 0; }}
  .duocards .team + .team {{ border-left: 0; border-top: 1px solid var(--line); margin-top: 8px; }}
}}
.team h5 {{ margin: 0 0 4px; font-size: 12px; text-transform: uppercase; letter-spacing: .04em;
  color: var(--muted); display: flex; gap: 8px; align-items: baseline; }}
.mon {{ display: grid; grid-template-columns: 32px 1fr; gap: 10px; padding: 6px 0; }}
.mon + .mon {{ border-top: 1px dashed var(--line); }}
.ico.pico {{ width: 32px; height: 32px; margin: 0; }}
.monhead {{ display: flex; gap: 10px; align-items: baseline; flex-wrap: wrap; }}
.monname {{ font-weight: 550; }}
.lvl {{ color: var(--muted); font-size: 12px; font-variant-numeric: tabular-nums; }}
.hold {{ display: inline-flex; align-items: center; gap: 2px; color: var(--muted); font-size: 12px; }}
.hold.none {{ opacity: .55; }}
.moves {{ display: flex; flex-wrap: wrap; gap: 2px 14px; margin: 3px 0 0; padding: 0;
  list-style: none; color: var(--muted); font-size: 12px; }}
.hidden {{ display: none !important; }}
.totop {{ position: fixed; right: 18px; bottom: 18px; width: 42px; height: 42px;
  display: grid; place-items: center; padding: 0; border-radius: 50%;
  background: var(--panel); border: 1px solid var(--line); color: var(--text);
  box-shadow: 0 4px 14px rgba(0, 0, 0, .45); z-index: 30; }}
.totop:hover {{ border-color: var(--accent); color: var(--accent); }}
.totop:focus-visible {{ outline: 2px solid var(--accent); outline-offset: 2px; }}
</style></head>
<body>
<header>
  <h1>Pokemon OAR Documentation</h1>
  <div class="sub">{len(rows)} species in {family_count} families, generated {today} from {revision}.
    Hoenn maps only; Kanto/FRLG excluded.</div>
  <div class="counts">
    <span>{len(item_spots)} item spots</span>
    <span>{len(warnings)} warnings</span>
  </div>
</header>
<div class="groups">
  <button data-group="pokemon" aria-pressed="true">Pokemon Locations</button>
  <button data-group="items" aria-pressed="false">Item Locations</button>
  <button data-group="info" aria-pressed="false">Information</button>
</div>
<div class="tabs">
  <button data-tab="family" data-group="pokemon" aria-pressed="true">By family</button>
  <button data-tab="route" data-group="pokemon" aria-pressed="false">By route</button>
  <button data-tab="dex" data-group="pokemon" aria-pressed="false">Dex order</button>
  <button data-tab="items-route" data-group="items" aria-pressed="false" class="hidden">By route</button>
  <button data-tab="items-type" data-group="items" aria-pressed="false" class="hidden">By type</button>
  <button data-tab="changes" data-group="info" aria-pressed="false" class="hidden">Pokemon Changes</button>
  <button data-tab="rosters" data-group="info" aria-pressed="false" class="hidden">Updated Rosters</button>
  <input type="search" id="q" placeholder="Search species, area or item">
  <button id="expand">Expand</button>
  <button id="collapse">Collapse</button>
</div>
<main>
{warning_block}
<section id="tab-family" data-group="pokemon">
{chr(10).join(families_block)}
</section>
<section id="tab-route" data-group="pokemon" class="hidden">
{chr(10).join(routes_block)}
</section>
<section id="tab-items-route" data-group="items" class="hidden">
{items_by_route}
</section>
<section id="tab-items-type" data-group="items" class="hidden">
{items_by_type}
</section>
<section id="tab-dex" data-group="pokemon" class="hidden">
  <div class="dexgrid">
{chr(10).join(dex_cards)}
  </div>
</section>
<section id="tab-changes" data-group="info" class="hidden">
  <p class="sub-note">{len(changes)} species differ from vanilla. Bars start at 0;
    a hatched bar marks a base stat the fork changed, drawn where the vanilla
    value was. The BST row uses its own 720 scale. Abilities are listed in
    declaration order, hidden slot last.</p>
{changes_html}
</section>
<section id="tab-rosters" data-group="info" class="hidden">
  <p class="sub-note">{len(rosters)} trainers, {teams_total} teams, read from
    src/data/trainers.party. Each trainer fields three parties: the vanilla team,
    the updated roster (beside it) and the post-Elite Four rematch below. A closed
    pill shows the trainer's overworld sprite; opening it shows the battle front
    pic, with each Pokemon's party sprite, moves and held item.</p>
{rosters_html}
</section>
</main>
<div id="dexview" class="dexview hidden" role="dialog" aria-modal="true" aria-labelledby="hname">
  <div class="dexmodal">
    <button class="dexclose" id="dexclose" aria-label="Close">&times;</button>
    <div class="dexhero"><img id="himg" alt=""><div class="hname" id="hname"></div>
      <div class="hdex" id="hdex"></div><div class="htypes" id="htypes"></div></div>
    <div class="dexpanels">
      <div><h4>Base stats</h4><div id="pchart" class="pchart"></div>
        <table><tbody id="pstats"></tbody></table></div>
      <div><h4>Level up</h4><div class="scroll"><ul id="plevel"></ul></div></div>
      <div><h4>TM/HM/Tutor</h4><div class="scroll"><ul id="plearn"></ul></div></div>
      <div><h4>Locations</h4><ul id="ploc"></ul>
        <div class="evo-half"><h4>Evolutions</h4><ul id="pevo"></ul></div></div>
    </div>
  </div>
</div>
<button class="totop" id="totop" type="button" aria-label="Back to top" title="Back to top">
  <svg viewBox="0 0 24 24" width="18" height="18" aria-hidden="true"><path d="M12 5v14M6 11l6-6 6 6" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/></svg>
</button>
<script>
const ICONS = {json.dumps(species_icons)};
const ITEM_ICONS = {json.dumps(item_icons)};
const DEX = {json.dumps(dex_data, separators=(",", ":"))};
document.querySelectorAll('img.ico[data-ico]').forEach(function (img) {{
  const src = ICONS[img.dataset.ico] || ITEM_ICONS[img.dataset.ico];
  if (src) img.src = src; else img.remove();
}});
const tabs = {{
  family: document.getElementById('tab-family'),
  route: document.getElementById('tab-route'),
  dex: document.getElementById('tab-dex'),
  'items-route': document.getElementById('tab-items-route'),
  'items-type': document.getElementById('tab-items-type'),
  changes: document.getElementById('tab-changes'),
  rosters: document.getElementById('tab-rosters'),
}};
let group = 'pokemon', tab = 'family', query = '';

function apply() {{
  document.querySelectorAll('section > details').forEach(function (box) {{
    const text = (box.dataset.search || '') + ' ' + Array.from(box.querySelectorAll('[data-search]'))
      .map(function (n) {{ return n.dataset.search || ''; }}).join(' ');
    const queryOk = !query || text.includes(query);
    box.classList.toggle('hidden', !queryOk);
    if (query) {{
      box.open = queryOk;
      box.querySelectorAll('details').forEach(function (inner) {{ inner.open = queryOk; }});
    }}
  }});
  document.querySelectorAll('.dexcard').forEach(function (card) {{
    const data = DEX[card.dataset.species] || {{ name: '' }};
    const text = (card.dataset.search || '') + ' ' + data.name.toLowerCase();
    card.classList.toggle('hidden', !(!query || text.includes(query)));
  }});
  document.querySelectorAll('#tab-route .area').forEach(function (box) {{
    const queryOk = !query || (box.dataset.search || '').includes(query);
    box.classList.toggle('hidden', !queryOk);
    if (query) {{ box.open = queryOk; }}
  }});
}}

function showTab(key) {{
  tab = key;
  document.querySelectorAll('[data-tab]').forEach(function (b) {{
    b.setAttribute('aria-pressed', String(b.dataset.tab === key));
  }});
  Object.keys(tabs).forEach(function (k) {{ tabs[k].classList.toggle('hidden', k !== key); }});
}}

function showGroup(key) {{
  group = key;
  document.querySelectorAll('.groups button').forEach(function (b) {{
    b.setAttribute('aria-pressed', String(b.dataset.group === key));
  }});
  document.querySelectorAll('[data-tab]').forEach(function (b) {{
    b.classList.toggle('hidden', b.dataset.group !== key);
  }});
  // Switching into a group lands on its first sub-tab.
  if (tabs[tab].dataset.group !== key) {{
    showTab(Object.keys(tabs).find(function (k) {{ return tabs[k].dataset.group === key; }}));
  }}
}}

document.querySelectorAll('[data-tab]').forEach(function (button) {{
  button.addEventListener('click', function () {{
    showTab(button.dataset.tab);
    document.getElementById('q').value = query;
  }});
}});

document.querySelectorAll('.groups button').forEach(function (button) {{
  button.addEventListener('click', function () {{ showGroup(button.dataset.group); }});
}});

showGroup(group);

document.getElementById('q').addEventListener('input', function (event) {{
  query = event.target.value.trim().toLowerCase();
  apply();
}});
document.getElementById('expand').addEventListener('click', function () {{
  document.querySelectorAll('section > details:not(.hidden)').forEach(function (d) {{
    d.open = true;
    d.querySelectorAll('details').forEach(function (inner) {{ inner.open = true; }});
  }});
}});
document.getElementById('collapse').addEventListener('click', function () {{
  document.querySelectorAll('details').forEach(function (d) {{ d.open = false; }});
}});

const dexView = document.getElementById('dexview');
const STAT_LABELS = ['HP', 'Attack', 'Defense', 'Sp. Atk', 'Sp. Def', 'Speed'];
// The pentagon plots the five battle stats; HP stays in the table above it.
const PENTA_STATS = [[1, 'Atk'], [2, 'Def'], [3, 'SpA'], [4, 'SpD'], [5, 'Spe']];
const STAT_SCALE = 200;

function statChart(stats) {{
  const center = 65, radius = 42;
  function point(angle, scale) {{
    return [center + Math.cos(angle) * radius * scale, center + Math.sin(angle) * radius * scale];
  }}
  function polygon(scale) {{
    return PENTA_STATS.map(function (entry, index) {{
      const p = point(-Math.PI / 2 + (index * 2 * Math.PI) / 5, scale);
      return p[0].toFixed(1) + ',' + p[1].toFixed(1);
    }}).join(' ');
  }}
  let svg = '<svg viewBox="0 0 130 130" role="img" aria-label="Base stat pentagon">';
  [0.4, 0.7, 1].forEach(function (ring) {{
    svg += '<polygon class="ring" points="' + polygon(ring) + '"/>';
  }});
  PENTA_STATS.forEach(function (entry, index) {{
    const angle = -Math.PI / 2 + (index * 2 * Math.PI) / 5;
    const outer = point(angle, 1);
    svg += '<line class="axis" x1="' + center + '" y1="' + center + '" x2="' +
      outer[0].toFixed(1) + '" y2="' + outer[1].toFixed(1) + '"/>';
  }});
  svg += '<polygon class="shape" points="' + PENTA_STATS.map(function (entry, index) {{
    const angle = -Math.PI / 2 + (index * 2 * Math.PI) / 5;
    const value = Math.min(stats[entry[0]], STAT_SCALE) / STAT_SCALE;
    const p = point(angle, value);
    return p[0].toFixed(1) + ',' + p[1].toFixed(1);
  }}).join(' ') + '"/>';
  PENTA_STATS.forEach(function (entry, index) {{
    const angle = -Math.PI / 2 + (index * 2 * Math.PI) / 5;
    const label = point(angle, 1.24);
    svg += '<text class="plabel" x="' + label[0].toFixed(1) + '" y="' +
      (label[1] + 2.5).toFixed(1) + '" text-anchor="middle">' + entry[1] + '</text>';
  }});
  document.getElementById('pchart').innerHTML = svg + '</svg>';
}}

function fillList(id, items) {{
  const list = document.getElementById(id);
  list.textContent = '';
  if (!items.length) {{
    const empty = document.createElement('li');
    empty.textContent = '\u2014';
    list.append(empty);
    return;
  }}
  items.forEach(function (text) {{
    const item = document.createElement('li');
    item.textContent = text;
    list.append(item);
  }});
}}

function openDex(species) {{
  const data = DEX[species];
  if (!data) return;
  const card = document.querySelector('.dexcard[data-species="' + species + '"]');
  const source = card ? card.querySelector('img') : null;
  const hero = document.getElementById('himg');
  if (source) {{
    hero.src = source.src;
    hero.style.visibility = 'visible';
  }} else {{
    hero.removeAttribute('src');
    hero.style.visibility = 'hidden';
  }}
  document.getElementById('hname').textContent = data.name;
  document.getElementById('hdex').textContent =
    data.dex ? '#' + String(data.dex).padStart(3, '0') : '';

  const typeBox = document.getElementById('htypes');
  typeBox.textContent = '';
  (data.types || []).forEach(function (name) {{
    const pill = document.createElement('span');
    pill.className = 'type type-' + name;
    pill.textContent = name;
    typeBox.append(pill);
  }});

  const stats = document.getElementById('pstats');
  stats.textContent = '';
  let total = 0;
  data.stats.forEach(function (value, index) {{
    total += value;
    const row = document.createElement('tr');
    const label = document.createElement('td');
    label.textContent = STAT_LABELS[index];
    const amount = document.createElement('td');
    amount.className = 'v';
    amount.textContent = value;
    row.append(label, amount);
    stats.append(row);
  }});
  const totalRow = document.createElement('tr');
  totalRow.className = 'total';
  const totalLabel = document.createElement('td');
  totalLabel.textContent = 'Total';
  const totalValue = document.createElement('td');
  totalValue.className = 'v';
  totalValue.textContent = total;
  totalRow.append(totalLabel, totalValue);
  stats.append(totalRow);
  statChart(data.stats);

  fillList('plevel', data.levelUp.map(function (entry) {{
    // Level 0 entries are the moves learned on evolving.
    return (entry[0] ? 'Lv ' + entry[0] : 'Evo') + ' ' + entry[1];
  }}));
  fillList('plearn', data.learn);
  fillList('pevo', data.evolutions.length ? data.evolutions : ['No evolution']);

  const locations = document.getElementById('ploc');
  locations.textContent = '';
  if (!data.locations.length) {{
    const empty = document.createElement('li');
    empty.className = 'none';
    empty.textContent = 'No wild locations';
    locations.append(empty);
    // Evolution-only species: name the pre-evolution and the method.
    data.evolveFrom.forEach(function (text) {{
      const item = document.createElement('li');
      item.className = 'evo';
      item.textContent = text;
      locations.append(item);
    }});
  }}
  data.locations.slice(0, 5).forEach(function (text) {{
    const item = document.createElement('li');
    item.textContent = text;
    locations.append(item);
  }});
  if (data.locations.length > 5) {{
    const item = document.createElement('li');
    const link = document.createElement('a');
    link.className = 'more';
    link.href = '#sp-' + species.toLowerCase();
    link.textContent = '+' + (data.locations.length - 5) + ' more locations';
    link.addEventListener('click', function (event) {{
      event.preventDefault();
      dexView.classList.add('hidden');
      location.hash = link.hash;
      openSpecies();
    }});
    item.append(link);
    locations.append(item);
  }}
  dexView.classList.remove('hidden');
}}

document.querySelectorAll('.dexcard').forEach(function (card) {{
  card.addEventListener('click', function () {{ openDex(card.dataset.species); }});
}});
document.getElementById('dexclose').addEventListener('click', function () {{
  dexView.classList.add('hidden');
}});
dexView.addEventListener('click', function (event) {{
  if (event.target === dexView) dexView.classList.add('hidden');
}});
document.addEventListener('keydown', function (event) {{
  if (event.key === 'Escape') dexView.classList.add('hidden');
}});

// +more locations jumps to the family tab with that entry revealed.
function openSpecies() {{
  const match = location.hash.match(/^#sp-(.+)$/);
  if (!match) return;
  const row = document.getElementById('sp-' + match[1]);
  if (!row) return;
  dexView.classList.add('hidden');
  showGroup('pokemon');
  showTab('family');
  query = '';
  document.getElementById('q').value = '';
  apply();
  const box = row.closest('details');
  if (box) box.open = true;
  row.scrollIntoView({{ block: 'center' }});
  row.classList.remove('flash');
  void row.offsetWidth;
  row.classList.add('flash');
}}

window.addEventListener('hashchange', openSpecies);
openSpecies();

document.getElementById('totop').addEventListener('click', function () {{
  window.scrollTo({{ top: 0, behavior: 'smooth' }});
}});
</script>
</body></html>
"""


def main():
    ART.mkdir(exist_ok=True)
    rows, warnings, area_order = build()
    write_tables(rows)
    page = render(rows, warnings, area_order)
    (ART / "pokemon-locations.html").write_text(page, encoding="utf-8")
    counts = defaultdict(int)
    for row in rows:
        counts[row["status"]] += 1
    families = len({row["family_key"] for row in rows})
    print(f"{len(rows)} species, {families} families: "
          f"{counts['complete']} obtainable / {counts['safari']} safari / "
          f"{counts['unobtainable']} unobtainable")
    for warning in warnings:
        print("warning:", warning)


if __name__ == "__main__":
    main()
