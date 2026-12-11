#include "global.h"
#include "bg.h"
#include "event_data.h"
#include "field_effect.h"
#include "graphics.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "nuzlocke.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "region_map.h"
#include "regions.h"
#include "sound.h"
#include "sprite.h"
#include "strings.h"
#include "string_util.h"
#include "text.h"
#include "text_window.h"
#include "window.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "constants/songs.h"

/*
 *  This is the type of map shown when interacting with the metatiles for
 *  a wall-mounted Region Map (on the wall of the Pokemon Centers near the PC)
 *  It does not zoom, and pressing A or B closes the map
 *
 *  For the region map in the pokenav, see pokenav_region_map.c
 *  For the region map in the pokedex, see pokdex_area_screen.c/pokedex_area_region_map.c
 *  For the fly map, and utility functions all of the maps use, see region_map.c
 *
 *  The nuzlocke secret base reuses the same screen twice: the catch ledger
 *  shows the map with the encounter for the section under the cursor, and the
 *  rules plaque is a plain panel with no map behind it.  All three share the
 *  window and fade plumbing because a field callback swap has to come back
 *  through the same path either way.
 */

enum FieldPanelMode {
    PANEL_REGION_MAP,      // wall-mounted map
    PANEL_ENCOUNTER_LOG,   // catch ledger
};

// The two base displays render on top of the field instead of swapping it out.
enum OverlayPanelMode {
    OVERLAY_RULES,
    OVERLAY_MEMORIAL,
};

enum {
    WIN_MAPSEC_NAME,
    WIN_TITLE,
    WIN_ENCOUNTER,
    WIN_START_HINT,
};

enum {
    TAG_PLAYER_ICON,
    TAG_CURSOR,
    TAG_AREA_MARKER,
};

enum HighlightMode {
    HIGHLIGHT_NONE,
    HIGHLIGHT_OPEN,
    HIGHLIGHT_TAKEN,
};

#define PANEL_WINDOW_FRAME_TILE 0x27
#define PANEL_WINDOW_FRAME_PAL  13

// The cursor walks the layout one cell in from the top-left corner, and one
// cell is 8 px with its sprite anchored at the centre.
#define PANEL_MAP_COLUMNS       28
#define PANEL_MAP_ROWS          15
#define PANEL_MAP_X_MIN         1
#define PANEL_MAP_Y_MIN         2
#define PANEL_CELL_SIZE         8
#define PANEL_CELL_CENTER       4

// A full Hoenn map has ~35 catchable sections, and the panel already owns the
// cursor, the player icon and one mon icon out of MAX_SPRITES.
#define HIGHLIGHT_MARKER_MAX    60

// The hosted-location landmark is a BG0 tile, not a sprite: the OAM budget above
// is already shared by the cursor, the player icon and the highlight markers.
// The panel's window blocks end at 127, so 0x1C0 is free tile space and palette
// 14 is the one slot the screen leaves alone (the map uses 7-9, the window frame
// 13 and the text 15).
#define HOSTED_ICON_TILE        0x1C0
#define HOSTED_ICON_PAL         14
#define HOSTED_ICON_MAX         32

// The card owns the bottom-right corner.  Its frame is a tile on every side, so
// a three-row interior only fits on the screen if the top border takes the map's
// last row, which is open sea here: the layout has nothing south-east of col 13,
// and stopping at col 15 leaves Southern Island's own cell visible.
#define PANEL_CARD_LEFT     15
#define PANEL_CARD_TOP      16
#define PANEL_CARD_WIDTH    14
#define PANEL_CARD_HEIGHT   3

// The mon icon is 32 px against a 24 px interior, so it sits on the card's top-
// left corner as a badge: its top is flush with the frame's top line and its
// right edge stops where the text column (PANEL_CARD_TEXT_X) begins.
#define PANEL_CARD_ICON_X   (PANEL_CARD_LEFT * 8 + 12)
#define PANEL_CARD_ICON_Y   (PANEL_CARD_TOP * 8 + 8)
#define PANEL_CARD_TEXT_X   28

static EWRAM_DATA struct {
    MainCallback callback;
    u32 unused;
    struct RegionMap regionMap;
    u16 state;
    u8 mode;
    u8 monIconSpriteId;
    u8 countText[10];
    u8 entryName[MAP_NAME_LENGTH + 2];
    u8 encounterCount;
    u8 encounterIndex;
    u8 highlightMode;
    u8 highlightCount;
    u8 highlightSpriteIds[HIGHLIGHT_MARKER_MAX];
    u16 highlightedSecs[HIGHLIGHT_MARKER_MAX];
    struct NuzlockeAreaEncounter encounters[NUZLOCKE_AREA_ENCOUNTER_MAX];
} *sFieldRegionMapHandler = NULL;

static void MCB2_InitRegionMapRegisters(void);
static void VBCB_FieldUpdateRegionMap(void);
static void MCB2_FieldUpdateRegionMap(void);
static void FieldUpdateRegionMap(void);
static void PrintRegionMapSecName(void);
static void PrintTitleWindowText(void);
static void PrintCardText(const u8 *text, u8 y);
static void DrawEncounterWindow(void);
static void DrawStartHintWindow(void);
static void DrawRulesPanel(u8 windowId);
static void FieldInitOverlayPanel(MainCallback callback, u8 mode);
static void DrawHostedIcons(void);
static void RebuildEncounters(void);
static void RebuildHighlightMarkers(void);
static void DestroyHighlightMarkers(void);
static void AddHighlightMarker(u16 mapSec);
static void SpriteCB_HighlightMarker(struct Sprite *sprite);

static const struct BgTemplate sFieldRegionMapBgTemplates[] = {
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    }, {
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 28,
        .screenSize = 2,
        .paletteMode = 1,
        .priority = 2,
        .baseTile = 0
    }
};

