#include "global.h"
#include "nuzlocke.h"
#include "battle.h"
#include "battle_script_commands.h"
#include "bg.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "main.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "region_map.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "window.h"

// ── Pending nuzlocke state (EWRAM) ────────────────────────────────────────────
// Set by Task_AdventureFinish so CB2_NewGame can re-apply after ClearSav1 wipes flags.
EWRAM_DATA u8  gPendingNuzlockeClauseBits = 0;
EWRAM_DATA bool8 gPendingNuzlockeEnabled  = FALSE;
EWRAM_DATA bool8 gPendingGymRosters       = FALSE;
EWRAM_DATA bool8 gPendingDivergentWild    = FALSE;
EWRAM_DATA bool8 gPendingTeraEnabled      = FALSE;
EWRAM_DATA bool8 gPendingInfiniteTMs      = FALSE;
EWRAM_DATA bool8 gPendingMinimalStory     = FALSE;
EWRAM_DATA u8    gPendingWildRandomizerMode = WILD_RANDOMIZER_OFF;
EWRAM_DATA bool8 gPendingWildRandomizerArea = FALSE;
EWRAM_DATA bool8 gPendingStarterRandomizer  = FALSE;
EWRAM_DATA bool8 gPendingStaticGiftRandomizer = FALSE;
EWRAM_DATA bool8 gPendingLegendaryRandomizer  = FALSE;

// ── Forward declarations ───────────────────────────────────────────────────────
static void Task_AdventureAskQuestion(u8 taskId);
static void Task_AdventureWaitForQuestion(u8 taskId);
static void Task_AdventureMenu(u8 taskId);
static void Task_AdventureMenuInput(u8 taskId);
static void Task_AdventureFinish(u8 taskId);
static void AdventurePrintTitle(u8 titleId, u8 page);
static void AdventurePrintList(u8 windowId, u8 page, u8 toggles, u8 clauseBits, u8 randomizer, u8 cursor);
static void HighlightAdventureRow(u8 row);
static void NuzlockeClauseMenuTeardown(u8 taskId);

// After the adventure menu resolves, show Birch's "So it's [name]?" dialog
extern void Task_NewGameBirchSpeech_ShowSoItsPlayerName(u8 taskId);
// Frame-tile loaders from main_menu.c — needed to restore tiles overwritten by the menu window
extern void LoadMainMenuWindowFrameTiles(u8 bgId, u16 tileOffset);

// Tile number for the dialog frame — matches BIRCH_DLG_BASE_TILE_NUM in main_menu.c
#define NUZLOCKE_DLG_TILE_NUM  0xFC

// ── Task data array aliases ───────────────────────────────────────────────────
// These slots must not conflict with the Birch speech task's data layout:
//   data[2] = tPlayerSpriteId, data[4..11] = various sprite/timer fields.
// data[0], data[1], data[3] are unused by the Birch task, so we use those.
#define tClauseBits data[0]  // u8 bitmask of selected clauses
#define tCursor     data[1]  // u8 current cursor row (0..CLAUSE_COUNT = CONFIRM)
// data[3] packs TWO window IDs: high byte = title window, low byte = clause window.
// Sentinel 0xFFFF (= -1 as s16) means no windows are open.
#define tWindowId   data[3]
#define NUZLOCKE_WINDOWS_SENTINEL  ((s16)0xFFFF)
// data[12]: BG0 Y-scroll saved at menu open, restored in teardown.
// data[13]: current adventure-menu page.
// data[14]: packed ADVENTURE_TOGGLE_* bits.
// The Birch speech task uses data[2] and data[4..11]; slots 12-15 are free.
#define tSavedBg0Y  data[12]
#define tPage       data[13]
#define tToggles    data[14]
#define tRandomizer data[15]  // packed ADVENTURE_RANDOMIZER_* bits

// ── Clause menu constants ─────────────────────────────────────────────────────
#define CLAUSE_COUNT  6   // number of toggleable clauses (CONFIRM is row CLAUSE_COUNT)
// Index of the Divergent Clause in sClauseNames / sClauseBitMasks /
// sClauseFlags.  It is the only clause that depends on another adventure
// switch, so the menu has to know which row it is.
#define CLAUSE_INDEX_DIVERGENT 5

// Short uppercase clause labels (Options-menu style)
static const u8 sClauseName_Species[]  = _("SPECIES");
static const u8 sClauseName_Shiny[]    = _("SHINY");
static const u8 sClauseName_Gift[]     = _("GIFT POKéMON");
static const u8 sClauseName_NoItems[]  = _("NO ITEMS");
static const u8 sClauseName_Static[]   = _("STATIC POKéMON");
static const u8 sClauseName_Divergent[] = _("DIVERGENT");
static const u8 sText_Confirm[]        = _("CONFIRM");

// ON/OFF strings — formatted like option_menu.c's choice strings.
// Both values are always rendered; DrawNuzlockeMenuChoice replaces bytes [2] and [5]
// with 8/9 (selected colour) vs leaving them as GREEN/LIGHT_GREEN (unselected).
static const u8 sText_ClauseOn[]  = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}ON");
static const u8 sText_ClauseOff[] = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}OFF");

// Same text palette as the Options menu (white bg + colour-coded value text).
// Must be loaded to BG_PLTT_ID(1) so paletteNum=1 windows get the correct colours.
static const u16 sNuzlockeMenuText_Pal[] = INCGFX_U16("graphics/interface/option_menu_text.pal", ".gbapal");

// Title shown at the top of the clause menu window
static const u8 sText_NuzlockeMenuTitle[] = _("NUZLOCKE");

// Same dark blue/purple backdrop as the Options menu (RGB(17,18,31)).
// Loaded to BG_PLTT_ID(0) so the colour behind all BGs is the Options colour.
static const u16 sNuzlockeMenuBg_Pal[] = {RGB(17, 18, 31)};

// Saved copies of ALL 16 BG palette slots before the nuzlocke menu overwrites them.
// We modify slots 0, 1 (LoadPalette) and slot 7 (LoadUserWindowBorderGfx for the
// window frame).  The lab scene tiles may use any of these slots, so save all 16
// and restore them all in teardown to prevent palette corruption on return.
static u16 sSavedBgPals[256]; // 16 palette slots × 16 colours each = 512 bytes
static EWRAM_DATA u16 sNuzlockeBg0TilemapBuffer[BG_SCREEN_SIZE / sizeof(u16)]; // BG0 tilemap buffer (1024 u16s = 2KB)

// Mirror of DrawOptionMenuChoice from option_menu.c.
// `style`=0 → unselected (GREEN text), `style`=1 → selected (replaces bytes 2/5 with 8/9).
// The replacement works because {COLOR GREEN}{SHADOW LIGHT_GREEN} encodes as 6 bytes,
// with the colour-index byte at [2] and the shadow-index byte at [5].
// Bytes 8 and 9 map to the "selected" colour (red highlight) in sNuzlockeMenuText_Pal.
static void DrawNuzlockeMenuChoice(u8 windowId, const u8 *text, u8 x, u8 y, u8 style)
{
    u8 dst[16];
    u16 i;

    for (i = 0; *text != EOS && i < ARRAY_COUNT(dst) - 1; i++)
        dst[i] = *(text++);

    // Only patch bytes that exist: callers pass the two prefixed ON/OFF strings,
    // but a short or empty string must not read past the copied text.
    if (style != 0 && i >= 6)
    {
        dst[2] = 8;
        dst[5] = 9;
    }

    dst[i] = EOS;
    AddTextPrinterParameterized(windowId, FONT_SHORT, dst, x, y, TEXT_SKIP_DRAW, NULL);
}

static const u8 *const sClauseNames[CLAUSE_COUNT] = {
    sClauseName_Species,
    sClauseName_Shiny,
    sClauseName_Gift,
    sClauseName_NoItems,
    sClauseName_Static,
    sClauseName_Divergent,
};

static const u8 sClauseBitMasks[CLAUSE_COUNT] = {
    NUZLOCKE_CLAUSE_SPECIES,
    NUZLOCKE_CLAUSE_SHINY,
    NUZLOCKE_CLAUSE_GIFT,
    NUZLOCKE_CLAUSE_NO_ITEMS,
    NUZLOCKE_CLAUSE_STATIC,
    NUZLOCKE_CLAUSE_DIVERGENT,
};

// Flag backing each clause bit; same index order as sClauseNames/sClauseBitMasks
// so Enable/Disable and the menu can never drift apart.
static const u16 sClauseFlags[CLAUSE_COUNT] = {
    FLAG_NUZLOCKE_CLAUSE_SPECIES,
    FLAG_NUZLOCKE_CLAUSE_SHINY,
    FLAG_NUZLOCKE_CLAUSE_GIFT,
    FLAG_NUZLOCKE_CLAUSE_NO_ITEMS,
    FLAG_NUZLOCKE_CLAUSE_STATIC,
    FLAG_NUZLOCKE_CLAUSE_DIVERGENT,
};

// ── Core state ────────────────────────────────────────────────────────────────

bool32 IsNuzlockeActive(void)
{
    // FLAG_NUZLOCKE_DISABLED is permanent, so it wins if a save ever carries both
    // bits (an end-of-run from before the active bit was cleared, or a script cut
    // short between the two writes).  A live run never has both set.
    return FlagGet(FLAG_NUZLOCKE_ACTIVE) && !FlagGet(FLAG_NUZLOCKE_DISABLED);
}

bool32 IsNuzlockeDisabled(void)
{
    return FlagGet(FLAG_NUZLOCKE_DISABLED);
}

