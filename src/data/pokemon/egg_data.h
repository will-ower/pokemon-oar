#if P_FAMILY_MANAPHY
[EGG_ID_MANAPHY] =
{
    .eggIcon = gMonEggIcon_Manaphy,
    .eggSprite = gMonEggGfx_Manaphy,
    .eggPalette = gMonEggPal_Manaphy,
    .eggHatchGfx = gMonHatchGfx_Manaphy,
    .eggHatchPal = gMonHatchPal_Manaphy,
    .eggIconPalIndex = 2,
},
#endif //P_FAMILY_MANAPHY

// Strange Egg — given by Mr. Fuji as a Little Cup reward. Its species is random,
// so the art is selected by METLOC_STRANGE_EGG rather than the species egg id.
// Icon palette uses dedicated slot 7; no shared palette carries its colours.
[EGG_ID_STRANGE] =
{
    .eggIcon = gMonEggIcon_Strange,
    .eggSprite = gMonEggGfx_Strange,
    .eggPalette = gMonEggPal_Strange,
    .eggHatchGfx = gMonHatchGfx_Strange,
    .eggHatchPal = gMonHatchPal_Strange,
    .eggShardsGfx = gMonShardsGfx_Strange,
    .eggIconPalIndex = 7,    // dedicated slot 7 (gMonIconPalettes, src/graphics.c)
},