// The frame tiles are loaded at tile 0x27, so the window tile blocks start at 1
// and skip over 39-47.  Each window owns exactly width*height tiles, so the
// blocks stay adjacent.
static const struct WindowTemplate sFieldRegionMapWindowTemplates[] =
{
    [WIN_MAPSEC_NAME] = {
        .bg = 0,
        .tilemapLeft = 17,
        .tilemapTop = 17,
        .width = 12,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 1
    },
    [WIN_TITLE] = {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 1,
        .width = 7,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 25
    },
    // The ledger's card, in the bottom-right corner, holds the area name itself.
    [WIN_ENCOUNTER] = {
        .bg = 0,
        .tilemapLeft = PANEL_CARD_LEFT,
        .tilemapTop = PANEL_CARD_TOP,
        .width = PANEL_CARD_WIDTH,
        .height = PANEL_CARD_HEIGHT,
        .paletteNum = 15,
        .baseBlock = 48
    },
    // START's box takes the corner the wall map uses for its area name: its
    // frame lands inside the screen (rows 0-3, columns 18-29) and both the mode
    // word and the key glyph share one row.
    [WIN_START_HINT] = {
        .bg = 0,
        .tilemapLeft = 19,
        .tilemapTop = 1,
        .width = 10,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 108
    },
    DUMMY_WIN_TEMPLATE
};

// The landmark glyph, reused to pin a location the region map draws on top of
// the route it runs under.  Its black pixels are palette index 0, so the map
// shows through them.
static const u32 sHostedIconGfx[] = INCGFX_U32("graphics/pokenav/condition/landmark.png", ".4bpp");
static const u16 sHostedIconPal[] = INCGFX_U16("graphics/pokenav/condition/landmark.png", ".gbapal");

// The dex's own area highlight: the round marker it draws for areas where a
// Pokémon can be found, with the same blink.
static const u8 sAreaMarkerGfx[] = INCGFX_U8("graphics/pokedex/area_marker.png", ".4bpp");
static const u16 sAreaMarkerPal[] = INCGFX_U16("graphics/pokedex/area_marker.png", ".gbapal");

static const struct OamData sAreaMarkerOam =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    // The map and every window are BG0 at priority 0; the same value keeps the
    // marker in front of both.
    .priority = 0
};

static const struct SpriteTemplate sAreaMarkerTemplate =
{
    .tileTag = TAG_AREA_MARKER,
    .paletteTag = TAG_AREA_MARKER,
    .oam = &sAreaMarkerOam,
    .callback = SpriteCB_HighlightMarker,
};

static const u8 sText_NoEncounter[] = _("No encounter");
static const u8 sText_RulesTitle[] = _("RULES IN EFFECT");
static const u8 sText_NoClauses[] = _("No clauses are active.");
static const u8 sText_ClosePanel[] = _("B: CLOSE");
static const u8 sText_Shiny[] = _("SHINY");
static const u8 sText_Divergent[] = _("DIVERGENT");
static const u8 sText_Static[] = _("STATIC");
static const u8 sText_LeftArrow[] = _("{LEFT_ARROW}");
static const u8 sText_RightArrow[] = _("{RIGHT_ARROW}");
static const u8 sText_Slash[] = _("/");
static const u8 sText_StartButton[] = _("{START_BUTTON}");
// The START box names the marker layer the key cycles: nothing, every open
// route, or every claimed one.
static const u8 sText_HighlightNone[] = _("NONE");
static const u8 sText_HighlightOpen[] = _("OPEN");
static const u8 sText_HighlightTaken[] = _("TAKEN");

static void FieldInitPanel(MainCallback callback, u8 mode)
{
    SetVBlankCallback(NULL);
    sFieldRegionMapHandler = Alloc(sizeof(*sFieldRegionMapHandler));
    sFieldRegionMapHandler->state = 0;
    sFieldRegionMapHandler->callback = callback;
    sFieldRegionMapHandler->mode = mode;
    sFieldRegionMapHandler->monIconSpriteId = SPRITE_NONE;
    sFieldRegionMapHandler->encounterCount = 0;
    sFieldRegionMapHandler->encounterIndex = 0;
    sFieldRegionMapHandler->highlightMode = HIGHLIGHT_NONE;
    sFieldRegionMapHandler->highlightCount = 0;
    SetMainCallback2(MCB2_InitRegionMapRegisters);
}

void FieldInitRegionMap(MainCallback callback)
{
    FieldInitPanel(callback, PANEL_REGION_MAP);
}

void FieldInitEncounterLogMap(MainCallback callback)
{
    FieldInitPanel(callback, PANEL_ENCOUNTER_LOG);
}

void FieldInitClausePanel(MainCallback callback)
{
    FieldInitOverlayPanel(callback, OVERLAY_RULES);
}

void FieldInitMemorialPanel(MainCallback callback)
{
    FieldInitOverlayPanel(callback, OVERLAY_MEMORIAL);
}

static void MCB2_InitRegionMapRegisters(void)
{
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(1, sFieldRegionMapBgTemplates, ARRAY_COUNT(sFieldRegionMapBgTemplates));
    InitWindows(sFieldRegionMapWindowTemplates);
    DeactivateAllTextPrinters();
    LoadUserWindowBorderGfx(0, PANEL_WINDOW_FRAME_TILE, BG_PLTT_ID(PANEL_WINDOW_FRAME_PAL));
    // The windows print in the dialogue palette, which the field only loads when
    // a message box is opened.  The plaque and the ledger open without one.
    LoadPalette(GetOverworldTextboxPalettePtr(), BG_PLTT_ID(15), PLTT_SIZE_4BPP);
    ClearScheduledBgCopiesToVram();
    SetMainCallback2(MCB2_FieldUpdateRegionMap);
    SetVBlankCallback(VBCB_FieldUpdateRegionMap);
}