void NuzlockeEnable(u8 clauseBits)
{
    u32 i;

    FlagSet(FLAG_NUZLOCKE_ACTIVE);
    FlagClear(FLAG_NUZLOCKE_DISABLED);

    for (i = 0; i < CLAUSE_COUNT; i++)
    {
        if (clauseBits & sClauseBitMasks[i])
            FlagSet(sClauseFlags[i]);
        else
            FlagClear(sClauseFlags[i]);
    }

    NuzlockeClearCaughtAreas();
}

void NuzlockeDisable(void)
{
    u32 i;

    FlagClear(FLAG_NUZLOCKE_ACTIVE);
    FlagSet(FLAG_NUZLOCKE_DISABLED);

    for (i = 0; i < CLAUSE_COUNT; i++)
        FlagClear(sClauseFlags[i]);

    // Persist the nuzlocke-enforced settings so they remain active after quitting:
    //   • Battle Style stays SET — better for post-nuzlocke balanced play.
    //   • Level Cap stays ON  — player keeps access to the gym-leader level cap.
    // IsNuzlockeActive() is now FALSE so the Options menu no longer locks these,
    // but it reads them from the save block / VAR_LEVEL_CAP, so we write the
    // values here to guarantee they survive the next Options menu visit.
    gSaveBlock2Ptr->optionsBattleStyle = OPTIONS_BATTLE_STYLE_SET;
    VarSet(VAR_LEVEL_CAP, 1);
}

// ── Clause helpers ────────────────────────────────────────────────────────────

bool32 NuzlockeClauseSpecies(void)  { return FlagGet(FLAG_NUZLOCKE_CLAUSE_SPECIES); }
bool32 NuzlockeClauseShiny(void)    { return FlagGet(FLAG_NUZLOCKE_CLAUSE_SHINY); }
bool32 NuzlockeClauseGift(void)     { return FlagGet(FLAG_NUZLOCKE_CLAUSE_GIFT); }
bool32 NuzlockeClauseNoItems(void)  { return FlagGet(FLAG_NUZLOCKE_CLAUSE_NO_ITEMS); }
bool32 NuzlockeClauseStatic(void)   { return FlagGet(FLAG_NUZLOCKE_CLAUSE_STATIC); }
bool32 NuzlockeClauseDivergent(void){ return FlagGet(FLAG_NUZLOCKE_CLAUSE_DIVERGENT); }

// ── Game-wide adventure switches ──────────────────────────────────────────────

bool32 AreUpdatedGymRostersActive(void)
{
    return FlagGet(FLAG_UPDATED_GYM_ROSTERS);
}

bool32 IsTeraEnabled(void)
{
    return FlagGet(FLAG_TERA_ENABLED);
}

bool32 IsInfiniteTMsEnabled(void)
{
    // Opt-out flag: a new game and every pre-existing save leave it clear, which
    // is how TMs behaved before the switch existed.
    return !FlagGet(FLAG_FINITE_TMS);
}

enum WildRandomizerMode GetWildRandomizerMode(void)
{
    if (!FlagGet(FLAG_WILD_RANDOMIZER_ENABLED))
        return WILD_RANDOMIZER_OFF;
    return FlagGet(FLAG_WILD_RANDOMIZER_SCALED) ? WILD_RANDOMIZER_SCALED : WILD_RANDOMIZER_WILD;
}

bool32 IsWildRandomizerAreaMode(void)
{
    return GetWildRandomizerMode() != WILD_RANDOMIZER_OFF && FlagGet(FLAG_WILD_RANDOMIZER_AREA);
}

bool32 IsStarterRandomizationEnabled(void)
{
    return GetWildRandomizerMode() != WILD_RANDOMIZER_OFF && FlagGet(FLAG_RANDOMIZE_STARTERS);
}

bool32 IsStaticGiftRandomizationEnabled(void)
{
    return GetWildRandomizerMode() != WILD_RANDOMIZER_OFF && FlagGet(FLAG_RANDOMIZE_STATIC_GIFT);
}

bool32 AreLegendaryPokemonIncludedInRandomizer(void)
{
    return GetWildRandomizerMode() != WILD_RANDOMIZER_OFF && FlagGet(FLAG_RANDOMIZE_LEGENDARY);
}

// ── MAPSEC catch-area tracking ────────────────────────────────────────────────
//
// The bitset's size is hand-written into the save struct, so tie it to the mapsec
// count: marking an area with no bit would write past the array and into whatever
// follows it in SaveBlock1.
STATIC_ASSERT(sizeof(gSaveBlock1Ptr->nuzlockeCaughtAreas) * 8 >= MAPSEC_NONE, NuzlockeCaughtAreasTooSmall);

bool32 NuzlockeAreaIsUsed(u8 mapSec)
{
    // Nuzlocke tracking only begins after the player has received their starter
    // pokéballs from May/Brendan in Birch's lab (FLAG_ADVENTURE_STARTED is set
    // at that moment). Before that point every area is considered "free" so that
    // the Route 101 tutorial encounter never burns the slot. (Issue #5)
    if (!FlagGet(FLAG_ADVENTURE_STARTED))
        return FALSE;
    if (mapSec >= MAPSEC_NONE)
        return FALSE;
    return (gSaveBlock1Ptr->nuzlockeCaughtAreas[mapSec / 8] >> (mapSec % 8)) & 1;
}

bool32 NuzlockeMonBypassesArea(struct Pokemon *mon)
{
    return (NuzlockeClauseShiny() && IsMonShiny(mon))
        || (NuzlockeClauseDivergent() && GetMonData(mon, MON_DATA_IS_DIVERGENT))
        || ((gBattleTypeFlags & BATTLE_TYPE_LEGENDARY) && NuzlockeClauseStatic());
}

// The catch rules live here alone, so the gate, both last-used-ball previews,
// the first-turn banner, the post-catch marking and the healthbox "1" cannot
// drift apart again.
enum NuzlockeCatchResult NuzlockeCheckCatch(u32 battler)
{
    bool32 shiny;
    bool32 divergent;

    if (!IsNuzlockeActive() || (gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE))
        return NUZLOCKE_CATCH_OK;

    // A stale or out-of-range id must not read past gBattleMons/
    // gBattlerPartyIndexes; no box means nothing to declare catchable.
    if (battler >= gBattlersCount)
        return NUZLOCKE_CATCH_BLOCK_AREA;

    if (NuzlockeAreaIsUsed(gMapHeader.regionMapSectionId)
     && !gBattleStruct->nuzlockeFirstEncounter
     && !NuzlockeMonBypassesArea(GetBattlerMon(battler)))
        return NUZLOCKE_CATCH_BLOCK_AREA;

    // The party mon's species, not gBattleMons[battler].species: Transform and
    // other in-battle species changes would otherwise compare the borrowed
    // species, and the caught mon reverts to its own.  Divergent works like
    // shiny: its clause is there so the quirk can be caught at all, so it also
    // dodges the duplicate check.
    shiny = NuzlockeClauseShiny() && IsMonShiny(GetBattlerMon(battler));
    divergent = NuzlockeClauseDivergent() && GetMonData(GetBattlerMon(battler), MON_DATA_IS_DIVERGENT);
    if (NuzlockeClauseSpecies() && !shiny && !divergent
     && NuzlockePlayerHasSpecies(GetMonData(GetBattlerMon(battler), MON_DATA_SPECIES)))
        return NUZLOCKE_CATCH_BLOCK_SPECIES;

    return NUZLOCKE_CATCH_OK;
}

bool32 NuzlockeEncounterIsCatchable(u32 battler)
{
    // Only the opponent a ball would actually hit may advertise a catch: in a
    // wild double GetCatchingBattler() is the left mon while it lives, so the
    // other healthbox must not show "1" when the throw would go elsewhere.
    return IsNuzlockeActive()
        && battler == GetCatchingBattler()
        && NuzlockeCheckCatch(battler) == NUZLOCKE_CATCH_OK;
}

enum NuzlockeCatchMarker NuzlockeGetCatchMarker(u32 battler)
{
    struct Pokemon *mon;

    if (!NuzlockeEncounterIsCatchable(battler))
        return NUZLOCKE_MARKER_NONE;

    mon = GetBattlerMon(battler);

    // Same precedence as NuzlockeMonBypassesArea, so the icon names the clause
    // that actually spared the encounter.  A clause icon beats the green "1":
    // a shiny first encounter still reads as shiny even though the free slot
    // alone would have allowed the catch.
    if (NuzlockeClauseShiny() && IsMonShiny(mon))
        return NUZLOCKE_MARKER_SHINY;
    if (NuzlockeClauseDivergent() && GetMonData(mon, MON_DATA_IS_DIVERGENT))
        return NUZLOCKE_MARKER_DIVERGENT;
    if ((gBattleTypeFlags & BATTLE_TYPE_LEGENDARY) && NuzlockeClauseStatic())
        return NUZLOCKE_MARKER_STATIC;

    return NUZLOCKE_MARKER_FREE_SLOT;
}

void NuzlockeMarkAreaUsed(u8 mapSec)
{
    // Same gate as NuzlockeAreaIsUsed: don't record encounters before the player
    // has pokéballs to use.
    if (!FlagGet(FLAG_ADVENTURE_STARTED))
        return;
    if (mapSec >= MAPSEC_NONE)
        return;
    gSaveBlock1Ptr->nuzlockeCaughtAreas[mapSec / 8] |= (u8)(1u << (mapSec % 8));
}

void NuzlockeClearCaughtAreas(void)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->nuzlockeCaughtAreas); i++)
        gSaveBlock1Ptr->nuzlockeCaughtAreas[i] = 0;
}

