#ifndef GUARD_CONSTANTS_POKEMON_ICON_H
#define GUARD_CONSTANTS_POKEMON_ICON_H

#define POKE_ICON_BASE_PAL_TAG 56000

// Shared mon icon palettes (gMonIconPalettes / gMonIconPaletteTable). Their
// sprite palette tags are POKE_ICON_BASE_PAL_TAG + 0 .. COUNT - 1, so any other
// palette tag must start at or above POKE_ICON_BASE_PAL_TAG + COUNT.
#define MON_ICON_PALETTE_COUNT 8

#endif  // GUARD_CONSTANTS_POKEMON_ICON_H