static void VBCB_FieldUpdateRegionMap(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void MCB2_FieldUpdateRegionMap(void)
{
    FieldUpdateRegionMap();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
    DoScheduledBgTilemapCopiesToVram();
}

static void FieldUpdateRegionMap(void)
{
    switch (sFieldRegionMapHandler->state)
    {
    case 0:
        InitRegionMap(&sFieldRegionMapHandler->regionMap, FALSE);
        CreateRegionMapPlayerIcon(TAG_PLAYER_ICON, TAG_PLAYER_ICON);
        CreateRegionMapCursor(TAG_CURSOR, TAG_CURSOR);
        if (sFieldRegionMapHandler->mode == PANEL_ENCOUNTER_LOG)
        {
            struct SpriteSheet sheet = {sAreaMarkerGfx, sizeof(sAreaMarkerGfx), TAG_AREA_MARKER};
            struct SpritePalette palette = {sAreaMarkerPal, TAG_AREA_MARKER};

            LoadMonIconPalettes();
            LoadSpriteSheet(&sheet);
            LoadSpritePalette(&palette);
            LoadBgTiles(0, sHostedIconGfx, sizeof(sHostedIconGfx), HOSTED_ICON_TILE);
            LoadPalette(sHostedIconPal, BG_PLTT_ID(HOSTED_ICON_PAL), PLTT_SIZE_4BPP);
        }
        sFieldRegionMapHandler->state++;
        break;
    case 1:
        switch (sFieldRegionMapHandler->mode)
        {
        case PANEL_ENCOUNTER_LOG:
            RebuildEncounters();
            DrawHostedIcons();
            DrawEncounterWindow();
            DrawStdFrameWithCustomTileAndPalette(WIN_START_HINT, FALSE, PANEL_WINDOW_FRAME_TILE, 0xd);
            DrawStartHintWindow();
            break;
        default:
            DrawStdFrameWithCustomTileAndPalette(WIN_TITLE, FALSE, PANEL_WINDOW_FRAME_TILE, 0xd);
            FillWindowPixelBuffer(WIN_TITLE, PIXEL_FILL(1));
            PrintTitleWindowText();
            ScheduleBgCopyTilemapToVram(0);
            DrawStdFrameWithCustomTileAndPalette(WIN_MAPSEC_NAME, FALSE, PANEL_WINDOW_FRAME_TILE, 0xd);
            PrintRegionMapSecName();
            break;
        }
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        sFieldRegionMapHandler->state++;
        break;
    case 2:
        ShowBg(0);
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
        ShowBg(2);
        sFieldRegionMapHandler->state++;
        break;
    case 3:
        if (!gPaletteFade.active)
        {
            sFieldRegionMapHandler->state++;
        }
        break;
    case 4:
        if (sFieldRegionMapHandler->mode == PANEL_ENCOUNTER_LOG)
        {
            if (JOY_NEW(START_BUTTON))
            {
                sFieldRegionMapHandler->highlightMode++;
                if (sFieldRegionMapHandler->highlightMode > HIGHLIGHT_TAKEN)
                    sFieldRegionMapHandler->highlightMode = HIGHLIGHT_NONE;
                PlaySE(SE_SELECT);
                RebuildHighlightMarkers();
                DrawStartHintWindow();
                ScheduleBgCopyTilemapToVram(0);
            }
            if (sFieldRegionMapHandler->encounterCount > 1
             && (JOY_NEW(L_BUTTON) || JOY_NEW(R_BUTTON)))
            {
                if (JOY_NEW(L_BUTTON))
                    sFieldRegionMapHandler->encounterIndex =
                        (sFieldRegionMapHandler->encounterIndex + sFieldRegionMapHandler->encounterCount - 1)
                        % sFieldRegionMapHandler->encounterCount;
                else
                    sFieldRegionMapHandler->encounterIndex =
                        (sFieldRegionMapHandler->encounterIndex + 1)
                        % sFieldRegionMapHandler->encounterCount;
                PlaySE(SE_SELECT);
                PrintRegionMapSecName();
                DrawEncounterWindow();
            }
        }
        switch (DoRegionMapInputCallback())
        {
        case MAP_INPUT_MOVE_END:
                if (sFieldRegionMapHandler->mode == PANEL_ENCOUNTER_LOG)
                    RebuildEncounters();
                PrintRegionMapSecName();
                PrintTitleWindowText();
                if (sFieldRegionMapHandler->mode == PANEL_ENCOUNTER_LOG)
                    DrawEncounterWindow();
                break;
        case MAP_INPUT_A_BUTTON:
        case MAP_INPUT_B_BUTTON:
                sFieldRegionMapHandler->state++;
                break;
        case MAP_INPUT_R_BUTTON:
                if (sFieldRegionMapHandler->mode == PANEL_REGION_MAP
                    && sFieldRegionMapHandler->regionMap.mapSecType == MAPSECTYPE_CITY_CANFLY
                    && FlagGet(OW_FLAG_POKE_RIDER) && Overworld_MapTypeAllowsTeleportAndFly(gMapHeader.mapType) == TRUE)
                {
                    PlaySE(SE_SELECT);
                    SetFlyDestination(&sFieldRegionMapHandler->regionMap);
                    gSkipShowMonAnim = TRUE;
                    ReturnToFieldFromFlyMapSelect();
                }
        }
        break;
    case 5:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        sFieldRegionMapHandler->state++;
        break;
    case 6:
        if (!gPaletteFade.active)
        {
            if (sFieldRegionMapHandler->mode == PANEL_ENCOUNTER_LOG)
            {
                if (sFieldRegionMapHandler->monIconSpriteId != SPRITE_NONE)
                    FreeAndDestroyMonIconSprite(&gSprites[sFieldRegionMapHandler->monIconSpriteId]);
                FreeMonIconPalettes();
                DestroyHighlightMarkers();
                FreeSpriteTilesByTag(TAG_AREA_MARKER);
                FreeSpritePaletteByTag(TAG_AREA_MARKER);
            }
            FreeRegionMapIconResources();
            SetMainCallback2(sFieldRegionMapHandler->callback);
            TRY_FREE_AND_SET_NULL(sFieldRegionMapHandler);
            FreeAllWindowBuffers();
        }
        break;
    }
}

// Areas the layout has no cell of its own for: their entry point lands on the
// route that runs over them (Rusturf Tunnel on Route 116, the caves on their
// routes).  The arealess specials all share the unused 0,0 entry, so that corner
// is excluded outright.
static bool32 IsHostedSection(u16 mapSec)
{
    const struct RegionMapLocation *entry;
    mapsec_u16_t cell;

    if (mapSec >= MAPSEC_NONE
     || GetRegionForSectionId(mapSec) != REGION_HOENN
     || GetMapsecType(mapSec) != MAPSECTYPE_ROUTE)
        return FALSE;

    entry = &gRegionMapEntries[mapSec];
    if (entry->width != 1 || entry->height != 1)
        return FALSE;
    if (entry->x == 0 && entry->y == 0)
        return FALSE;

    cell = GetRegionMapSecIdAt(entry->x + PANEL_MAP_X_MIN, entry->y + PANEL_MAP_Y_MIN);
    return cell != MAPSEC_NONE && cell != mapSec;
}

// The layout cell under the cursor belongs to the route a hosted area is drawn
// on, so the layout id alone can never name Rusturf Tunnel.  The hosted area
// whose own entry point covers the cursor wins, which is the location the
// player is pointing at; anything else keeps the layout's answer.
static u16 GetHoveredSection(void)
{
    u16 mapSec = sFieldRegionMapHandler->regionMap.mapSecId;
    s16 x = (s16)sFieldRegionMapHandler->regionMap.cursorPosX - PANEL_MAP_X_MIN;
    s16 y = (s16)sFieldRegionMapHandler->regionMap.cursorPosY - PANEL_MAP_Y_MIN;
    u16 sec;

    if (mapSec >= MAPSEC_NONE)
        return mapSec;

    for (sec = 0; sec < MAPSEC_NONE; sec++)
    {
        const struct RegionMapLocation *entry = &gRegionMapEntries[sec];

        if (!IsHostedSection(sec))
            continue;
        if (x < entry->x || x >= entry->x + entry->width)
            continue;
        if (y < entry->y || y >= entry->y + entry->height)
            continue;
        return sec;
    }

    return mapSec;
}

// The hovered section normally names itself; a hosted off-map area takes over
// its own cell, and while the card cycles a catch the catch's area wins, so the
// player can tell Rusturf Tunnel from the Route 116 it is drawn on.
static const u8 *GetShownSectionName(void)
{
    const u8 *name = sFieldRegionMapHandler->regionMap.mapSecName;
    u16 shown = GetHoveredSection();

    if (sFieldRegionMapHandler->encounterCount != 0)
        shown = sFieldRegionMapHandler->encounters[sFieldRegionMapHandler->encounterIndex].mapSec;
    if (shown != sFieldRegionMapHandler->regionMap.mapSecId)
    {
        GetMapNameGeneric(sFieldRegionMapHandler->entryName, shown);
        name = sFieldRegionMapHandler->entryName;
    }
    return name;
}

static void PrintRegionMapSecName(void)
{
    // The ledger's card carries the area name on its first row.
    if (sFieldRegionMapHandler->mode == PANEL_ENCOUNTER_LOG)
        return;

    FillWindowPixelBuffer(WIN_MAPSEC_NAME, PIXEL_FILL(1));

    if (sFieldRegionMapHandler->regionMap.mapSecType != MAPSECTYPE_NONE)
        AddTextPrinterParameterized(WIN_MAPSEC_NAME, FONT_NORMAL,
            sFieldRegionMapHandler->regionMap.mapSecName, 0, 1, 0, NULL);
    ScheduleBgCopyTilemapToVram(0);
}

static void PrintTitleWindowText(void)
{
    static const u8 FlyPromptText[] = _("{R_BUTTON} FLY");
    const u8 *text;
    u32 width = GetWindowAttribute(WIN_TITLE, WINDOW_WIDTH) * 8;

    // The ledger has no title corner: its area name window sits there.
    if (sFieldRegionMapHandler->mode == PANEL_ENCOUNTER_LOG)
        return;

    if (sFieldRegionMapHandler->mode == PANEL_REGION_MAP
          && sFieldRegionMapHandler->regionMap.mapSecType == MAPSECTYPE_CITY_CANFLY
          && FlagGet(OW_FLAG_POKE_RIDER) && Overworld_MapTypeAllowsTeleportAndFly(gMapHeader.mapType) == TRUE)
    {
        text = FlyPromptText;
    }
    else
    {
        text = IS_FRLG ? gText_Kanto : gText_Hoenn;
    }

    FillWindowPixelBuffer(WIN_TITLE, PIXEL_FILL(1));
    AddTextPrinterParameterized(WIN_TITLE, FONT_NORMAL, text,
        GetStringCenterAlignXOffset(FONT_NORMAL, text, width), 1, 0, NULL);
    ScheduleBgCopyTilemapToVram(0);
}

// A cell answers for its own section only: a hosted area owns the one cell its
// ball is pinned to, so pointing at Rusturf's ball reads Rusturf's mon while the
// rest of Route 116 keeps Route 116's.  A hosted cell with nothing recorded
// falls back to the route it is drawn on.  One scan per cursor position, party
// first then boxes in storage order, so cycling is stable between redraws.
static void RebuildEncounters(void)
{
    u16 section = GetHoveredSection();
    u8 count = NuzlockeGetAreaEncounters(&section, 1,
        sFieldRegionMapHandler->encounters, NUZLOCKE_AREA_ENCOUNTER_MAX);

    if (count == 0 && section != sFieldRegionMapHandler->regionMap.mapSecId)
    {
        section = sFieldRegionMapHandler->regionMap.mapSecId;
        count = NuzlockeGetAreaEncounters(&section, 1,
            sFieldRegionMapHandler->encounters, NUZLOCKE_AREA_ENCOUNTER_MAX);
    }

    sFieldRegionMapHandler->encounterCount = count;
    sFieldRegionMapHandler->encounterIndex = 0;
}

// The card's rows are anchored to its right edge.  A string wider than the text
// column starts at the column's left edge instead, so the engine clips its tail
// rather than letting it run back over the mon icon.
static void PrintCardText(const u8 *text, u8 y)
{
    s32 x = GetStringRightAlignXOffset(FONT_SMALL, text,
        GetWindowAttribute(WIN_ENCOUNTER, WINDOW_WIDTH) * 8 - 2);

    if (x < PANEL_CARD_TEXT_X)
        x = PANEL_CARD_TEXT_X;
    AddTextPrinterParameterized(WIN_ENCOUNTER, FONT_SMALL, text, x, y, 0, NULL);
}

// The ledger's info card: the area name on the first row, then the mon whose
// met location is that section, with the same party icon the menus draw, and the
// clause that allowed it on the second.  Several catches can share a section
// (shiny, divergent and static clauses), so L/R cycles the list and the counter
// takes the free end of the name's row.  The level is deliberately absent: the
// card is a location record.
static void DrawEncounterWindow(void)
{
    struct NuzlockeAreaEncounter *encounter = NULL;
    const u8 *marker = NULL;
    const u8 *name = GetShownSectionName();
    u8 text[32];
    u8 *dst;
    u8 spriteId;
    s32 nameX;

    if (sFieldRegionMapHandler->monIconSpriteId != SPRITE_NONE)
    {
        FreeAndDestroyMonIconSprite(&gSprites[sFieldRegionMapHandler->monIconSpriteId]);
        sFieldRegionMapHandler->monIconSpriteId = SPRITE_NONE;
    }

    DrawStdFrameWithCustomTileAndPalette(WIN_ENCOUNTER, FALSE, PANEL_WINDOW_FRAME_TILE, 0xd);

    if (sFieldRegionMapHandler->regionMap.mapSecType != MAPSECTYPE_NONE)
        PrintCardText(name, 0);

    if (sFieldRegionMapHandler->encounterCount != 0)
        encounter = &sFieldRegionMapHandler->encounters[sFieldRegionMapHandler->encounterIndex];

    if (encounter == NULL)
    {
        PrintCardText(sText_NoEncounter, 12);
    }
    else
    {
        switch (encounter->marker)
        {
        case NUZLOCKE_MARKER_SHINY:
            marker = sText_Shiny;
            break;
        case NUZLOCKE_MARKER_DIVERGENT:
            marker = sText_Divergent;
            break;
        case NUZLOCKE_MARKER_STATIC:
            marker = sText_Static;
            break;
        }

        dst = StringCopy(text, GetSpeciesName(encounter->species));
        if (marker != NULL)
        {
            *dst++ = CHAR_SPACE;
            StringCopy(dst, marker);
        }
        PrintCardText(text, 12);

        spriteId = CreateMonIcon(encounter->species, SpriteCB_MonIcon,
            PANEL_CARD_ICON_X, PANEL_CARD_ICON_Y, 1, encounter->personality);
        if (spriteId != MAX_SPRITES)
        {
            // The card is BG0 at priority 0, so the icon has to match it or the
            // fill would be drawn over the sprite.
            gSprites[spriteId].oam.priority = 0;
            sFieldRegionMapHandler->monIconSpriteId = spriteId;
        }
    }

    // The counter takes the free end of the name's row and is left off rather
    // than printed over the name when a long section name claims the whole row.
    if (sFieldRegionMapHandler->encounterCount > 1)
    {
        dst = StringCopy(sFieldRegionMapHandler->countText, sText_LeftArrow);
        *dst++ = CHAR_SPACE;
        dst = ConvertIntToDecimalStringN(dst, sFieldRegionMapHandler->encounterIndex + 1,
            STR_CONV_MODE_LEFT_ALIGN, 2);
        dst = StringCopy(dst, sText_Slash);
        dst = ConvertIntToDecimalStringN(dst, sFieldRegionMapHandler->encounterCount,
            STR_CONV_MODE_LEFT_ALIGN, 2);
        *dst++ = CHAR_SPACE;
        StringCopy(dst, sText_RightArrow);

        nameX = GetStringRightAlignXOffset(FONT_SMALL, name,
            GetWindowAttribute(WIN_ENCOUNTER, WINDOW_WIDTH) * 8 - 2);
        if (nameX > PANEL_CARD_TEXT_X + (s32)GetStringWidth(FONT_SMALL, sFieldRegionMapHandler->countText, 0) + 4)
            AddTextPrinterParameterized(WIN_ENCOUNTER, FONT_SMALL, sFieldRegionMapHandler->countText,
                PANEL_CARD_TEXT_X, 0, 0, NULL);
    }

    // The frame fills the window for us, but nothing copies that fill to VRAM
    // unless a string is printed over it.
    CopyWindowToVram(WIN_ENCOUNTER, COPYWIN_GFX);
    ScheduleBgCopyTilemapToVram(0);
}

// START's framed box in the top-right corner: the mode word the marker layer is
// showing between two arrows, then the key itself, on one row so it fits the
// two-row box the wall map uses for its area name.  The arrows are the font's
// dark arrow glyphs, so they read as the direction the key flips.
static const u8 *GetHighlightModeText(void)
{
    switch (sFieldRegionMapHandler->highlightMode)
    {
    case HIGHLIGHT_OPEN:
        return sText_HighlightOpen;
    case HIGHLIGHT_TAKEN:
        return sText_HighlightTaken;
    default:
        return sText_HighlightNone;
    }
}

static void DrawStartHintWindow(void)
{
    u8 text[12];
    u8 *dst;
    u32 width = GetWindowAttribute(WIN_START_HINT, WINDOW_WIDTH) * 8;
    u32 prefixWidth;
    u32 x;

    FillWindowPixelBuffer(WIN_START_HINT, PIXEL_FILL(1));

    dst = StringCopy(text, sText_LeftArrow);
    dst = StringCopy(dst, GetHighlightModeText());
    StringCopy(dst, sText_RightArrow);
    prefixWidth = GetStringWidth(FONT_SMALL, text, 0);

    // The keypad START glyph is 24 px wide; GetStringWidth has no keypad glyph
    // to measure, so its width and the small font's 3 px space are applied by
    // hand here.
    x = (width - (prefixWidth + 3 + 24)) / 2;
    AddTextPrinterParameterized(WIN_START_HINT, FONT_SMALL, text, x, 2, 0, NULL);
    AddTextPrinterParameterized(WIN_START_HINT, FONT_SMALL, sText_StartButton,
        x + prefixWidth + 3, 2, 0, NULL);
    ScheduleBgCopyTilemapToVram(0);
}

// START cycles the highlight between every area still open, every one already
// claimed, and nothing.  Only route-type sections count: towns and the Battle
// Frontier have no encounter slot to spend.
static bool32 IsHighlightTarget(u16 mapSec)
{
    bool32 used;

    if (mapSec >= MAPSEC_NONE
     || GetRegionForSectionId(mapSec) != REGION_HOENN
     || GetMapsecType(mapSec) != MAPSECTYPE_ROUTE)
        return FALSE;

    used = NuzlockeAreaIsUsed((u8)mapSec);
    if (sFieldRegionMapHandler->highlightMode == HIGHLIGHT_TAKEN)
        return used;
    return !used;
}

// One marker per section, on the middle of the section's own region-map entry,
// which is where the dex puts its markers.  Areas the map has no cell for are
// covered too, so a catch in Rusturf Tunnel shows up on the mountain it runs
// under.
static void AddHighlightMarker(u16 mapSec)
{
    const struct RegionMapLocation *entry = &gRegionMapEntries[mapSec];
    s16 x, y;
    u32 spriteId;
    u8 i;

    if (entry->width == 0 || entry->height == 0)
        return;
    if (entry->x >= PANEL_MAP_COLUMNS || entry->y >= PANEL_MAP_ROWS)
        return;

    x = PANEL_CELL_SIZE * (entry->x + PANEL_MAP_X_MIN) + PANEL_CELL_CENTER
      + PANEL_CELL_CENTER * (entry->width - 1);
    y = PANEL_CELL_SIZE * (entry->y + PANEL_MAP_Y_MIN) + PANEL_CELL_CENTER
      + PANEL_CELL_CENTER * (entry->height - 1);

    for (i = 0; i < sFieldRegionMapHandler->highlightCount; i++)
    {
        if (sFieldRegionMapHandler->highlightedSecs[i] == mapSec)
            return;
    }
    if (sFieldRegionMapHandler->highlightCount >= HIGHLIGHT_MARKER_MAX)
        return;

    spriteId = CreateSprite(&sAreaMarkerTemplate, x, y, 0);
    if (spriteId == MAX_SPRITES)
        return;

    sFieldRegionMapHandler->highlightedSecs[sFieldRegionMapHandler->highlightCount] = mapSec;
    sFieldRegionMapHandler->highlightSpriteIds[sFieldRegionMapHandler->highlightCount] = (u8)spriteId;
    sFieldRegionMapHandler->highlightCount++;
}

// The dex's marker flash: 12 frames drawn, 12 frames hidden.
static void SpriteCB_HighlightMarker(struct Sprite *sprite)
{
    if (++sprite->data[0] > 12)
    {
        sprite->data[0] = 0;
        sprite->invisible = !sprite->invisible;
    }
}

// One landmark per hosted location, so a second area is visible on the map
// before START's highlight layer says anything about it.  Drawn as BG0 tile
// entries: cells shared by several sections (Fiery Path, Jagged Pass) and map
// helpers that repeat a name (FIERY_PATH2) collapse to one landmark.
static void DrawHostedIcons(void)
{
    const u8 *names[HOSTED_ICON_MAX];
    u16 cells[HOSTED_ICON_MAX];
    u8 count = 0;
    u16 sec;

    for (sec = 0; sec < MAPSEC_NONE && count < HOSTED_ICON_MAX; sec++)
    {
        const struct RegionMapLocation *entry = &gRegionMapEntries[sec];
        u16 col, row, cell;
        u8 i;

        if (!IsHostedSection(sec))
            continue;

        col = entry->x + PANEL_MAP_X_MIN;
        row = entry->y + PANEL_MAP_Y_MIN;
        cell = row * 32 + col;

        for (i = 0; i < count; i++)
        {
            if (cells[i] == cell || StringCompare(names[i], entry->name) == 0)
                break;
        }
        if (i < count)
            continue;

        names[count] = entry->name;
        cells[count] = cell;
        count++;
        FillBgTilemapBufferRect(0, HOSTED_ICON_TILE, col, row, 1, 1, HOSTED_ICON_PAL);
    }

    ScheduleBgCopyTilemapToVram(0);
}

static void DestroyHighlightMarkers(void)
{
    u8 i;

    for (i = 0; i < sFieldRegionMapHandler->highlightCount; i++)
        DestroySprite(&gSprites[sFieldRegionMapHandler->highlightSpriteIds[i]]);
    sFieldRegionMapHandler->highlightCount = 0;
}

static void RebuildHighlightMarkers(void)
{
    u16 col, row, mapSec;

    DestroyHighlightMarkers();
    if (sFieldRegionMapHandler->highlightMode == HIGHLIGHT_NONE)
        return;

    if (sFieldRegionMapHandler->highlightMode == HIGHLIGHT_TAKEN)
    {
        // A claim can be anywhere, caves and the sea floor included, so every
        // section is a candidate and the entry table decides where it shows.
        for (mapSec = 0; mapSec < MAPSEC_NONE; mapSec++)
        {
            if (IsHighlightTarget(mapSec))
                AddHighlightMarker(mapSec);
        }
        return;
    }

    // An open area is one the map itself draws a cell for.
    for (row = 0; row < PANEL_MAP_ROWS; row++)
    {
        for (col = 0; col < PANEL_MAP_COLUMNS; col++)
        {
            mapSec = GetRegionMapSecIdAt(col + PANEL_MAP_X_MIN, row + PANEL_MAP_Y_MIN);
            if (IsHighlightTarget(mapSec))
                AddHighlightMarker(mapSec);
        }
    }
}

// The field keeps its standard window frame at this tile, and reloads it on
// demand, so an overlay drawn over the live field can share the slot.
#define OVERLAY_FRAME_TILE        STD_WINDOW_BASE_TILE_NUM
#define OVERLAY_FRAME_PAL         STD_WINDOW_PALETTE_NUM

// The plaque's panel: every active clause fits one screen, so the display is
// not a message box the player has to page through.
static void DrawRulesPanel(u8 windowId)
{
    const u8 *names[NUZLOCKE_CLAUSE_MAX];
    u8 count = NuzlockeGetActiveClauseNames(names);
    u8 i;
    u32 width = GetWindowAttribute(windowId, WINDOW_WIDTH) * 8;
    u32 height = GetWindowAttribute(windowId, WINDOW_HEIGHT) * 8;

    DrawStdFrameWithCustomTileAndPalette(windowId, FALSE, OVERLAY_FRAME_TILE, OVERLAY_FRAME_PAL);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, sText_RulesTitle,
        GetStringCenterAlignXOffset(FONT_NORMAL, sText_RulesTitle, width), 1, 0, NULL);

    if (count == 0)
    {
        AddTextPrinterParameterized(windowId, FONT_SMALL, sText_NoClauses, 8, 24, 0, NULL);
    }
    else
    {
        for (i = 0; i < count; i++)
            AddTextPrinterParameterized(windowId, FONT_SMALL, names[i], 8, 20 + i * 12, 0, NULL);
    }

    AddTextPrinterParameterized(windowId, FONT_SMALL, sText_ClosePanel, 8, height - 14, 0, NULL);
    ScheduleBgCopyTilemapToVram(0);
}