// CreateBoxMon records the map section a mon was created in, so the ledger can
// name the encounter of a section without a second save array.  A mon that was
// traded or hatched carries a METLOC_* value instead and simply never matches.
static bool32 AreaListContains(const u16 *mapSecs, u8 mapSecCount, u16 mapSec)
{
    u8 i;

    for (i = 0; i < mapSecCount; i++)
    {
        if (mapSecs[i] == mapSec)
            return TRUE;
    }
    return FALSE;
}

// The clause that let this mon be caught on a section that was already spoken
// for.  Shiny and divergent are readable from the mon itself; Static PKMN Clause
// covers a battler, and nothing about a stored static mon survives the battle,
// so it reads as an ordinary catch here.
static u8 GetStoredEncounterMarker(bool32 shiny, bool32 divergent)
{
    if (shiny && NuzlockeClauseShiny())
        return NUZLOCKE_MARKER_SHINY;
    if (divergent && NuzlockeClauseDivergent())
        return NUZLOCKE_MARKER_DIVERGENT;
    return NUZLOCKE_MARKER_NONE;
}

u8 NuzlockeGetAreaEncounters(const u16 *mapSecs, u8 mapSecCount,
                             struct NuzlockeAreaEncounter *out, u8 max)
{
    u32 i;
    u8 box, slot, count = 0;
    u16 mapSec;

    if (max == 0)
        return 0;

    for (i = 0; i < CalculatePlayerPartyCount() && count < max; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];

        if (GetMonData(mon, MON_DATA_IS_EGG, NULL))
            continue;
        mapSec = GetMonData(mon, MON_DATA_MET_LOCATION, NULL);
        if (!AreaListContains(mapSecs, mapSecCount, mapSec))
            continue;

        out[count].mapSec = mapSec;
        out[count].species = GetMonData(mon, MON_DATA_SPECIES, NULL);
        out[count].level = GetMonData(mon, MON_DATA_LEVEL, NULL);
        out[count].personality = GetMonData(mon, MON_DATA_PERSONALITY, NULL);
        out[count].marker = GetStoredEncounterMarker(
            GetMonData(mon, MON_DATA_IS_SHINY, NULL),
            GetMonData(mon, MON_DATA_IS_DIVERGENT, NULL));
        count++;
    }

    for (box = 0; box < TOTAL_BOXES_COUNT && count < max; box++)
    {
        for (slot = 0; slot < IN_BOX_COUNT && count < max; slot++)
        {
            struct BoxPokemon *mon = GetBoxedMonPtr(box, slot);

            if (GetBoxMonData(mon, MON_DATA_SPECIES, NULL) == SPECIES_NONE
             || GetBoxMonData(mon, MON_DATA_IS_EGG, NULL))
                continue;
            mapSec = GetBoxMonData(mon, MON_DATA_MET_LOCATION, NULL);
            if (!AreaListContains(mapSecs, mapSecCount, mapSec))
                continue;

            out[count].mapSec = mapSec;
            out[count].species = GetBoxMonData(mon, MON_DATA_SPECIES, NULL);
            out[count].level = GetBoxMonData(mon, MON_DATA_LEVEL, NULL);
            out[count].personality = GetBoxMonData(mon, MON_DATA_PERSONALITY, NULL);
            out[count].marker = GetStoredEncounterMarker(
                GetBoxMonData(mon, MON_DATA_IS_SHINY, NULL),
                GetBoxMonData(mon, MON_DATA_IS_DIVERGENT, NULL));
            count++;
        }
    }

    return count;
}

// ── Species Clause: evolution family ──────────────────────────────────────────
// The clause must name the line, not the exact dex entry: a Dustox raised from
// a Wurmple still owns that encounter.  Comparing species ids alone let a
// split line (Wurmple -> Silcoon/Cascoon -> Beautifly/Dustox) pass the clause
// at every stage, which read as a bug when a second Wurmple could be caught.
// The family is the root of the line plus every branch below it.  Alcremie's
// 66 sweet forms make Milcery's line the largest at 67 entries; everything
// else is nine (Eevee) or fewer.
#define EVOLUTION_FAMILY_MAX 80

static bool32 EvolutionFamilyContains(const enum Species *family, u8 count, enum Species species)
{
    u8 i;

    if (species == SPECIES_NONE)
        return FALSE;

    for (i = 0; i < count; i++)
    {
        if (family[i] == species)
            return TRUE;
    }
    return FALSE;
}

static void AddEvolutionFamily(enum Species species, enum Species *family, u8 *count)
{
    const struct Evolution *evolutions;
    u32 i;

    if (species == SPECIES_NONE || species >= NUM_SPECIES)
        return;
    if (EvolutionFamilyContains(family, *count, species))
        return;
    if (*count >= EVOLUTION_FAMILY_MAX)
        return;
    family[(*count)++] = species;

    evolutions = GetSpeciesEvolutions(species);
    if (evolutions == NULL)
        return;

    for (i = 0; evolutions[i].method != EVOLUTIONS_END; i++)
        AddEvolutionFamily(evolutions[i].targetSpecies, family, count);
}

static u8 GetEvolutionFamily(enum Species species, enum Species *family)
{
    enum Species preEvolution;
    u8 count = 0;

    while ((preEvolution = GetSpeciesPreEvolution(species)) != SPECIES_NONE)
        species = preEvolution;

    AddEvolutionFamily(species, family, &count);
    return count;
}

// Returns TRUE if the player's party, Day Care or any PC box contains a Pokémon
// from the given species' evolution family.  Dead mons count — you can't catch a
// replacement just because the one you had fainted.  Used for Species Clause.
bool32 NuzlockePlayerHasSpecies(u16 species)
{
    enum Species family[EVOLUTION_FAMILY_MAX];
    u8 familyCount = GetEvolutionFamily(species, family);
    u32 i, box, pos;
    enum Species monSpecies;

    // Check party first
    for (i = 0; i < PARTY_SIZE; i++)
    {
        monSpecies = GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES);
        if (EvolutionFamilyContains(family, familyCount, monSpecies))
            return TRUE;
    }

    // The Day Care keeps mons outside both the party and the boxes, so a dupe
    // parked there must block a Species Clause catch too.
    for (i = 0; i < DAYCARE_MON_COUNT; i++)
    {
        monSpecies = GetBoxMonData(&gSaveBlock1Ptr->daycare.mons[i].mon, MON_DATA_SPECIES);
        if (EvolutionFamilyContains(family, familyCount, monSpecies))
            return TRUE;
    }

    // Check every PC box - dead mons still block recatch
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (pos = 0; pos < IN_BOX_COUNT; pos++)
        {
            struct BoxPokemon *boxMon = GetBoxedMonPtr(box, pos);
            monSpecies = GetBoxMonData(boxMon, MON_DATA_SPECIES);
            if (EvolutionFamilyContains(family, familyCount, monSpecies))
                return TRUE;
        }
    }
    return FALSE;
}

// ── Permadeath ────────────────────────────────────────────────────────────────

bool32 NuzlockeMonIsDead(struct BoxPokemon *boxMon)
{
    return boxMon->isNuzlockeDead;
}

void NuzlockeMarkMonDead(u8 partyIndex)
{
    struct Pokemon *mon;
    u32 deadVal;

    if (!IsNuzlockeActive())
        return;

    if (partyIndex >= PARTY_SIZE)
        return;

    mon = &gParties[B_TRAINER_PLAYER][partyIndex];

    // Only the first faint counts; a mon that is already dead must not inflate
    // the run's death tally (the mon stays in the party and can faint again).
    if (NuzlockeMonIsDead(&mon->box))
        return;

    // Mark the dead bit so it survives PC storage.
    // The Pokémon stays in the party — it cannot be healed at a Pokémon Center
    // or have Rare Candies used on it. Anywhere it is stored it renders with the
    // storage system's transparency effect, so a dead mon reads as dead in place.
    deadVal = 1;
    SetMonData(mon, MON_DATA_IS_NUZLOCKE_DEAD, &deadVal);
    VarSet(VAR_NUZLOCKE_DEATH_COUNT, VarGet(VAR_NUZLOCKE_DEATH_COUNT) + 1);
}

// ── New-game adventure menu ──────────────────────────────────────────────────
// Birch opens the game with "What kind of adventure are you having?", and this
// menu is the answer: the Options-menu layout with two pages of ON/OFF rows.
//
//   Page 1 (ADVENTURE)  the game-wide switches and the link to the next page.
//   Page 2 (RANDOMIZER) the wild Pokémon randomizer and its extra categories.
//                       Rows below the mode are greyed and skipped until the
//                       mode is SCALED or WILD.
//   Page 3 (CHALLENGE)  Nuzlocke on/off and the six clauses.  Clause rows are
//                       drawn greyed and skipped by the cursor until NUZLOCKE
//                       is on, so a non-Nuzlocke run cannot carry a stray
//                       clause into the save.
//
// The switches are stashed in EWRAM and re-applied by CB2_NewGame once
// NewGameInitData() has wiped SaveBlock1, exactly like the Nuzlocke flags.

#define ADVENTURE_PAGE_MAIN      0
#define ADVENTURE_PAGE_CHALLENGE 1
#define ADVENTURE_PAGE_RANDOMIZER 2

#define ADVENTURE_TOGGLE_GYM        (1 << 0) // updated gym leader rosters
#define ADVENTURE_TOGGLE_DIVERGENT  (1 << 1) // wild divergent spawns
#define ADVENTURE_TOGGLE_NUZLOCKE   (1 << 2) // nuzlocke rules
#define ADVENTURE_TOGGLE_TERA       (1 << 3) // Terastallization
#define ADVENTURE_TOGGLE_INFINITE_TMS (1 << 4) // TMs are not consumed on use
#define ADVENTURE_TOGGLE_MINIMAL    (1 << 5) // minimal story mode

