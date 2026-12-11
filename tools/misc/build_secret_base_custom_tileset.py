#!/usr/bin/env python3
"""Build the secret base custom tileset pair.

The vanilla secret base rooms keep their wall/floor art in the per-theme
secondary tileset (83 tiles) and every decoration in the shared primary
tileset (up to 512 tiles).  The custom pair swaps that split so the art the
map author paints with sits where they expect it:

  * primary/secret_base_custom holds the room art: the tree theme's tiles as
    they are, the cave theme's wall blocks drawn on a light grey palette in
    two copies (one untouched reference, one live set the wall metatiles
    use), the cave theme's floor on the same grey palette, the shrub theme's
    floor for the golden flooring block, and the v1 3x3 berry patch
    (general's soft soil with the shrub gold fringe).
  * secondary/secret_base_custom holds every vanilla decoration tile,
    unchanged, plus the metatile table.  Background entries point at the
    primary sheet; decoration entries point at the copied art.

Metatile ids keep their vanilla meaning, so the existing base layouts, the
decoration placement tables and the 3x3 patch all keep working.  These ids
are appended after the vanilla 324:

  0x344          golden shrub floor
  0x345-0x34D    berry patch 3x3, row-major
  0x34E          grey cave floor
  0x34F-0x37B    the 45 wall-background metatiles repeated on the original
                 tree art (palette 6), so rooms can use either wall style

Palette slots (secondary files 06-12 load into slots 6-12):

  6   tree theme palette      tree floor, tree walls and untouched tree art
  7   light grey cave palette grey cave walls and cave floor
  8   shrub theme palette     golden shrub floor
  9   general palette 3       berry patch dirt, with the golden floor's
                              three golds added in slots 1-3 so the fringe
                              matches the floor without recolouring the dirt

The primary tileset keeps vanilla/secret_base's palettes 01-05 so the copied
decoration art renders in its original colours.  Palette 00 is the tree
palette instead: that is the palette map editors show the primary tiles with,
and no metatile uses palette 0.

Run from the repository root (needs Pillow).
"""

import os
import struct
import sys

from PIL import Image

BASE = "data/tilesets/secondary/secret_base"
CUSTOM_PRIMARY = "data/tilesets/primary/secret_base_custom"
CUSTOM_SECONDARY = "data/tilesets/secondary/secret_base_custom"
VANILLA_PRIMARY = "data/tilesets/primary/secret_base"
GENERAL = "data/tilesets/primary/general"

METATILE_COUNT = 324
TREE_TILES = 83
TILES_PER_SHEET = 512
THEME_PALETTE = 6

FLOOR_METATILE = 4
FLOOR_TILES = (36, 37, 52, 53)
GREY_FLOOR_ID = 0x34E
TREE_WALL_ID = 0x34F

# Background signatures drawn as walls in the vanilla theme sheets.  Every
# other background is floor, a floor variant or a structure that stays tree.
WALL_SIGNATURES = {
    (514, 515, 530, 531),
    (516, 517, 532, 533),
    (518, 519, 534, 535),
    (520, 521, 536, 537),
    (522, 523, 542, 543),
    (524, 525, 540, 541),
    (544, 545, 560, 561),
    (546, 547, 562, 563),
    (550, 551, 566, 567),
    (552, 553, 568, 569),
    (554, 555, 570, 571),
    (556, 557, 572, 573),
    (526, 527, 542, 543),
    (558, 559, 542, 543),
    (574, 575, 542, 543),
    (576, 577, 592, 593),
}

# red_cave palette 06 -> a light grey ramp.  Index 0 is transparent in tiles.
CAVE_GREY = [
    (0, 0, 0),
    (77, 77, 85),
    (216, 216, 224),
    (188, 188, 196),
    (160, 160, 168),
    (132, 132, 140),
    (232, 232, 240),
    (204, 204, 212),
    (176, 176, 184),
    (148, 148, 156),
    (40, 40, 46),
    (96, 96, 104),
    (124, 124, 132),
    (240, 240, 248),
    (252, 252, 255),
    (255, 255, 255),
]