// ── Overlays drawn on the field ───────────────────────────────────────────────
// The rules plaque and the memorial are read standing in the base, so they do
// not swap the map out: the field keeps rendering behind one framed window.  The
// field's BG0 tilemap buffer is reused through AddWindow, and only the cells this
// window owns are cleared on the way out.

// BG0's char base on the field is 2 (0x8000) and BG2/BG1/BG3/BG0 own the screen
// blocks at 0xE000-0xFFFF, so a window's tiles must stay inside 0x8000-0xDFFF:
// 768 tiles.  The memorial's 26x14 window is 364 of them, and the old 0x248
// start put its tiles from 0xC900 to 0xF680, straight through the three map
// layers' tilemaps - the garbled room behind the panel.  0x60 keeps both panels
// below 0xE000 and clear of the standard frame's 0x214/0x215; it does overlap the
// name box and the dialogue box, which are never open while a panel is up.
#define PANEL_OVERLAY_BASE_BLOCK  0x60
#define PANEL_RULES_LEFT          5
#define PANEL_RULES_TOP           2
#define PANEL_RULES_WIDTH         20
#define PANEL_RULES_HEIGHT        14
#define PANEL_MEMORIAL_LEFT       2
#define PANEL_MEMORIAL_TOP        2
#define PANEL_MEMORIAL_WIDTH      26
#define PANEL_MEMORIAL_HEIGHT     14
#define MEMORIAL_ENTRIES_PER_PAGE 3
#define MEMORIAL_FIRST_ROW_Y      14
#define MEMORIAL_ROW_STEP         30
#define MEMORIAL_ICON_INSET       20