// tRandomizer packing.  The low two bits are the mode, so OFF is zero and every
// extra option can be cleared in one mask when the randomizer is switched off.
#define ADVENTURE_RANDOMIZER_MODE_MASK     0x3
#define ADVENTURE_RANDOMIZER_DEPENDENT_MASK 0xFC
#define ADVENTURE_RANDOMIZER_AREA          (1 << 2)
#define ADVENTURE_RANDOMIZER_STARTERS      (1 << 3)
#define ADVENTURE_RANDOMIZER_STATIC_GIFT   (1 << 4)
#define ADVENTURE_RANDOMIZER_LEGENDARY     (1 << 5)

// Flat row lists, one per page, so the highlight, the cursor and the drawing
// all index the same thing.
enum
{
    ROW_GYM_ROSTERS = 0,
    ROW_DIVERGENT_WILD,
    ROW_TERA,
    ROW_INFINITE_TMS,
    ROW_MINIMAL_STORY,
    ROW_NEXT_PAGE,
    MAIN_PAGE_ROWS
};

enum
{
    ROW_NUZLOCKE = 0,
    ROW_CLAUSE_FIRST,
    ROW_CONFIRM = ROW_CLAUSE_FIRST + CLAUSE_COUNT,
    CHALLENGE_PAGE_ROWS
};

enum
{
    ROW_WILD_RANDOMIZER = 0,
    ROW_RANDOM_PKMN,
    ROW_RANDOM_STARTERS,
    ROW_RANDOM_STATIC_GIFT,
    ROW_RANDOM_LEGENDARY,
    ROW_RANDOM_NEXT_PAGE,
    RANDOMIZER_PAGE_ROWS
};

// The Options menu's boxes: 26 tiles wide at column 2, so the frames run from
// x=16 to x=224 and leave the 16 px side margins Options has.  Eight 13 px rows
// plus a 1 px top margin fit the 112 px list, so no label has to be clipped.
//
// 26×2 title box at the top; frame rows 0-3.
static const struct WindowTemplate sTitleWindowTemplate = {
    .bg          = 0,
    .tilemapLeft = 2,
    .tilemapTop  = 1,
    .width       = 26,
    .height      = 2,
    .paletteNum  = 1,
    // The list needs every tile below the screen-block-30 alias, so the title's
    // pixel tiles go right after the frame tiles, in screen block 31 (see
    // NUZLOCKE_FRAME_TILE): tiles 457-508.
    .baseBlock   = 0x1C9,
};

// 26×14 list box; frame rows 4-19, the same box the Options menu uses.
static const struct WindowTemplate sAdventureListWindowTemplate = {
    .bg          = 0,
    .tilemapLeft = 2,
    .tilemapTop  = 5,
    .width       = 26,
    .height      = 14,
    .paletteNum  = 1,
    .baseBlock   = 0x01, // tiles 1-364, kept below the screen-block-30 alias at 384
};

// First of 9 window-frame tiles.  charbase-3 tiles 384-447 alias screen block
// 30, which the BG0 tilemap DMA rewrites every VBlank, so the frame has to live
// at 448+ (screen block 31, never used as a tilemap).
#define NUZLOCKE_FRAME_TILE  0x1C0u

#define ADVENTURE_ROW_HEIGHT  13
#define ADVENTURE_TITLE_Y      1
#define ADVENTURE_FIRST_ROW_Y  1
#define ADVENTURE_LABEL_X      8
#define ADVENTURE_OFF_X      156   // clustered next to ON, leaving the label most of the row
#define ADVENTURE_ON_X       186   // "ON" right-aligned to 198, as in option_menu.c
#define RANDOMIZER_OFF_X     108
#define RANDOMIZER_SCALED_X  132
#define RANDOMIZER_WILD_X    174
#define RANDOM_PKMN_11_X     150
#define RANDOM_PKMN_AREA_X   174

static const u8 sText_AdventureQuestion[] = _("What kind of adventure\nare you having?");
static const u8 sText_TitleAdventure[]    = _("ADVENTURE");
static const u8 sText_TitleChallenge[]    = _("CHALLENGE");
static const u8 sText_TitleRandomizer[]   = _("RANDOMIZER");
static const u8 sText_RowGymRosters[]     = _("UPDATED GYM ROSTERS");
static const u8 sText_RowDivergent[]      = _("DIVERGENT PKMN");
static const u8 sText_RowTera[]           = _("TERASTALLIZATION");
static const u8 sText_RowInfiniteTMs[]    = _("INFINITE TMs");
static const u8 sText_RowMinimal[]        = _("MINIMAL STORY");
static const u8 sText_RowRandomizer[]     = _("RANDOMIZER");
static const u8 sText_RowNextPage[]       = _("NEXT PAGE");
static const u8 sText_RowNuzlocke[]       = _("NUZLOCKE");
static const u8 sText_RowRandomPkmn[]     = _("RANDOM PKMN");
static const u8 sText_RowStarters[]       = _("STARTERS");
static const u8 sText_RowStaticGift[]     = _("STATIC/GIFT PKMN");
static const u8 sText_RowLegendary[]      = _("LEGENDARY/MYTHICAL");
static const u8 sText_PlainOn[]           = _("ON");
static const u8 sText_PlainOff[]          = _("OFF");
static const u8 sText_Plain11[]           = _("1:1");
static const u8 sText_PlainArea[]         = _("AREA");

// Prefixed strings for the multi-choice rows, using the same colour-byte layout
// as sText_ClauseOn/Off so DrawNuzlockeMenuChoice can highlight the selection.
static const u8 sText_ChoiceScaled[] = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}SCALED");
static const u8 sText_ChoiceWild[]   = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}WILD");
static const u8 sText_Choice11[]     = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}1:1");
static const u8 sText_ChoiceArea[]   = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}AREA");

// Text colours are ordered {background, foreground, shadow}.  Background 0 is
// black rather than transparent, so a greyed row asks for the window fill (1)
// instead or it paints a black bar.  This palette's only mid greys are 6
// (74,74,74), which still reads as black on white, and 7 (213,213,205), so the
// glyphs take the lighter one and keep 6 as their shadow to stay legible.
static const u8 sDimTextColors[] = {1, 7, 6};

// ── Drawing ───────────────────────────────────────────────────────────────────

static void AdventureDrawText(u8 windowId, const u8 *text, u8 x, u8 y, bool8 dim)
{
    if (dim)
        AddTextPrinterParameterized4(windowId, FONT_SHORT, x, y, 0, 0, sDimTextColors, TEXT_SKIP_DRAW, text);
    else
        AddTextPrinterParameterized(windowId, FONT_SHORT, text, x, y, TEXT_SKIP_DRAW, NULL);
}

// ON/OFF row.  A greyed row still shows both values so the player can see what
// is there, but neither value is highlighted and the row cannot be selected.
static void AdventureDrawToggle(u8 windowId, u8 y, const u8 *label, bool8 dim, bool8 on)
{
    AdventureDrawText(windowId, label, ADVENTURE_LABEL_X, y, dim);

    if (dim)
    {
        AdventureDrawText(windowId, sText_PlainOff, ADVENTURE_OFF_X, y, TRUE);
        AdventureDrawText(windowId, sText_PlainOn,  ADVENTURE_ON_X,  y, TRUE);
    }
    else
    {
        DrawNuzlockeMenuChoice(windowId, sText_ClauseOff, ADVENTURE_OFF_X, y, on ? 0 : 1);
        DrawNuzlockeMenuChoice(windowId, sText_ClauseOn,  ADVENTURE_ON_X,  y, on ? 1 : 0);
    }
}

static u8 AdventureRandomizerMode(u8 randomizer)
{
    return randomizer & ADVENTURE_RANDOMIZER_MODE_MASK;
}

static bool8 AdventureRandomizerIsOn(u8 randomizer)
{
    return AdventureRandomizerMode(randomizer) != WILD_RANDOMIZER_OFF;
}

static void AdventureDrawRandomizerRow(u8 windowId, u8 y, u8 randomizer)
{
    u8 mode = AdventureRandomizerMode(randomizer);

    AdventureDrawText(windowId, sText_RowRandomizer, ADVENTURE_LABEL_X, y, FALSE);
    DrawNuzlockeMenuChoice(windowId, sText_ClauseOff,    RANDOMIZER_OFF_X,    y, mode == WILD_RANDOMIZER_OFF);
    DrawNuzlockeMenuChoice(windowId, sText_ChoiceScaled, RANDOMIZER_SCALED_X, y, mode == WILD_RANDOMIZER_SCALED);
    DrawNuzlockeMenuChoice(windowId, sText_ChoiceWild,   RANDOMIZER_WILD_X,   y, mode == WILD_RANDOMIZER_WILD);
}

static void AdventureDrawRandomPkmnRow(u8 windowId, u8 y, u8 randomizer)
{
    bool8 dim = !AdventureRandomizerIsOn(randomizer);
    bool8 area = (randomizer & ADVENTURE_RANDOMIZER_AREA) != 0;

    AdventureDrawText(windowId, sText_RowRandomPkmn, ADVENTURE_LABEL_X, y, dim);
    if (dim)
    {
        AdventureDrawText(windowId, sText_Plain11,   RANDOM_PKMN_11_X,   y, TRUE);
        AdventureDrawText(windowId, sText_PlainArea, RANDOM_PKMN_AREA_X, y, TRUE);
    }
    else
    {
        DrawNuzlockeMenuChoice(windowId, sText_Choice11,   RANDOM_PKMN_11_X,   y, !area);
        DrawNuzlockeMenuChoice(windowId, sText_ChoiceArea, RANDOM_PKMN_AREA_X, y, area);
    }
}