# The v1 3x3 berry patch: general's soft soil, grass ring repainted into the
# shrub palette's gold ramp.
PATCH_METATILES = ((259, 260, 261), (267, 268, 269), (275, 276, 277))
PATCH_BEHAVIOR = 160  # MB_BERRY_TREE_SOIL
# General grass palette indices 12-15 in order of decreasing brightness, and
# the palette-3 blend indices that reuse those same colours at the grass/dirt
# edge.  Both map onto the gold ramp added to palette 9 slots 1-4, so the
# fringe matches the golden floor while every dirt index (8-14) keeps the
# general palette-3 colour it has in the centre tile.
GRASS_GOLD = {12: 1, 13: 2, 14: 3}
BLEND_GOLD = {7: 1, 15: 2, 6: 3}
SOIL_SLOT = 9
GOLD_SLOT = 8

GOLD_FLOOR_ID = 0x344
BERRY_PATCH_ID = 0x345


def read_indexed(path):
    image = Image.open(path)
    if image.mode != "P":
        sys.exit(f"{path}: expected an indexed PNG, got {image.mode}")
    width, height = image.size
    if width % 8 or height % 8:
        sys.exit(f"{path}: size {width}x{height} is not a tile grid")
    pixels = image.load()
    return [bytes(pixels[(i % 16) * 8 + x, (i // 16) * 8 + y]
                  for y in range(8) for x in range(8))
            for i in range((width // 8) * (height // 8))], image


def read_palette(path):
    with open(path) as f:
        lines = [line.strip() for line in f if line.strip()]
    if lines[0] != "JASC-PAL" or int(lines[2]) != 16:
        sys.exit(f"{path}: expected a 16-colour JASC palette")
    return [tuple(int(value) for value in line.split()) for line in lines[3:19]]


def floor_gold_ramp(shrub_tiles, floor_tiles, palette):
    """Bright-to-dark gold colours actually used by the golden floor."""
    colors = []
    for source in floor_tiles:
        for value in shrub_tiles[source]:
            if not value:
                continue
            color = palette[value]
            if color[0] > color[1] > color[2] and color not in colors:
                colors.append(color)
    colors.sort(key=sum, reverse=True)
    if len(colors) < 3:
        sys.exit("shrub palette does not provide three gold shades")
    return colors


def write_palette(path, colors):
    with open(path, "w", newline="") as f:
        f.write("JASC-PAL\r\n0100\r\n16\r\n")
        for red, green, blue in colors:
            f.write(f"{red} {green} {blue}\r\n")


def read_metatiles(path):
    with open(path, "rb") as f:
        data = f.read()
    return [struct.unpack_from("<8H", data, offset)
            for offset in range(0, len(data), 16)]


def read_attributes(path):
    with open(path, "rb") as f:
        data = f.read()
    return [struct.unpack_from("<H", data, offset)[0]
            for offset in range(0, len(data), 2)]


def write_tiles(atlas, path, palette_image):
    rows = (len(atlas) + 15) // 16
    image = Image.new("P", (128, rows * 8))
    image.putpalette(palette_image.getpalette())
    pixels = image.load()
    for i, tile in enumerate(atlas):
        origin_x = (i % 16) * 8
        origin_y = (i // 16) * 8
        for y in range(8):
            for x in range(8):
                pixels[origin_x + x, origin_y + y] = tile[y * 8 + x]
    image.save(path)


def main():
    tree_tiles, tree_image = read_indexed(os.path.join(BASE, "tree",
                                                       "tiles.png"))
    cave_tiles, _ = read_indexed(os.path.join(BASE, "red_cave", "tiles.png"))
    shrub_tiles, _ = read_indexed(os.path.join(BASE, "shrub", "tiles.png"))
    vanilla_tiles, _ = read_indexed(os.path.join(VANILLA_PRIMARY,
                                                 "tiles.png"))
    general_tiles, _ = read_indexed(os.path.join(GENERAL, "tiles.png"))

    metatiles = read_metatiles(os.path.join(BASE, "metatiles.bin"))
    attributes = read_attributes(os.path.join(BASE, "metatile_attributes.bin"))
    if len(metatiles) != METATILE_COUNT or len(attributes) != METATILE_COUNT:
        sys.exit("vanilla secret base table is not 324 entries")
    if len(vanilla_tiles) < TILES_PER_SHEET:
        sys.exit("vanilla primary sheet is smaller than 512 tiles")
    if len(tree_tiles) < TREE_TILES:
        sys.exit("tree sheet is smaller than 83 tiles")

    os.makedirs(os.path.join(CUSTOM_PRIMARY, "palettes"), exist_ok=True)
    os.makedirs(os.path.join(CUSTOM_SECONDARY, "palettes"), exist_ok=True)

    shrub_palette = read_palette(os.path.join(BASE, "shrub", "palettes",
                                              "06.pal"))
    gold_ramp = floor_gold_ramp(shrub_tiles, FLOOR_TILES, shrub_palette)

    # Primary atlas: the tree theme as-is, a reference copy of the cave wall
    # tiles, the gold floor, the grey cave floor, then a second wall copy that
    # the metatiles actually use.  Hand edits to that live copy show up in the
    # room; the reference copy stays pristine.
    atlas = list(tree_tiles[:TREE_TILES])
    wall_reference = {}
    for signature in sorted(WALL_SIGNATURES):
        for value in signature:
            source = value - 512
            if source not in wall_reference:
                wall_reference[source] = len(atlas)
                atlas.append(cave_tiles[source])

    gold_floor = [len(atlas) + i for i in range(len(FLOOR_TILES))]
    for source in FLOOR_TILES:
        atlas.append(shrub_tiles[source])

    cave_floor = {}
    for value in metatiles[FLOOR_METATILE][:4]:
        source = (value & 0x3FF) - 512
        if source not in cave_floor:
            cave_floor[source] = len(atlas)
            atlas.append(cave_tiles[source])

    wall_tiles = {}
    for source in wall_reference:
        wall_tiles[source] = len(atlas)
        atlas.append(cave_tiles[source])

    index_by_art = {}

    def intern(tile):
        if tile not in index_by_art:
            index_by_art[tile] = len(atlas)
            atlas.append(tile)
        return index_by_art[tile]

    # The 3x3 berry patch, on the general art, with the grass ring moved to
    # the shrub gold ramp and the soil kept on general palette 3.
    general_metatiles = read_metatiles(os.path.join(GENERAL, "metatiles.bin"))
    general_attributes = read_attributes(os.path.join(GENERAL,
                                                      "metatile_attributes.bin"))
    if general_attributes[268] & 0xFF != PATCH_BEHAVIOR:
        sys.exit(f"{GENERAL} metatile 268 is not berry soil")

    def recolour(tile, mapping):
        return bytes(mapping.get(value, value) if value else 0
                     for value in tile)

    patch_entries = []
    patch_attributes = []
    for row in PATCH_METATILES:
        for metatile in row:
            entry = []
            for value in general_metatiles[metatile][:4]:
                tile = value & 0x3FF
                if tile == 0:
                    entry.append(0)
                    continue
                palette = (value >> 12) & 0xF
                art = general_tiles[tile]
                if palette == 2:
                    mapped = recolour(art, GRASS_GOLD)
                elif palette == 3:
                    mapped = recolour(art, BLEND_GOLD)
                else:
                    sys.exit(f"general metatile {metatile}: unexpected "
                             f"palette {palette}")
                entry.append((SOIL_SLOT << 12) | (value & 0x0C00)
                             | intern(mapped))
            patch_entries.append(tuple(entry) + (0, 0, 0, 0))
            patch_attributes.append(general_attributes[metatile])

    if len(atlas) > TILES_PER_SHEET:
        sys.exit(f"primary atlas needs {len(atlas)} tiles, limit is "
                 f"{TILES_PER_SHEET}")
    atlas.extend([bytes(64)] * (TILES_PER_SHEET - len(atlas)))

    # Secondary metatile table: background entries move to the primary sheet,
    # decoration entries move to the copied vanilla decoration art.
    output = []
    for metatile in metatiles:
        signature = tuple(value & 0x3FF for value in metatile[:4])
        is_wall = signature in WALL_SIGNATURES
        entry = []
        for value in metatile[:4]:
            tile = value & 0x3FF
            if tile == 0:
                entry.append(0)
                continue
            if not 512 <= tile < 512 + TREE_TILES:
                sys.exit(f"background tile {tile} is outside the theme sheet")
            source = tile - 512
            palette = (value >> 12) & 0xF
            if is_wall:
                tile = wall_tiles[source]
                palette = 7
            else:
                tile = source
            entry.append((palette << 12) | (value & 0x0C00) | tile)
        for value in metatile[4:8]:
            tile = value & 0x3FF
            if tile == 0:
                entry.append(0)
                continue
            if tile >= TILES_PER_SHEET:
                sys.exit(f"decoration tile {tile} does not fit the primary "
                         "sheet")
            entry.append((value & 0xFC00) | (512 + tile))
        output.append(tuple(entry))

    output_attributes = list(attributes)

    # Golden shrub flooring block.
    gold_floor_entry = tuple((GOLD_SLOT << 12) | tile for tile in gold_floor) \
        + (0, 0, 0, 0)
    output.append(gold_floor_entry)
    output_attributes.append(attributes[FLOOR_METATILE])

    # Berry patch 3x3 block.
    if len(output) != BERRY_PATCH_ID - 0x200:
        sys.exit("berry patch ids moved")
    output.extend(patch_entries)
    output_attributes.extend(patch_attributes)

    # Grey cave floor on the light grey palette.
    if len(output) != GREY_FLOOR_ID - 0x200:
        sys.exit("grey floor id moved")
    grey_floor_entry = tuple((7 << 12) | (value & 0x0C00)
                             | cave_floor[(value & 0x3FF) - 512]
                             for value in metatiles[FLOOR_METATILE][:4]) \
        + (0, 0, 0, 0)
    output.append(grey_floor_entry)
    output_attributes.append(attributes[FLOOR_METATILE])

    # Every wall-background metatile again, on the original tree art.  That
    # gives the room tree walls and puts the wall decorations (posters and
    # friends) on the green background too.
    if len(output) != TREE_WALL_ID - 0x200:
        sys.exit("tree wall ids moved")
    tree_wall_entries = []
    tree_wall_attributes = []
    for index, metatile in enumerate(metatiles):
        signature = tuple(value & 0x3FF for value in metatile[:4])
        if signature not in WALL_SIGNATURES:
            continue
        entry = []
        for value in metatile[:4]:
            tile = value & 0x3FF
            if tile == 0:
                entry.append(0)
                continue
            entry.append((THEME_PALETTE << 12) | (value & 0x0C00)
                         | (tile - 512))
        entry.extend(output[index][4:])
        tree_wall_entries.append(tuple(entry))
        tree_wall_attributes.append(attributes[index])
    if len(tree_wall_entries) != 45:
        sys.exit(f"expected 45 wall metatiles, got {len(tree_wall_entries)}")
    output.extend(tree_wall_entries)
    output_attributes.extend(tree_wall_attributes)

    if len(output) > TILES_PER_SHEET:
        sys.exit(f"secondary metatile table needs {len(output)} entries")

    # Primary palettes are vanilla's, so the copied decoration art keeps its
    # colours; only files 00-05 are loaded from this tileset.  Palette 00 is
    # the tree palette so map editors, which preview the primary sheet with
    # palette 0, draw the tree and cave room art in its real colours instead
    # of the blue general palette.
    for index in range(16):
        if index == 0:
            colors = read_palette(os.path.join(BASE, "tree", "palettes",
                                               "06.pal"))
        else:
            colors = read_palette(os.path.join(VANILLA_PRIMARY, "palettes",
                                               f"{index:02d}.pal"))
        write_palette(os.path.join(CUSTOM_PRIMARY, "palettes",
                                   f"{index:02d}.pal"), colors)

    tree_palettes = [read_palette(os.path.join(BASE, "tree", "palettes",
                                               f"{index:02d}.pal"))
                     for index in range(16)]
    secondary_palettes = list(tree_palettes)
    secondary_palettes[THEME_PALETTE] = read_palette(
        os.path.join(BASE, "tree", "palettes", "06.pal"))
    secondary_palettes[7] = CAVE_GREY
    secondary_palettes[GOLD_SLOT] = read_palette(
        os.path.join(BASE, "shrub", "palettes", "06.pal"))
    soil_palette = read_palette(os.path.join(GENERAL, "palettes", "03.pal"))
    for index, color in enumerate(gold_ramp, start=1):
        soil_palette[index] = color
    secondary_palettes[SOIL_SLOT] = soil_palette
    for index, colors in enumerate(secondary_palettes):
        write_palette(os.path.join(CUSTOM_SECONDARY, "palettes",
                                   f"{index:02d}.pal"), colors)

    # Both sheets are padded to the full 512 tiles so the uncompressed
    # loader's fixed copy never reads past the array.
    secondary_atlas = list(vanilla_tiles[:TILES_PER_SHEET])
    if len(secondary_atlas) < TILES_PER_SHEET:
        secondary_atlas.extend([bytes(64)] * (TILES_PER_SHEET
                                              - len(secondary_atlas)))

    write_tiles(atlas, os.path.join(CUSTOM_PRIMARY, "tiles.png"), tree_image)
    write_tiles(secondary_atlas, os.path.join(CUSTOM_SECONDARY, "tiles.png"),
                tree_image)

    # The primary metatile table only holds the map border placeholders; the
    # room's metatiles are all secondary ids.
    with open(os.path.join(CUSTOM_PRIMARY, "metatiles.bin"), "wb") as f:
        f.write(bytes(32))
    with open(os.path.join(CUSTOM_PRIMARY, "metatile_attributes.bin"),
              "wb") as f:
        f.write(bytes(4))

    with open(os.path.join(CUSTOM_SECONDARY, "metatiles.bin"), "wb") as f:
        for entry in output:
            f.write(struct.pack("<8H", *entry))
    with open(os.path.join(CUSTOM_SECONDARY, "metatile_attributes.bin"),
              "wb") as f:
        for attribute in output_attributes:
            f.write(struct.pack("<H", attribute))

    print(f"primary: {TILES_PER_SHEET} tiles "
          f"({len(tree_tiles[:TREE_TILES])} tree, "
          f"{len(wall_reference)} reference wall, {len(FLOOR_TILES)} gold "
          f"floor, {len(cave_floor)} grey floor, {len(wall_tiles)} live wall, "
          f"{len(patch_entries)} patch metatiles)")
    print(f"secondary: {len(output)} metatiles "
          f"({TILES_PER_SHEET - len(output)} free), "
          f"gold floor 0x{GOLD_FLOOR_ID:03X}, berry patch "
          f"0x{BERRY_PATCH_ID:03X}-0x{BERRY_PATCH_ID + 8:03X}, "
          f"grey floor 0x{GREY_FLOOR_ID:03X}, "
          f"tree walls 0x{TREE_WALL_ID:03X}-0x{TREE_WALL_ID + 44:03X}")
    print(f"gold ramp: {gold_ramp}")


if __name__ == "__main__":
    main()