static const u8 sText_MemorialHeader[] = _("IN MEMORY OF THE FALLEN");
static const u8 sText_MemorialEmpty[]  = _("Nobody has fallen yet.");
static const u8 sText_MemorialLevel[]  = _("  Lv");
static const u8 sText_MemorialClose[]  = _("B: CLOSE");
static const u8 sText_MemorialNext[]   = _("A: NEXT   B: CLOSE");

static EWRAM_DATA struct {
    MainCallback callback;
    u8 mode;
    u8 closing;
    u8 windowId;
    u8 page;
    u8 pageCount;
    u8 entryCount;
    u8 iconSpriteIds[MEMORIAL_ENTRIES_PER_PAGE];
    u16 totalEntries;
    struct NuzlockeMemorialEntry entries[NUZLOCKE_MEMORIAL_MAX];
} *sFieldOverlayPanel = NULL;

static void DestroyMemorialIcons(void)
{
    u8 i;

    for (i = 0; i < MEMORIAL_ENTRIES_PER_PAGE; i++)
    {
        if (sFieldOverlayPanel->iconSpriteIds[i] != SPRITE_NONE)
        {
            // The wrapper keeps DestroySprite from treating the ROM icon image
            // as VRAM; the encounter card's icon is freed the same way.
            FreeAndDestroyMonIconSprite(&gSprites[sFieldOverlayPanel->iconSpriteIds[i]]);
            sFieldOverlayPanel->iconSpriteIds[i] = SPRITE_NONE;
        }
    }
}