static void AdventurePrintTitle(u8 titleId, u8 page)
{
    const u8 *text;
    u16 textWidth;
    u8 x;

    switch (page)
    {
    case ADVENTURE_PAGE_CHALLENGE:
        text = sText_TitleChallenge;
        break;
    case ADVENTURE_PAGE_RANDOMIZER:
        text = sText_TitleRandomizer;
        break;
    default:
        text = sText_TitleAdventure;
        break;
    }

    textWidth = GetStringWidth(FONT_SHORT, text, 0);
    x = (u8)((sTitleWindowTemplate.width * 8 - textWidth) / 2);

    FillWindowPixelBuffer(titleId, PIXEL_FILL(1));
    AddTextPrinterParameterized(titleId, FONT_SHORT, text, x, ADVENTURE_TITLE_Y, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(titleId, COPYWIN_GFX);
}

// A clause can only be turned on when it can actually apply.  The Divergent
// Clause exists so a divergent wild mon dodges the area slot and the species
// check; with divergent spawns switched off on the first page there is nothing
// for it to match, so it is greyed out and stripped.
static bool8 AdventureClauseIsAvailable(u8 clauseIndex, u8 toggles)
{
    if (!(toggles & ADVENTURE_TOGGLE_NUZLOCKE))
        return FALSE;
    if (clauseIndex == CLAUSE_INDEX_DIVERGENT && !(toggles & ADVENTURE_TOGGLE_DIVERGENT))
        return FALSE;
    return TRUE;
}

static void AdventurePrintList(u8 windowId, u8 page, u8 toggles, u8 clauseBits, u8 randomizer, u8 cursor)
{
    u8 i;
    u8 y = ADVENTURE_FIRST_ROW_Y;
    bool8 nuzlockeOn = (toggles & ADVENTURE_TOGGLE_NUZLOCKE) != 0;
    bool8 randomizerOn = AdventureRandomizerIsOn(randomizer);

    FillWindowPixelBuffer(windowId, PIXEL_FILL(1));

    switch (page)
    {
    case ADVENTURE_PAGE_MAIN:
        AdventureDrawToggle(windowId, y, sText_RowGymRosters, FALSE, (toggles & ADVENTURE_TOGGLE_GYM) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawToggle(windowId, y, sText_RowDivergent, FALSE, (toggles & ADVENTURE_TOGGLE_DIVERGENT) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawToggle(windowId, y, sText_RowTera, FALSE, (toggles & ADVENTURE_TOGGLE_TERA) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawToggle(windowId, y, sText_RowInfiniteTMs, FALSE, (toggles & ADVENTURE_TOGGLE_INFINITE_TMS) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawToggle(windowId, y, sText_RowMinimal, FALSE, (toggles & ADVENTURE_TOGGLE_MINIMAL) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawText(windowId, sText_RowNextPage, ADVENTURE_LABEL_X, y, FALSE);
        break;
    case ADVENTURE_PAGE_RANDOMIZER:
        AdventureDrawRandomizerRow(windowId, y, randomizer);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawRandomPkmnRow(windowId, y, randomizer);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawToggle(windowId, y, sText_RowStarters, !randomizerOn, (randomizer & ADVENTURE_RANDOMIZER_STARTERS) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawToggle(windowId, y, sText_RowStaticGift, !randomizerOn, (randomizer & ADVENTURE_RANDOMIZER_STATIC_GIFT) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawToggle(windowId, y, sText_RowLegendary, !randomizerOn, (randomizer & ADVENTURE_RANDOMIZER_LEGENDARY) != 0);
        y += ADVENTURE_ROW_HEIGHT;
        AdventureDrawText(windowId, sText_RowNextPage, ADVENTURE_LABEL_X, y, FALSE);
        break;
    default:
        AdventureDrawToggle(windowId, y, sText_RowNuzlocke, FALSE, nuzlockeOn);
        y += ADVENTURE_ROW_HEIGHT;

        for (i = 0; i < CLAUSE_COUNT; i++)
        {
            AdventureDrawToggle(windowId, y, sClauseNames[i],
                                !AdventureClauseIsAvailable(i, toggles),
                                (clauseBits & sClauseBitMasks[i]) != 0);
            y += ADVENTURE_ROW_HEIGHT;
        }

        AdventureDrawText(windowId, sText_Confirm, ADVENTURE_LABEL_X, y, FALSE);
        break;
    }

    HighlightAdventureRow(cursor);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

// Move the hardware WIN0 highlight bar to `row`, mirroring option_menu.c:
// inside WIN0 BG0 renders at full brightness, outside it is darkened by BLDY.
static void HighlightAdventureRow(u8 row)
{
    u8 winLeft  = sAdventureListWindowTemplate.tilemapLeft * 8;
    u8 winRight = (sAdventureListWindowTemplate.tilemapLeft + sAdventureListWindowTemplate.width) * 8;
    u8 rowTop   = sAdventureListWindowTemplate.tilemapTop * 8 + ADVENTURE_FIRST_ROW_Y + row * ADVENTURE_ROW_HEIGHT;

    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(winLeft,  winRight));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(rowTop, rowTop + ADVENTURE_ROW_HEIGHT));
}

// ── Cursor ────────────────────────────────────────────────────────────────────

static bool8 AdventureRowIsSelectable(u8 page, u8 row, u8 toggles, u8 randomizer)
{
    if (page == ADVENTURE_PAGE_MAIN)
        return row == ROW_GYM_ROSTERS || row == ROW_DIVERGENT_WILD || row == ROW_TERA
            || row == ROW_INFINITE_TMS || row == ROW_MINIMAL_STORY
            || row == ROW_NEXT_PAGE;

    if (page == ADVENTURE_PAGE_RANDOMIZER)
    {
        if (row == ROW_WILD_RANDOMIZER || row == ROW_RANDOM_NEXT_PAGE)
            return TRUE;
        if (row >= ROW_RANDOM_PKMN && row < ROW_RANDOM_NEXT_PAGE)
            return AdventureRandomizerIsOn(randomizer);
        return FALSE;
    }

    if (row == ROW_NUZLOCKE || row == ROW_CONFIRM)
        return TRUE;

    if (row >= ROW_CLAUSE_FIRST && row < ROW_CONFIRM)
        return AdventureClauseIsAvailable(row - ROW_CLAUSE_FIRST, toggles);

    return FALSE;
}

static u8 AdventurePageRowCount(u8 page)
{
    switch (page)
    {
    case ADVENTURE_PAGE_CHALLENGE:
        return CHALLENGE_PAGE_ROWS;
    case ADVENTURE_PAGE_RANDOMIZER:
        return RANDOMIZER_PAGE_ROWS;
    default:
        return MAIN_PAGE_ROWS;
    }
}

static u8 AdventureMoveCursor(u8 page, u8 cursor, s8 step, u8 toggles, u8 randomizer)
{
    u8 count = AdventurePageRowCount(page);
    u8 next = cursor;
    u8 i;

    for (i = 0; i < count; i++)
    {
        if (step > 0)
            next = (next + 1) % count;
        else
            next = (next + count - 1) % count;

        if (AdventureRowIsSelectable(page, next, toggles, randomizer))
            break;
    }

    return next;
}

// ── Task chain ────────────────────────────────────────────────────────────────
// Entry point called from Task_NewGameBirchSpeech_Cleanup (main_menu.c) in
// place of the direct SetMainCallback2(CB2_NewGame) call.

void Task_NuzlockePrompt_Start(u8 taskId)
{
    gTasks[taskId].tClauseBits = 0;
    gTasks[taskId].tCursor     = 0;
    gTasks[taskId].tWindowId   = NUZLOCKE_WINDOWS_SENTINEL; // no windows open yet
    gTasks[taskId].tPage       = ADVENTURE_PAGE_MAIN;
    gTasks[taskId].tRandomizer  = WILD_RANDOMIZER_OFF;
    // Divergent wild spawns and reusable TMs are on by default (that is how the
    // hack already behaved); the overhauled gym rosters are opt-in.
    gTasks[taskId].tToggles    = ADVENTURE_TOGGLE_DIVERGENT | ADVENTURE_TOGGLE_INFINITE_TMS;
    gTasks[taskId].func = Task_AdventureAskQuestion;
}

static void Task_AdventureAskQuestion(u8 taskId)
{
    // Same frame and tile set as the Birch speech, so the question reads as part
    // of the intro rather than a separate screen.
    DrawDialogFrameWithCustomTile(0, TRUE, NUZLOCKE_DLG_TILE_NUM);
    StringCopy(gStringVar4, sText_AdventureQuestion);
    AddTextPrinterForMessage(TRUE);
    gTasks[taskId].func = Task_AdventureWaitForQuestion;
}

static void Task_AdventureWaitForQuestion(u8 taskId)
{
    // Hold the question on screen until the player acknowledges it.  Opening
    // the menu as soon as the printer finished skipped the line entirely.
    if (RunTextPrintersAndIsPrinter0Active())
        return;
    if (!JOY_NEW(A_BUTTON | B_BUTTON))
        return;

    // Clear the dialog before the menu takes over BG0.  There is no Yes/No
    // window in this flow, so only window 0 has to be taken down.
    ClearDialogWindowAndFrame(0, TRUE);
    FillBgTilemapBufferRect(0, 0, 0, 0, 32, 32, 0);
    HideBg(0);
    gTasks[taskId].func = Task_AdventureMenu;
}

static void Task_AdventureMenu(u8 taskId)
{
    u8 titleId;
    u8 listId;
    u8 spriteId;
    u8 page    = (u8)gTasks[taskId].tPage;
    u8 toggles = (u8)gTasks[taskId].tToggles;
    u8 randomizer = (u8)gTasks[taskId].tRandomizer;
    u8 cursor  = (u8)gTasks[taskId].tCursor;

    // Save the BG0 Y-scroll value that the Birch speech scene may have set
    // (e.g. ChangeBgY(0, 0x2000, BG_COORD_ADD) in the main-menu animation)
    // and zero it so the windows appear at predictable screen positions.
    gTasks[taskId].tSavedBg0Y = (s16)GetBgY(0);
    ChangeBgY(0, 0, BG_COORD_SET);

    // main_menu.c never calls SetBgTilemapBuffer, so sGpuBgConfigs2[0].tilemap
    // is NULL here and every tilemap-buffer helper silently does nothing.
    SetBgTilemapBuffer(0, sNuzlockeBg0TilemapBuffer);

    // Zero all of charbase 3 synchronously: the Birch dialog wrote window pixel
    // tiles into it and stale pixels would show through the new tilemap.
    DmaFill32(3, 0, BG_CHAR_ADDR(3), BG_CHAR_SIZE);
    // Also zero the BG0 VRAM tilemap now, so the one frame before the queued
    // CopyBgTilemapBufferToVram fires cannot show the old dialog box.
    DmaFill16(3, 0, (void *)BG_SCREEN_ADDR(30), BG_SCREEN_SIZE);
    FillBgTilemapBufferRect(0, 0, 0, 0, 32, 32, 0);

    // Hide lab background (BG1-3) and the player sprite — clean canvas.
    HideBg(1);
    HideBg(2);
    HideBg(3);
    spriteId = (u8)gTasks[taskId].data[2]; // tPlayerSpriteId (shared Birch task slot)
    if (spriteId != SPRITE_NONE)
        gSprites[spriteId].invisible = TRUE;

    // Save the lab-scene palettes before overwriting slots 0, 1 and 7; the
    // teardown restores them so "So it's [name]?" renders correctly.
    CpuCopy16(gPlttBufferUnfaded, sSavedBgPals, sizeof(sSavedBgPals));

    // Dark backdrop + the Options-menu text palette.
    LoadPalette(sNuzlockeMenuBg_Pal, BG_PLTT_ID(0), sizeof(sNuzlockeMenuBg_Pal));
    LoadPalette(sNuzlockeMenuText_Pal, BG_PLTT_ID(1), sizeof(sNuzlockeMenuText_Pal));

    titleId = AddWindow(&sTitleWindowTemplate);
    listId  = AddWindow(&sAdventureListWindowTemplate);
    gTasks[taskId].tWindowId = (s16)((titleId << 8) | listId);
    gTasks[taskId].tCursor   = cursor;

    LoadUserWindowBorderGfx(listId, NUZLOCKE_FRAME_TILE, BG_PLTT_ID(7));
    DrawStdFrameWithCustomTileAndPalette(titleId, FALSE, NUZLOCKE_FRAME_TILE, 7);
    DrawStdFrameWithCustomTileAndPalette(listId,  FALSE, NUZLOCKE_FRAME_TILE, 7);

    ShowBg(0);
    CopyBgTilemapBufferToVram(0);

    // WIN0 highlight, exactly as option_menu.c sets it up.
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WININ,  WININ_WIN0_BG0);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0
                                | WINOUT_WIN01_CLR | WINOUT_WIN01_OBJ);
    SetGpuReg(REG_OFFSET_BLDCNT,  BLDCNT_TGT1_BG0 | BLDCNT_EFFECT_DARKEN);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY,    4);
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);

    PutWindowTilemap(titleId);
    AdventurePrintTitle(titleId, page);

    PutWindowTilemap(listId);
    AdventurePrintList(listId, page, toggles, (u8)gTasks[taskId].tClauseBits, randomizer, cursor);
    CopyWindowToVram(listId, COPYWIN_FULL);

    gTasks[taskId].func = Task_AdventureMenuInput;
}

static void Task_AdventureMenuInput(u8 taskId)
{
    u8 listId  = (u8)(gTasks[taskId].tWindowId & 0xFF);
    u8 titleId = (u8)((gTasks[taskId].tWindowId >> 8) & 0xFF);
    u8 page    = (u8)gTasks[taskId].tPage;
    u8 toggles = (u8)gTasks[taskId].tToggles;
    u8 randomizer = (u8)gTasks[taskId].tRandomizer;
    u8 cursor  = (u8)gTasks[taskId].tCursor;
    u8 clauseBits = (u8)gTasks[taskId].tClauseBits;

    if (JOY_NEW(DPAD_DOWN))
    {
        cursor = AdventureMoveCursor(page, cursor, +1, toggles, randomizer);
        gTasks[taskId].tCursor = cursor;
        AdventurePrintList(listId, page, toggles, clauseBits, randomizer, cursor);
        PlaySE(SE_SELECT);
        return;
    }

    if (JOY_NEW(DPAD_UP))
    {
        cursor = AdventureMoveCursor(page, cursor, -1, toggles, randomizer);
        gTasks[taskId].tCursor = cursor;
        AdventurePrintList(listId, page, toggles, clauseBits, randomizer, cursor);
        PlaySE(SE_SELECT);
        return;
    }

    if (JOY_NEW(A_BUTTON) || JOY_NEW(DPAD_RIGHT) || JOY_NEW(DPAD_LEFT))
    {
        if (page == ADVENTURE_PAGE_MAIN)
        {
            if (cursor == ROW_GYM_ROSTERS)
            {
                toggles ^= ADVENTURE_TOGGLE_GYM;
            }
            else if (cursor == ROW_DIVERGENT_WILD)
            {
                toggles ^= ADVENTURE_TOGGLE_DIVERGENT;

                // No divergent spawns means nothing for the Divergent Clause to
                // bypass, so switching them off also drops the clause.
                if (!(toggles & ADVENTURE_TOGGLE_DIVERGENT))
                {
                    clauseBits &= (u8)~NUZLOCKE_CLAUSE_DIVERGENT;
                    gTasks[taskId].tClauseBits = clauseBits;
                }
            }
            else if (cursor == ROW_TERA)
            {
                toggles ^= ADVENTURE_TOGGLE_TERA;
            }
            else if (cursor == ROW_INFINITE_TMS)
            {
                toggles ^= ADVENTURE_TOGGLE_INFINITE_TMS;
            }
            else if (cursor == ROW_MINIMAL_STORY)
            {
                toggles ^= ADVENTURE_TOGGLE_MINIMAL;
            }
            else // ROW_NEXT_PAGE
            {
                gTasks[taskId].tPage   = ADVENTURE_PAGE_RANDOMIZER;
                gTasks[taskId].tCursor = ROW_WILD_RANDOMIZER;
                AdventurePrintTitle(titleId, ADVENTURE_PAGE_RANDOMIZER);
                AdventurePrintList(listId, ADVENTURE_PAGE_RANDOMIZER, toggles, clauseBits, randomizer, ROW_WILD_RANDOMIZER);
                PlaySE(SE_SELECT);
                return;
            }
        }
        else if (page == ADVENTURE_PAGE_RANDOMIZER)
        {
            if (cursor == ROW_WILD_RANDOMIZER)
            {
                u8 mode = AdventureRandomizerMode(randomizer);

                if (JOY_NEW(DPAD_LEFT))
                    mode = (mode + WILD_RANDOMIZER_WILD) % (WILD_RANDOMIZER_WILD + 1);
                else
                    mode = (mode + 1) % (WILD_RANDOMIZER_WILD + 1);

                randomizer = (randomizer & ADVENTURE_RANDOMIZER_DEPENDENT_MASK) | mode;
                // Switching the mode off clears every dependent row, just as
                // switching Nuzlocke off clears the clauses.
                if (mode == WILD_RANDOMIZER_OFF)
                    randomizer = WILD_RANDOMIZER_OFF;
            }
            else if (cursor == ROW_RANDOM_PKMN)
            {
                randomizer ^= ADVENTURE_RANDOMIZER_AREA;
            }
            else if (cursor == ROW_RANDOM_STARTERS)
            {
                randomizer ^= ADVENTURE_RANDOMIZER_STARTERS;
            }
            else if (cursor == ROW_RANDOM_STATIC_GIFT)
            {
                randomizer ^= ADVENTURE_RANDOMIZER_STATIC_GIFT;
            }
            else if (cursor == ROW_RANDOM_LEGENDARY)
            {
                randomizer ^= ADVENTURE_RANDOMIZER_LEGENDARY;
            }
            else // ROW_RANDOM_NEXT_PAGE
            {
                gTasks[taskId].tPage   = ADVENTURE_PAGE_CHALLENGE;
                gTasks[taskId].tCursor = ROW_NUZLOCKE;
                AdventurePrintTitle(titleId, ADVENTURE_PAGE_CHALLENGE);
                AdventurePrintList(listId, ADVENTURE_PAGE_CHALLENGE, toggles, clauseBits, randomizer, ROW_NUZLOCKE);
                PlaySE(SE_SELECT);
                return;
            }
        }
        else if (cursor == ROW_NUZLOCKE)
        {
            toggles ^= ADVENTURE_TOGGLE_NUZLOCKE;

            // Switching the rules off drops the clause selection, so a save can
            // never hold clauses without Nuzlocke being active.
            if (!(toggles & ADVENTURE_TOGGLE_NUZLOCKE))
            {
                clauseBits = 0;
                gTasks[taskId].tClauseBits = 0;
            }
        }
        else if (cursor < ROW_CONFIRM)
        {
            clauseBits ^= sClauseBitMasks[cursor - ROW_CLAUSE_FIRST];
            gTasks[taskId].tClauseBits = clauseBits;
        }
        else // ROW_CONFIRM
        {
            gTasks[taskId].tToggles = toggles;
            gTasks[taskId].tRandomizer = randomizer;
            gTasks[taskId].func = Task_AdventureFinish;
            return;
        }

        gTasks[taskId].tToggles = toggles;
        gTasks[taskId].tRandomizer = randomizer;
        AdventurePrintList(listId, page, toggles, clauseBits, randomizer, cursor);
        PlaySE(SE_SELECT);
        return;
    }

    if (JOY_NEW(B_BUTTON))
    {
        if (page == ADVENTURE_PAGE_CHALLENGE)
        {
            gTasks[taskId].tPage   = ADVENTURE_PAGE_RANDOMIZER;
            gTasks[taskId].tCursor = ROW_RANDOM_NEXT_PAGE;
            AdventurePrintTitle(titleId, ADVENTURE_PAGE_RANDOMIZER);
            AdventurePrintList(listId, ADVENTURE_PAGE_RANDOMIZER, toggles, clauseBits, randomizer, ROW_RANDOM_NEXT_PAGE);
        }
        else if (page == ADVENTURE_PAGE_RANDOMIZER)
        {
            gTasks[taskId].tPage   = ADVENTURE_PAGE_MAIN;
            gTasks[taskId].tCursor = ROW_NEXT_PAGE;
            AdventurePrintTitle(titleId, ADVENTURE_PAGE_MAIN);
            AdventurePrintList(listId, ADVENTURE_PAGE_MAIN, toggles, clauseBits, randomizer, ROW_NEXT_PAGE);
        }
        return;
    }

    if (JOY_NEW(START_BUTTON))
    {
        gTasks[taskId].tToggles = toggles;
        gTasks[taskId].tRandomizer = randomizer;
        gTasks[taskId].func = Task_AdventureFinish;
        return;
    }
}

// Shared teardown: remove both windows and restore display state.
static void NuzlockeClauseMenuTeardown(u8 taskId)
{
    u8 spriteId;

    if (gTasks[taskId].tWindowId != NUZLOCKE_WINDOWS_SENTINEL)
    {
        u8 listId  = (u8)(gTasks[taskId].tWindowId & 0xFF);
        u8 titleId = (u8)((gTasks[taskId].tWindowId >> 8) & 0xFF);

        // ClearStdWindowAndFrame wipes the interior tiles AND the 1-tile frame
        // border, preventing ghost outlines on the next screen.
        ClearStdWindowAndFrame(listId, TRUE);
        RemoveWindow(listId);
        ClearStdWindowAndFrame(titleId, TRUE);
        RemoveWindow(titleId);

        gTasks[taskId].tWindowId = NUZLOCKE_WINDOWS_SENTINEL;
    }

    // Disable WIN0 and restore the blend registers.
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
    SetGpuReg(REG_OFFSET_WIN0H,  0);
    SetGpuReg(REG_OFFSET_WIN0V,  0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDY,   0);

    // Restore the palettes saved before the menu loaded its own colours.
    LoadPalette(sSavedBgPals, BG_PLTT_ID(0), sizeof(sSavedBgPals));

    // The list window (baseBlock 0x01, 364 tiles) covers VRAM tiles 1-364, which
    // includes the Birch speech's frame tiles at 0xF3 and the dialogue-box tiles
    // at 0xFC.  FillWindowPixelBuffer overwrote those pixels, so reload them
    // before the name-confirm dialog is drawn.
    LoadMainMenuWindowFrameTiles(0, 0xF3);
    LoadMessageBoxGfx(0, NUZLOCKE_DLG_TILE_NUM, BG_PLTT_ID(15));

    // Restore BG0 Y-scroll and the lab background / player sprite.
    ChangeBgY(0, gTasks[taskId].tSavedBg0Y, BG_COORD_SET);
    ShowBg(1);
    ShowBg(2);
    ShowBg(3);
    spriteId = (u8)gTasks[taskId].data[2]; // tPlayerSpriteId (shared Birch task slot)
    if (spriteId != SPRITE_NONE)
        gSprites[spriteId].invisible = FALSE;
}

static void Task_AdventureFinish(u8 taskId)
{
    u8 toggles    = (u8)gTasks[taskId].tToggles;
    u8 clauseBits = (toggles & ADVENTURE_TOGGLE_NUZLOCKE) ? (u8)gTasks[taskId].tClauseBits : 0;
    u8 randomizer = (u8)gTasks[taskId].tRandomizer;
    u8 randomizerMode = AdventureRandomizerMode(randomizer);

    if (randomizerMode == WILD_RANDOMIZER_OFF)
        randomizer = WILD_RANDOMIZER_OFF;

    // The Divergent Clause cannot do anything without divergent wilds.  Strip it
    // here as well so a save started with them off never holds it, whichever
    // page the player left the menu from.
    if (!(toggles & ADVENTURE_TOGGLE_DIVERGENT))
        clauseBits &= (u8)~NUZLOCKE_CLAUSE_DIVERGENT;

    NuzlockeClauseMenuTeardown(taskId);

    // Don't apply the flags here: CB2_NewGame calls NewGameInitData() ->
    // ClearSav1(), which wipes every SaveBlock1 flag.  Stash the choices and
    // let CB2_NewGame re-apply them on the clean save.
    gPendingNuzlockeClauseBits = clauseBits;
    gPendingNuzlockeEnabled    = (toggles & ADVENTURE_TOGGLE_NUZLOCKE) != 0;
    gPendingGymRosters         = (toggles & ADVENTURE_TOGGLE_GYM) != 0;
    gPendingDivergentWild      = (toggles & ADVENTURE_TOGGLE_DIVERGENT) != 0;
    gPendingTeraEnabled        = (toggles & ADVENTURE_TOGGLE_TERA) != 0;
    gPendingInfiniteTMs        = (toggles & ADVENTURE_TOGGLE_INFINITE_TMS) != 0;
    gPendingMinimalStory       = (toggles & ADVENTURE_TOGGLE_MINIMAL) != 0;
    gPendingWildRandomizerMode = randomizerMode;
    gPendingWildRandomizerArea = (randomizer & ADVENTURE_RANDOMIZER_AREA) != 0;
    gPendingStarterRandomizer  = (randomizer & ADVENTURE_RANDOMIZER_STARTERS) != 0;
    gPendingStaticGiftRandomizer = (randomizer & ADVENTURE_RANDOMIZER_STATIC_GIFT) != 0;
    gPendingLegendaryRandomizer  = (randomizer & ADVENTURE_RANDOMIZER_LEGENDARY) != 0;

    // Continue to Birch's name-confirm dialog.
    gTasks[taskId].func = Task_NewGameBirchSpeech_ShowSoItsPlayerName;
}

// ── Script special wrappers ─────────────────────────────────────────────────
// Called via the `special` command in map/event scripts.

// End the nuzlocke run (mom's house voluntary quit, or other script triggers).
void Script_NuzlockeDisable(void)
{
    NuzlockeDisable();
}

// Mark the current map's region as having used its nuzlocke encounter slot.
// Kept as a manual override for event scripts; gifts and static encounters are
// handled by the engine (see NuzlockeGiftRefused / battle area tracking).
void NuzlockeMarkCurrentArea(void)
{
    if (IsNuzlockeActive())
        NuzlockeMarkAreaUsed(gMapHeader.regionMapSectionId);
}

// Gift PKMN Clause: with the clause ON a gift never touches the area slot, so
// nothing is refused.  With it OFF the gift competes for the slot like a wild
// catch, and a gift in an area that is already spoken for must not be accepted.
bool32 NuzlockeGiftRefused(void)
{
    if (!IsNuzlockeActive() || NuzlockeClauseGift())
        return FALSE;
    return NuzlockeAreaIsUsed(gMapHeader.regionMapSectionId);
}

// Called once a gift has been handed over: claims the area slot unless the Gift
// PKMN clause keeps gifts off the slot.
void NuzlockeConsumeAreaForGift(void)
{
    if (!IsNuzlockeActive() || NuzlockeClauseGift())
        return;
    NuzlockeMarkAreaUsed(gMapHeader.regionMapSectionId);
}

// Clear the current map's nuzlocke encounter slot so the area is free again.
// Used after scripted events that should NOT consume the encounter slot
// (e.g. the Route 103 rival fight — call at the end of that event script so
// the slot remains available for the player's first real wild encounter).
void NuzlockeClearCurrentArea(void)
{
    u8 mapSec = gMapHeader.regionMapSectionId;
    if (!IsNuzlockeActive() || mapSec >= MAPSEC_NONE)
        return;
    gSaveBlock1Ptr->nuzlockeCaughtAreas[mapSec / 8] &= (u8)~(1u << (mapSec % 8));
}

// The plaque draws the clause list itself, so the panel reads the same labels
// the adventure menu uses instead of a second text table.
STATIC_ASSERT(NUZLOCKE_CLAUSE_MAX == CLAUSE_COUNT, NuzlockeClauseMaxMismatch);
u8 NuzlockeGetActiveClauseNames(const u8 **names)
{
    u8 i, count = 0;

    for (i = 0; i < CLAUSE_COUNT; i++)
    {
        if (FlagGet(sClauseFlags[i]))
            names[count++] = sClauseNames[i];
    }
    return count;
}

// Build a human-readable list of the player's active nuzlocke clauses into
// gStringVar4.  Call via `special NuzlockeGetRulesText` before a
// `msgbox gStringVar4, MSGBOX_DEFAULT` in event scripts.
void NuzlockeGetRulesText(void)
{
    static const u8 sText_SpeciesClause[] = _("Species Clause");
    static const u8 sText_ShinyClause[]   = _("Shiny Clause");
    static const u8 sText_GiftClause[]    = _("Gift Clause");
    static const u8 sText_NoItemsClause[] = _("No Items in Battle");
    static const u8 sText_StaticClause[]  = _("Static Clause");
    static const u8 sText_DivergentClause[] = _("Divergent Clause");
    static const u8 sText_None[]          = _("No special clauses are\nactive.");
    // Index order matches sClauseFlags, so adding a clause means one table row.
    static const u8 *const sRulesText[CLAUSE_COUNT] = {
        sText_SpeciesClause,
        sText_ShinyClause,
        sText_GiftClause,
        sText_NoItemsClause,
        sText_StaticClause,
        sText_DivergentClause,
    };

    const u8 *lines[CLAUSE_COUNT];
    u8 count = 0;
    u8 i;

    for (i = 0; i < CLAUSE_COUNT; i++)
    {
        if (FlagGet(sClauseFlags[i]))
            lines[count++] = sRulesText[i];
    }

    if (count == 0)
    {
        StringCopy(gStringVar4, sText_None);
        return;
    }

    // Build the list: 2 clauses per dialog page.
    // Line N even-indexed (0,2,4) → CHAR_NEWLINE (same page), odd (1,3,5) → CHAR_PARAGRAPH (new page).
    *gStringVar4 = EOS;
    u8 *dst = gStringVar4;
    for (i = 0; i < count; i++)
    {
        dst = StringAppend(dst, lines[i]);
        if (i < count - 1)
        {
            *dst++ = ((i & 1) == 0) ? CHAR_NEWLINE : CHAR_PROMPT_CLEAR;
            *dst   = EOS;
        }
    }
}

// ── Secret base displays ──────────────────────────────────────────────────────
// The base keeps the run's record: the memorial stone names the mons permadeath
// took, the ledger lists the map sections whose encounter slot is spent.  Both
// build their message in gStringVar4 for a `msgbox gStringVar4` in the base's
// scripts, so the display objects stay text-free and the lists cannot drift
// from the save data they describe.

#define DISPLAY_LINES_PER_PAGE 2
#define DISPLAY_MAX_ENTRIES    9

static const u8 sText_LevelTag[] = _("  Lv");

// Moves to the next line of a two-line message page.  `linesOnPage` counts the
// lines already used on the current page, so a caller with a one-line header
// starts it at 1 and the first entry lands under the header.
static u8 *NextDisplayLine(u8 *dst, u8 *linesOnPage)
{
    if (*linesOnPage == 0)
    {
        // The page was just cleared, so the entry starts it.
    }
    else if (*linesOnPage < DISPLAY_LINES_PER_PAGE)
    {
        *dst++ = CHAR_NEWLINE;
    }
    else
    {
        *dst++ = CHAR_PROMPT_CLEAR;
        *linesOnPage = 0;
    }
    (*linesOnPage)++;
    *dst = EOS;
    return dst;
}

static u8 *AppendFallenMon(u8 *dst, const u8 *nickname, u32 level)
{
    dst = StringCopy(dst, nickname);
    dst = StringCopy(dst, sText_LevelTag);
    return ConvertIntToDecimalStringN(dst, level, STR_CONV_MODE_LEFT_ALIGN, 3);
}

static u16 CountFallenMons(void)
{
    u16 count = 0;
    u32 i;
    u8 box, slot;

    for (i = 0; i < CalculatePlayerPartyCount(); i++)
    {
        if (NuzlockeMonIsDead(&gParties[B_TRAINER_PLAYER][i].box))
            count++;
    }
    for (box = 0; box < TOTAL_BOXES_COUNT; box++)
    {
        for (slot = 0; slot < IN_BOX_COUNT; slot++)
        {
            struct BoxPokemon *mon = GetBoxedMonPtr(box, slot);

            if (GetBoxMonData(mon, MON_DATA_SPECIES, NULL) != SPECIES_NONE
             && NuzlockeMonIsDead(mon))
                count++;
        }
    }
    return count;
}

// The framed memorial panel reads the same walk as CountFallenMons and the text
// version: dead mons stay where they fell, so party order then box order is the
// only ordering the save can offer.
u16 NuzlockeGetMemorialEntries(struct NuzlockeMemorialEntry *entries, u16 max)
{
    u16 count = 0;
    u32 i;
    u8 box, slot;

    for (i = 0; i < CalculatePlayerPartyCount() && count < max; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];

        if (!NuzlockeMonIsDead(&mon->box))
            continue;
        entries[count].personality = GetMonData(mon, MON_DATA_PERSONALITY, NULL);
        entries[count].species = GetMonData(mon, MON_DATA_SPECIES, NULL);
        entries[count].level = GetMonData(mon, MON_DATA_LEVEL, NULL);
        GetMonData(mon, MON_DATA_NICKNAME, entries[count].nickname);
        count++;
    }
    for (box = 0; box < TOTAL_BOXES_COUNT && count < max; box++)
    {
        for (slot = 0; slot < IN_BOX_COUNT && count < max; slot++)
        {
            struct BoxPokemon *mon = GetBoxedMonPtr(box, slot);

            if (GetBoxMonData(mon, MON_DATA_SPECIES, NULL) == SPECIES_NONE
             || !NuzlockeMonIsDead(mon))
                continue;
            entries[count].personality = GetBoxMonData(mon, MON_DATA_PERSONALITY, NULL);
            entries[count].species = GetBoxMonData(mon, MON_DATA_SPECIES, NULL);
            entries[count].level = GetBoxMonData(mon, MON_DATA_LEVEL, NULL);
            GetBoxMonData(mon, MON_DATA_NICKNAME, entries[count].nickname);
            count++;
        }
    }
    return count;
}

void NuzlockeGetMemorialText(void)
{
    static const u8 sText_None[]   = _("The stone is blank.\n"
                                       "Nobody has fallen yet.");
    static const u8 sText_Header[] = _("In memory of the fallen:");
    static const u8 sText_And[]    = _("...and ");
    static const u8 sText_More[]   = _(" more.");
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    u8 linesOnPage = 1;
    u8 *dst;
    u16 total, shown = 0;
    u32 i;
    u8 box, slot;

    total = CountFallenMons();
    if (total == 0)
    {
        StringCopy(gStringVar4, sText_None);
        return;
    }

    // Party first, then the boxes in storage order: dead mons stay where they
    // fell, so this is the only order the save can offer.
    dst = StringCopy(gStringVar4, sText_Header);
    for (i = 0; i < CalculatePlayerPartyCount() && shown < DISPLAY_MAX_ENTRIES; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];

        if (!NuzlockeMonIsDead(&mon->box))
            continue;
        GetMonData(mon, MON_DATA_NICKNAME, nickname);
        dst = NextDisplayLine(dst, &linesOnPage);
        dst = AppendFallenMon(dst, nickname, GetMonData(mon, MON_DATA_LEVEL, NULL));
        shown++;
    }
    for (box = 0; box < TOTAL_BOXES_COUNT && shown < DISPLAY_MAX_ENTRIES; box++)
    {
        for (slot = 0; slot < IN_BOX_COUNT && shown < DISPLAY_MAX_ENTRIES; slot++)
        {
            struct BoxPokemon *mon = GetBoxedMonPtr(box, slot);

            if (GetBoxMonData(mon, MON_DATA_SPECIES, NULL) == SPECIES_NONE
             || !NuzlockeMonIsDead(mon))
                continue;
            GetBoxMonData(mon, MON_DATA_NICKNAME, nickname);
            dst = NextDisplayLine(dst, &linesOnPage);
            dst = AppendFallenMon(dst, nickname, GetBoxMonData(mon, MON_DATA_LEVEL, NULL));
            shown++;
        }
    }

    if (total > shown)
    {
        dst = NextDisplayLine(dst, &linesOnPage);
        dst = StringCopy(dst, sText_And);
        dst = ConvertIntToDecimalStringN(dst, total - shown, STR_CONV_MODE_LEFT_ALIGN, 3);
        dst = StringCopy(dst, sText_More);
    }
}

void NuzlockeGetLedgerText(void)
{
    static const u8 sText_None[]    = _("The ledger is empty.\n"
                                        "No area is claimed yet.");
    static const u8 sText_Header[]  = _("Encounters claimed: ");
    static const u8 sText_Unknown[] = _("UNKNOWN");
    static const u8 sText_And[]     = _("...and ");
    static const u8 sText_More[]    = _(" more areas.");
    u8 name[MAP_NAME_LENGTH + 1];
    u8 linesOnPage = 1;
    u8 *dst;
    u16 mapSec, total = 0, shown = 0;

    for (mapSec = 0; mapSec < MAPSEC_NONE; mapSec++)
    {
        if (NuzlockeAreaIsUsed(mapSec))
            total++;
    }

    if (total == 0)
    {
        StringCopy(gStringVar4, sText_None);
        return;
    }

    dst = StringCopy(gStringVar4, sText_Header);
    dst = ConvertIntToDecimalStringN(dst, total, STR_CONV_MODE_LEFT_ALIGN, 3);
    for (mapSec = 0; mapSec < MAPSEC_NONE && shown < DISPLAY_MAX_ENTRIES; mapSec++)
    {
        if (!NuzlockeAreaIsUsed(mapSec))
            continue;
        GetMapNameGeneric(name, mapSec);
        if (name[0] == EOS)
            StringCopy(name, sText_Unknown);
        dst = NextDisplayLine(dst, &linesOnPage);
        dst = StringCopy(dst, name);
        shown++;
    }

    if (total > shown)
    {
        dst = NextDisplayLine(dst, &linesOnPage);
        dst = StringCopy(dst, sText_And);
        dst = ConvertIntToDecimalStringN(dst, total - shown, STR_CONV_MODE_LEFT_ALIGN, 3);
        dst = StringCopy(dst, sText_More);
    }
}