// Three entries a page: the 32 px icons set the row height, and the centred
// name + level never reaches the icon on either side.  The icons alternate
// sides so the list does not read as a column of text with pictures bolted on.
static void DrawOverlayMemorial(u8 windowId)
{
    u8 text[64];
    u8 *dst;
    u8 slot;
    u16 first = sFieldOverlayPanel->page * MEMORIAL_ENTRIES_PER_PAGE;
    u32 width = GetWindowAttribute(windowId, WINDOW_WIDTH) * 8;
    u32 left = GetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT) * 8;
    u32 top = GetWindowAttribute(windowId, WINDOW_TILEMAP_TOP) * 8;

    DestroyMemorialIcons();
    DrawStdFrameWithCustomTileAndPalette(windowId, FALSE, OVERLAY_FRAME_TILE, OVERLAY_FRAME_PAL);
    AddTextPrinterParameterized(windowId, FONT_SMALL, sText_MemorialHeader,
        GetStringCenterAlignXOffset(FONT_SMALL, sText_MemorialHeader, width), 2, 0, NULL);

    if (sFieldOverlayPanel->entryCount == 0)
    {
        AddTextPrinterParameterized(windowId, FONT_SMALL, sText_MemorialEmpty,
            GetStringCenterAlignXOffset(FONT_SMALL, sText_MemorialEmpty, width), 40, 0, NULL);
    }
    else
    {
        for (slot = 0; slot < MEMORIAL_ENTRIES_PER_PAGE; slot++)
        {
            u16 index = first + slot;
            struct NuzlockeMemorialEntry *entry;
            u16 y, iconX;
            u8 spriteId;

            if (index >= sFieldOverlayPanel->entryCount)
                break;

            entry = &sFieldOverlayPanel->entries[index];
            y = MEMORIAL_FIRST_ROW_Y + slot * MEMORIAL_ROW_STEP;

            dst = StringCopy(text, entry->nickname);
            dst = StringCopy(dst, sText_MemorialLevel);
            dst = ConvertIntToDecimalStringN(dst, entry->level, STR_CONV_MODE_LEFT_ALIGN, 3);
            AddTextPrinterParameterized(windowId, FONT_SMALL, text,
                GetStringCenterAlignXOffset(FONT_SMALL, text, width), y + 9, 0, NULL);

            iconX = left + ((index & 1) ? width - MEMORIAL_ICON_INSET : MEMORIAL_ICON_INSET);
            LoadMonIconPalettePersonality(entry->species, entry->personality);
            spriteId = CreateMonIcon(entry->species, SpriteCallbackDummy,
                iconX, top + y + 16, 1, entry->personality);
            if (spriteId != MAX_SPRITES)
            {
                // The overlay window is BG0 at priority 0, so the icon has to match.
                gSprites[spriteId].oam.priority = 0;
                sFieldOverlayPanel->iconSpriteIds[slot] = spriteId;
            }
        }
    }

    if (sFieldOverlayPanel->pageCount > 1)
    {
        dst = StringCopy(text, sText_MemorialNext);
        *dst++ = CHAR_SPACE;
        dst = ConvertIntToDecimalStringN(dst, sFieldOverlayPanel->page + 1,
            STR_CONV_MODE_LEFT_ALIGN, 2);
        dst = StringCopy(dst, sText_Slash);
        dst = ConvertIntToDecimalStringN(dst, sFieldOverlayPanel->pageCount,
            STR_CONV_MODE_LEFT_ALIGN, 2);
    }
    else
    {
        StringCopy(text, sText_MemorialClose);
    }
    AddTextPrinterParameterized(windowId, FONT_SMALL, text,
        GetStringCenterAlignXOffset(FONT_SMALL, text, width), 100, 0, NULL);
}

static void CloseFieldOverlay(void)
{
    MainCallback callback = sFieldOverlayPanel->callback;

    DestroyMemorialIcons();
    // The icons use the shared mon icon palette tags; release the slots so the
    // field's own sprite palettes are not crowded out after the stone closes.
    if (sFieldOverlayPanel->mode == OVERLAY_MEMORIAL)
        FreeMonIconPalettes();
    if (sFieldOverlayPanel->windowId != WINDOW_NONE)
    {
        // The frame is drawn one tile outside the window, so the ring has to be
        // cleared with the interior or it stays on the field behind the panel.
        ClearStdWindowAndFrameToTransparent(sFieldOverlayPanel->windowId, FALSE);
        RemoveWindow(sFieldOverlayPanel->windowId);
    }
    ScheduleBgCopyTilemapToVram(0);
    Free(sFieldOverlayPanel);
    sFieldOverlayPanel = NULL;
    SetMainCallback2(callback);
}

static void FieldOverlayUpdate(void)
{
    if (sFieldOverlayPanel->closing)
        return;

    if (JOY_NEW(B_BUTTON)
     || (sFieldOverlayPanel->mode == OVERLAY_RULES && JOY_NEW(A_BUTTON)))
    {
        PlaySE(SE_SELECT);
        // Returning to the field rebuilds its BGs and palettes with the display
        // off (ResetScreenForMapLoad), so fade out here or the room flickers
        // black between the panel and the restored field.
        sFieldOverlayPanel->closing = TRUE;
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        return;
    }

    if (sFieldOverlayPanel->mode == OVERLAY_MEMORIAL
     && sFieldOverlayPanel->pageCount > 1
     && JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        sFieldOverlayPanel->page = (sFieldOverlayPanel->page + 1) % sFieldOverlayPanel->pageCount;
        DrawOverlayMemorial(sFieldOverlayPanel->windowId);
        CopyWindowToVram(sFieldOverlayPanel->windowId, COPYWIN_FULL);
    }
}

static void VBCB_FieldOverlay(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_FieldOverlay(void)
{
    UpdatePaletteFade();
    FieldOverlayUpdate();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();

    if (sFieldOverlayPanel->closing && !gPaletteFade.active)
        CloseFieldOverlay();
}

static void CB2_InitFieldOverlay(void)
{
    struct WindowTemplate template = {0};

    template.bg = 0;
    template.tilemapLeft = (sFieldOverlayPanel->mode == OVERLAY_RULES) ? PANEL_RULES_LEFT : PANEL_MEMORIAL_LEFT;
    template.tilemapTop = (sFieldOverlayPanel->mode == OVERLAY_RULES) ? PANEL_RULES_TOP : PANEL_MEMORIAL_TOP;
    template.width = (sFieldOverlayPanel->mode == OVERLAY_RULES) ? PANEL_RULES_WIDTH : PANEL_MEMORIAL_WIDTH;
    template.height = (sFieldOverlayPanel->mode == OVERLAY_RULES) ? PANEL_RULES_HEIGHT : PANEL_MEMORIAL_HEIGHT;
    template.paletteNum = 15;
    template.baseBlock = PANEL_OVERLAY_BASE_BLOCK;

    SetVBlankCallback(NULL);
    LoadUserWindowBorderGfx(0, OVERLAY_FRAME_TILE, BG_PLTT_ID(OVERLAY_FRAME_PAL));
    // The field only loads the dialogue palette while a message box is open.
    LoadPalette(GetOverworldTextboxPalettePtr(), BG_PLTT_ID(15), PLTT_SIZE_4BPP);

    sFieldOverlayPanel->windowId = AddWindow(&template);
    if (sFieldOverlayPanel->windowId == WINDOW_NONE)
    {
        CloseFieldOverlay();
        return;
    }

    if (sFieldOverlayPanel->mode == OVERLAY_RULES)
        DrawRulesPanel(sFieldOverlayPanel->windowId);
    else
        DrawOverlayMemorial(sFieldOverlayPanel->windowId);
    CopyWindowToVram(sFieldOverlayPanel->windowId, COPYWIN_FULL);

    SetVBlankCallback(VBCB_FieldOverlay);
    SetMainCallback2(CB2_FieldOverlay);
}

static void FieldInitOverlayPanel(MainCallback callback, u8 mode)
{
    u8 i;

    SetVBlankCallback(NULL);
    sFieldOverlayPanel = AllocZeroed(sizeof(*sFieldOverlayPanel));
    sFieldOverlayPanel->callback = callback;
    sFieldOverlayPanel->mode = mode;
    sFieldOverlayPanel->windowId = WINDOW_NONE;
    sFieldOverlayPanel->pageCount = 1;
    for (i = 0; i < MEMORIAL_ENTRIES_PER_PAGE; i++)
        sFieldOverlayPanel->iconSpriteIds[i] = SPRITE_NONE;

    if (mode == OVERLAY_MEMORIAL)
    {
        sFieldOverlayPanel->totalEntries = NuzlockeGetMemorialEntries(
            sFieldOverlayPanel->entries, NUZLOCKE_MEMORIAL_MAX);
        sFieldOverlayPanel->entryCount = (sFieldOverlayPanel->totalEntries > NUZLOCKE_MEMORIAL_MAX)
                                       ? NUZLOCKE_MEMORIAL_MAX : sFieldOverlayPanel->totalEntries;
        sFieldOverlayPanel->pageCount = (sFieldOverlayPanel->entryCount
                                       + MEMORIAL_ENTRIES_PER_PAGE - 1) / MEMORIAL_ENTRIES_PER_PAGE;
        if (sFieldOverlayPanel->pageCount == 0)
            sFieldOverlayPanel->pageCount = 1;
    }

    SetMainCallback2(CB2_InitFieldOverlay);
}
