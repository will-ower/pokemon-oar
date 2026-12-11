/*
 * battle_status_screen.c
 *
 * L-button overlay during action selection: shows field hazards, side effects
 * with turn counts, and color-coded stat stage changes.
 *
 * Dismiss with A / B / L.
 */

#include "global.h"
#include "battle.h"
#include "battle_util.h"
#include "text.h"
#include "window.h"
#include "menu.h"
#include "battle_bg.h"
#include "palette.h"
#include "text_window.h"
#include "pokemon.h"
#include "string_util.h"
#include "gpu_regs.h"
#include "sprite.h"
#include "battle_interface.h"
#include "battle_status_screen.h"
#include "battle_hazard_indicators.h"
#include "bg.h"
#include "constants/battle.h"
#include "constants/pokemon.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "gba/io_reg.h"

// ── Window layout ─────────────────────────────────────────────────────────────
//
// Screen is 30 × 20 tiles (240 × 160 px) and the panel covers all of it: the
// window sits at (1,1) sized 28 × 18, and the standard 9-tile window frame is
// drawn one tile outside it, i.e. on tilemap rows 0/19 and columns 0/29.
//
//   open:   gBattle_BG0_Y = 0     → tilemap rows 0–19 visible
//   closed: gBattle_BG0_Y = 160   → tilemap rows 20–39 visible
//
// VRAM: the panel's 28×18 = 504 tiles start at tile 0x000 and therefore end at
//   0x1F7, inside char block 0 (0x0000–0x3FFF) — the block BG0's own windows
//   already live in. That is the whole point of the base tile: 0x200 onwards is
//   char block 1, which BG1 and BG2 read as their character base (0x4000) for the
//   battle scene's art, and writing there destroyed the background. No 504-tile
//   placement reaches block 1 without also covering that art, and the panel cannot
//   shrink without losing rows, so it owns block 0 while it is open and then
//   replays the engine's own load order to put the block back (see
//   CloseBattleStatusScreen). Nothing is snapshotted: a 16 KB copy does not fit in
//   the battle heap, which is a fixed 0x1C500 bytes and already full on turn one.
//
// Two columns: PARTY (player) on the left, OPPONENT (foe) on the right.
#define STATUS_WIN_LEFT        1
#define STATUS_WIN_TOP         1
#define STATUS_WIN_WIDTH       28
#define STATUS_WIN_HEIGHT      18
#define STATUS_TEXT_PALNUM     0xF   // 0-7 textbox colors (8-15 hazard hues)
#define STATUS_FRAME_PALNUM    0xE   // window frame colors, private to this panel
// The standard ring is a 9-tile graphic (0=TL, 1=TM, 2=TR, 3=LM, 5=RM, 6=BL,
// 7=BM, 8=BR; tile 4 is the unused centre), but char block 0 has only eight
// tiles left above the panel: 0x1F8–0x1FF. Loading the frame at 0x1E0 would put
// it inside the panel's own range (0x000–0x1F7), where those nine tiles are the
// interior row 17 / columns 4–12, so a strip of frame art drew inside the panel.
// A consecutive base of 0x1F8 cannot be used either, because its bottom-right
// corner lands on 0x200 — the first tile of char block 1, the battle scene's art.
// The two halves are therefore loaded around the unused tile 4 and the ring is
// laid out by hand from these eight tiles.
#define STATUS_FRAME_TILE_NUM    0x1F8   // frame tiles 0-3: TL, TM, TR, LM
#define STATUS_FRAME_TILE_SPLIT  0x1FC   // frame tiles 5-8: RM, BL, BM, BR
#define STATUS_FRAME_TILE_TL     (STATUS_FRAME_TILE_NUM + 0)
#define STATUS_FRAME_TILE_TM     (STATUS_FRAME_TILE_NUM + 1)
#define STATUS_FRAME_TILE_TR     (STATUS_FRAME_TILE_NUM + 2)
#define STATUS_FRAME_TILE_LM     (STATUS_FRAME_TILE_NUM + 3)
#define STATUS_FRAME_TILE_RM     (STATUS_FRAME_TILE_SPLIT + 0)
#define STATUS_FRAME_TILE_BL     (STATUS_FRAME_TILE_SPLIT + 1)
#define STATUS_FRAME_TILE_BM     (STATUS_FRAME_TILE_SPLIT + 2)
#define STATUS_FRAME_TILE_BR     (STATUS_FRAME_TILE_SPLIT + 3)
#define STATUS_WIN_BASEBLOCK   0x000

#define STATUS_WIN_PIXEL_W    (STATUS_WIN_WIDTH * 8)
#define STATUS_WIN_PIXEL_H    (STATUS_WIN_HEIGHT * 8)
// One past the last tile the panel overwrites. Used on close to find the BG0
// windows whose tile data the panel took, without touching the ones it did not.
#define STATUS_CHAR_END_TILE  (STATUS_WIN_BASEBLOCK + STATUS_WIN_WIDTH * STATUS_WIN_HEIGHT)

// LoadBattleMenuWindowGfx owns these two BG palettes; the close path re-syncs
// them into the faded buffer because LoadPalette only writes the unfaded one.
#define STATUS_MENU_BORDER_PALNUM 0x1
#define STATUS_MENU_TEXT_PALNUM   0x5

// Case ids for LoadChosenBattleElement (src/battle_bg.c): 0 reloads the textbox
// tileset into char block 0, 6 reloads the window border tiles and their palettes.
#define BATTLE_ELEMENT_TEXTBOX_TILES 0
#define BATTLE_ELEMENT_WINDOW_GFX    6

// Tilemap rows the panel touches: the window plus one frame row above and below.
#define STATUS_MAP_FIRST_ROW  (STATUS_WIN_TOP - 1)
#define STATUS_MAP_ROWS       (STATUS_WIN_HEIGHT + 2)
// BG0 map base (gBattleBgTemplates[0].mapBaseIndex). Byte pointer so the row
// offsets below are plain char arithmetic.
#define STATUS_BG0_MAP_ADDR   ((u8 *)BG_VRAM + 24u * BG_SCREEN_SIZE)

#define COL_LEFT_PX    8          // 8px inset from left border tile
#define COL_RIGHT_PX   120        // right column: ~middle of 224px content
#define LINE_H         12         // px per line (FONT_SMALL)

// ── Per-hazard palette color indices (8-15, loaded after standard text colors 0-7) ──
//
// Each hazard/screen gets its own color matched to the hazard icon sprite palette
// from gen_hazard_v4.py so text and icons share a visual language.
//
#define STATUS_CLR_SPIKE     8   // gray   – Spikes / Sticky Web
#define STATUS_CLR_TOXIC     9   // purple – Toxic Spikes
#define STATUS_CLR_ROCK      10  // brown  – Stealth Rock
#define STATUS_CLR_STEEL     11  // silver – Steel Surge
#define STATUS_CLR_REFLECT   12  // blue   – Reflect
#define STATUS_CLR_SCREEN    13  // yellow – Light Screen
#define STATUS_CLR_VEIL      14  // pink   – Aurora Veil
#define STATUS_CLR_TAILWIND  15  // cyan   – Tailwind

// Custom colors for palette slot STATUS_TEXT_PALNUM indices 8-15.
// Values are GBA RGB15: RGB(r5, g5, b5) where each component is 0-31.
// Source values are the 8-bit PALETTE entries from gen_hazard_v4.py / 8.
static const u16 sStatusScreenCustomPalette[8] = {
    RGB(12, 12, 12),  //  8  gray   – Spikes / Sticky Web  (darker, more contrast)
    RGB(22,  2, 28),  //  9  purple – Toxic Spikes          (deep purple)
    RGB(22,  8,  2),  // 10  brown  – Stealth Rock           (warm brown)
    RGB(20, 20, 24),  // 11  silver – Steel Surge            (cool silver-blue)
    RGB( 2,  8, 31),  // 12  blue   – Reflect                (vivid blue)
    RGB(31, 26,  0),  // 13  yellow – Light Screen           (bright gold)
    RGB(31,  2, 22),  // 14  pink   – Aurora Veil            (hot pink)
    RGB( 0, 26, 31),  // 15  cyan   – Tailwind               (vivid cyan)
};

EWRAM_DATA static u8 sStatusWinId;
// Open state is kept separately: 0 is a valid window id, so the id cannot double
// as "closed". Using 0 as the sentinel meant the panel would reopen on every
// press and never close if it ever landed in window slot 0.
EWRAM_DATA static bool8 sStatusWinOpen;
// BG0 tilemap rows covered by the panel and its frame (rows 0–19 of 32 tiles).
EWRAM_DATA static u16 sSavedBg0TilemapRows[STATUS_MAP_ROWS * 32];
// Palette slots STATUS_FRAME_PALNUM and STATUS_TEXT_PALNUM as they were before
// the panel replaced them, kept per buffer so a fade in progress is not disturbed:
// [0]/[1] unfaded, [2]/[3] faded.
EWRAM_DATA static u16 sSavedPaletteSlots[4][16];

// ── Inline string constants ───────────────────────────────────────────────────

static const u8 sText_FoeSide[]       = _("OPPONENT");
static const u8 sText_YourSide[]      = _("PARTY");
static const u8 sText_Field[]         = _("FIELD");
static const u8 sText_StealthRock[]   = _("Stealth Rock");
static const u8 sText_StickyWeb[]     = _("Sticky Web");
static const u8 sText_SteelSurge[]    = _("Steel Surge");
static const u8 sText_NoHazards[]     = _("No hazards");
static const u8 sText_NoChanges[]     = _("No changes");
static const u8 sText_Clear[]         = _("Clear");
static const u8 sText_Rain[]          = _("Rain");
static const u8 sText_Sun[]           = _("Sun");
static const u8 sText_Sandstorm[]     = _("Sandstorm");
static const u8 sText_SnowHail[]      = _("Snow/Hail");
static const u8 sText_Fog[]           = _("Fog");
static const u8 sText_SpikesX[]       = _("Spikes x");
static const u8 sText_TSpikesX[]      = _("T.Spikes x");
static const u8 sText_Reflect[]       = _("Reflect ");
static const u8 sText_LtScreen[]      = _("Lt.Screen ");
static const u8 sText_AuroraVeil[]    = _("AuroraVeil ");
static const u8 sText_Tailwind[]      = _("Tailwind ");
static const u8 sText_Safeguard[]     = _("Safeguard ");
static const u8 sText_Mist[]          = _("Mist ");
static const u8 sText_TrickRoom[]     = _("Trick Room ");
static const u8 sText_WonderRoom[]    = _("Wonder Room ");
static const u8 sText_MagicRoom[]     = _("Magic Room ");
static const u8 sText_Gravity[]       = _("Gravity ");
static const u8 sText_GrassyTerr[]   = _("Grassy Trn ");
static const u8 sText_MistyTerr[]    = _("Misty Trn ");
static const u8 sText_ElecTerr[]     = _("Elec Trn ");
static const u8 sText_PsychicTerr[]  = _("Psych Trn ");

// Stat abbreviations (ATK DEF SPD SPA SPD ACC EVA)
static const u8 sText_Atk[]  = _("Atk");
static const u8 sText_Def[]  = _("Def");
static const u8 sText_Spd[]  = _("Spd");
static const u8 sText_SpA[]  = _("SpA");
static const u8 sText_SpD[]  = _("SpD");
static const u8 sText_Acc[]  = _("Acc");
static const u8 sText_Eva[]  = _("Eva");

static const u8 *const sStatNames[] = {
    sText_Atk,
    sText_Def,
    sText_Spd,
    sText_SpA,
    sText_SpD,
    sText_Acc,
    sText_Eva,
};

// ── String helpers ────────────────────────────────────────────────────────────

// Write decimal number (0–99) into buf, return ptr past last digit.
static u8 *WriteDec(u8 *buf, u32 n)
{
    if (n >= 10)
        *buf++ = CHAR_0 + (n / 10);
    *buf++ = CHAR_0 + (n % 10);
    return buf;
}

// ── Text printing helpers ─────────────────────────────────────────────────────

static void PrintColored(u8 winId, const u8 *str, u16 x, u16 y,
                         u8 fgColor, u8 bgColor, u8 shadowColor)
{
    u8 colors[3] = {bgColor, fgColor, shadowColor};

    // The panel is 144px tall and a loaded field (hazards + screens + rooms +
    // four battlers) can want more rows than that. Clip here, at the single point
    // every print goes through, so no section can draw past the bottom frame or
    // run a pixel counter past 255 and reprint over the header.
    if (y + LINE_H > STATUS_WIN_PIXEL_H - 4)
        return;

    // TEXT_SKIP_DRAW: render immediately to pixel buffer, skip per-call COPYWIN_GFX.
    // With speed=0, each of our ~20 print calls would queue a 16KB GFX DMA, pushing
    // the tilemap DMA ~10 VBlanks away (40KB budget). With TEXT_SKIP_DRAW, all text
    // renders instantly in RAM; the single CopyWindowToVram(COPYWIN_FULL) below then
    // queues one GFX DMA + one tilemap DMA, both landing in the same VBlank.
    AddTextPrinterParameterized3(winId, FONT_SMALL, x, y, colors, TEXT_SKIP_DRAW, str);
}

static void PrintLabel(u8 winId, const u8 *str, u16 x, u16 y)
{
    // Light gray text on white background — secondary info
    PrintColored(winId, str, x, y,
                 TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_TRANSPARENT, TEXT_COLOR_TRANSPARENT);
}

static void PrintHeader(u8 winId, const u8 *str, u16 x, u16 y)
{
    // Dark/black text on white background — section headers stand out
    PrintColored(winId, str, x, y,
                 TEXT_COLOR_DARK_GRAY, TEXT_COLOR_TRANSPARENT, TEXT_COLOR_TRANSPARENT);
}

static void PrintGood(u8 winId, const u8 *str, u16 x, u16 y)
{
    PrintColored(winId, str, x, y,
                 TEXT_COLOR_GREEN, TEXT_COLOR_TRANSPARENT, TEXT_COLOR_TRANSPARENT);
}

static void PrintBad(u8 winId, const u8 *str, u16 x, u16 y)
{
    PrintColored(winId, str, x, y,
                 TEXT_COLOR_RED, TEXT_COLOR_TRANSPARENT, TEXT_COLOR_TRANSPARENT);
}

// Print a hazard or screen effect in its type-specific color.
// colorIdx is a STATUS_CLR_* constant (palette indices 8-15).
// Shadow is transparent so the saturated colors read cleanly against white.
static void PrintHazard(u8 winId, const u8 *str, u16 x, u16 y, u8 colorIdx)
{
    PrintColored(winId, str, x, y,
                 colorIdx, TEXT_COLOR_TRANSPARENT, TEXT_COLOR_TRANSPARENT);
}

// ── Side hazard/effect rendering ──────────────────────────────────────────────

// Returns pixel y after last item rendered.
static u16 DrawSideInfo(u8 winId, enum BattleSide side, u16 col, u16 startY)
{
    u16 y = startY;
    u8 buf[24];
    u8 *p;
    bool32 anyHazard = FALSE;

    // ── Hazards (each in its type-specific color) ──
    if (IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
    {
        PrintHazard(winId, sText_StealthRock, col, y, STATUS_CLR_ROCK);
        y += LINE_H;
        anyHazard = TRUE;
    }

    if (IsHazardOnSide(side, HAZARDS_SPIKES))
    {
        u8 layers = gSideTimers[side].spikesAmount;
        p = StringCopy(buf, sText_SpikesX);
        *p++ = CHAR_0 + layers;
        *p = EOS;
        PrintHazard(winId, buf, col, y, STATUS_CLR_SPIKE);
        y += LINE_H;
        anyHazard = TRUE;
    }

    if (IsHazardOnSide(side, HAZARDS_TOXIC_SPIKES))
    {
        u8 layers = gSideTimers[side].toxicSpikesAmount;
        p = StringCopy(buf, sText_TSpikesX);
        *p++ = CHAR_0 + layers;
        *p = EOS;
        PrintHazard(winId, buf, col, y, STATUS_CLR_TOXIC);
        y += LINE_H;
        anyHazard = TRUE;
    }

    if (IsHazardOnSide(side, HAZARDS_STICKY_WEB))
    {
        // Sticky Web shares the spike-gray since web-tan ≈ spike-gray on GBA hardware.
        PrintHazard(winId, sText_StickyWeb, col, y, STATUS_CLR_SPIKE);
        y += LINE_H;
        anyHazard = TRUE;
    }

    if (IsHazardOnSide(side, HAZARDS_STEELSURGE))
    {
        PrintHazard(winId, sText_SteelSurge, col, y, STATUS_CLR_STEEL);
        y += LINE_H;
        anyHazard = TRUE;
    }

    if (!anyHazard)
    {
        PrintLabel(winId, sText_NoHazards, col, y);
        y += LINE_H;
    }

    // ── Side effects (each in its type-specific color) ──
    u32 status = gSideStatuses[side];

    if (status & SIDE_STATUS_REFLECT)
    {
        p = StringCopy(buf, sText_Reflect);
        p = WriteDec(p, gSideTimers[side].reflectTimer);
        *p = EOS;
        PrintHazard(winId, buf, col, y, STATUS_CLR_REFLECT);
        y += LINE_H;
    }

    if (status & SIDE_STATUS_LIGHTSCREEN)
    {
        p = StringCopy(buf, sText_LtScreen);
        p = WriteDec(p, gSideTimers[side].lightscreenTimer);
        *p = EOS;
        PrintHazard(winId, buf, col, y, STATUS_CLR_SCREEN);
        y += LINE_H;
    }

    if (status & SIDE_STATUS_AURORA_VEIL)
    {
        p = StringCopy(buf, sText_AuroraVeil);
        p = WriteDec(p, gSideTimers[side].auroraVeilTimer);
        *p = EOS;
        PrintHazard(winId, buf, col, y, STATUS_CLR_VEIL);
        y += LINE_H;
    }

    if (status & SIDE_STATUS_TAILWIND)
    {
        p = StringCopy(buf, sText_Tailwind);
        p = WriteDec(p, gSideTimers[side].tailwindTimer);
        *p = EOS;
        PrintHazard(winId, buf, col, y, STATUS_CLR_TAILWIND);
        y += LINE_H;
    }

    if (status & SIDE_STATUS_SAFEGUARD)
    {
        p = StringCopy(buf, sText_Safeguard);
        p = WriteDec(p, gSideTimers[side].safeguardTimer);
        *p = EOS;
        PrintGood(winId, buf, col, y);  // generic green – no dedicated sprite color
        y += LINE_H;
    }

    if (status & SIDE_STATUS_MIST)
    {
        p = StringCopy(buf, sText_Mist);
        p = WriteDec(p, gSideTimers[side].mistTimer);
        *p = EOS;
        PrintGood(winId, buf, col, y);  // generic green – no dedicated sprite color
        y += LINE_H;
    }

    return y;
}

// ── Stat stages ───────────────────────────────────────────────────────────────

static void DrawBattlerStats(u8 winId, u32 battler, u16 col, u16 *pY)
{
    u8 buf[20];
    u8 *p;
    bool32 anyChange = FALSE;
    u32 stat;

    for (stat = STAT_ATK; stat <= STAT_EVASION; stat++)
    {
        s8 stage = (s8)gBattleMons[battler].statStages[stat] - DEFAULT_STAT_STAGE;
        u8 i;
        if (stage == 0)
            continue;

        p = StringCopy(buf, sStatNames[stat - STAT_ATK]);
        *p++ = CHAR_SPACE;

        if (stage > 0)
        {
            for (i = 0; i < (u8)stage && i < 6; i++)
                *p++ = CHAR_UP_ARROW;
        }
        else
        {
            u8 mag = (u8)(-stage);
            for (i = 0; i < mag && i < 6; i++)
                *p++ = CHAR_DOWN_ARROW;
        }
        *p = EOS;

        if (stage > 0)
            PrintGood(winId, buf, col, *pY);
        else
            PrintBad(winId, buf, col, *pY);

        *pY += LINE_H;
        anyChange = TRUE;
    }

    if (!anyChange)
    {
        PrintLabel(winId, sText_NoChanges, col, *pY);
        *pY += LINE_H;
    }
}

// ── Main open / close ─────────────────────────────────────────────────────────

// The healthbox halves and HP bars are OBJ sprites, and the GBA draws OBJ over
// every BG layer, so leaving them up puts stray boxes on top of the panel no
// matter what priority BG0 uses. SetHealthboxSpriteInvisible also hides the
// type/status indicator sprites that hang off the same box.
static void SetHealthboxesInvisible(bool8 invisible)
{
    u32 i;

    for (i = 0; i < gBattlersCount; i++)
    {
        u8 healthbox = gHealthboxSpriteIds[i];

        if (healthbox >= MAX_SPRITES || !gSprites[healthbox].inUse)
            continue;

        if (invisible)
            SetHealthboxSpriteInvisible(healthbox);
        else
            SetHealthboxSpriteVisible(healthbox);
    }
}

void OpenBattleStatusScreen(u32 battler)
{
    static const struct WindowTemplate sTemplate = {
        .bg           = 0,
        .tilemapLeft  = STATUS_WIN_LEFT,
        .tilemapTop   = STATUS_WIN_TOP,
        .width        = STATUS_WIN_WIDTH,
        .height       = STATUS_WIN_HEIGHT,
        .paletteNum   = STATUS_TEXT_PALNUM,
        .baseBlock    = STATUS_WIN_BASEBLOCK,
    };

    u16 y;
    u16 yLeft, yRight;
    u8 buf[24];
    u8 *p;
    u32 b;

    if (sStatusWinOpen)
        return;  // already open

    // AddWindow returns WINDOW_NONE when all slots are taken or the tilemap
    // buffer cannot be allocated; every call after this indexes gWindows[id], so
    // an unchecked failure would corrupt memory rather than just fail to draw.
    // Nothing has been written to VRAM yet, so bailing out here leaves the field
    // exactly as it was.
    sStatusWinId = AddWindow(&sTemplate);
    if (sStatusWinId == WINDOW_NONE)
        return;

    // Save BG0 tilemap rows 0–19 (panel plus frame) BEFORE anything modifies VRAM.
    // This MUST come first: the CpuFill16 below zeroes these exact rows, so saving
    // after it would always capture zeros. We read from VRAM directly (not
    // gWindowBgTilemapBuffers[0]) because battle init writes platform tile entries
    // for BG0 rows 1–14 directly to VRAM, bypassing the CPU-side buffer.
    CpuCopy16((const void *)(STATUS_BG0_MAP_ADDR + STATUS_MAP_FIRST_ROW * 32u * 2u),
              sSavedBg0TilemapRows,
              STATUS_MAP_ROWS * 32u * sizeof(u16));

    // Save both palette slots we are about to replace.
    CpuCopy16(gPlttBufferUnfaded + BG_PLTT_ID(STATUS_FRAME_PALNUM),
              sSavedPaletteSlots[0], PLTT_SIZE_4BPP);
    CpuCopy16(gPlttBufferUnfaded + BG_PLTT_ID(STATUS_TEXT_PALNUM),
              sSavedPaletteSlots[1], PLTT_SIZE_4BPP);
    CpuCopy16(gPlttBufferFaded + BG_PLTT_ID(STATUS_FRAME_PALNUM),
              sSavedPaletteSlots[2], PLTT_SIZE_4BPP);
    CpuCopy16(gPlttBufferFaded + BG_PLTT_ID(STATUS_TEXT_PALNUM),
              sSavedPaletteSlots[3], PLTT_SIZE_4BPP);

    // Instantly hide the OBJ sprites that overlap our window:
    //   pokeball R-hint at screen y=68, L FIELD INFO hint at screen y=92.
    // We use the invisible flag (not the slide-out animation) so they vanish
    // on the same frame as the overlay. Restored in CloseBattleStatusScreen.
    HideActionHintSpritesInstant();
    // OBJ sprites are drawn on top of all BG layers. Hide any hazard indicator
    // sprites (which sit at the screen edges at y=8) so they don't bleed through.
    HideHazardIndicatorSprites();

    // Same reason for the healthboxes, their right halves and their HP bars: they
    // are OBJ sprites too and would float over a full-screen panel as stray boxes.
    SetHealthboxesInvisible(TRUE);

    // Set VOFS=0 FIRST, before the window content is written, so the action menus
    // are already off-screen when our tiles overwrite their VRAM slots.
    // Synchronously zero rows 0–19 of BG0 tilemap in VRAM before setting
    // gBattle_BG0_Y=0. VBlankCB_Battle applies gBattle_BG0_Y to REG_BG0VOFS
    // BEFORE ProcessDma3Requests fires queued DMAs. So on the very first VBlank
    // after gBattle_BG0_Y=0 is set, the hardware shows whatever is in VRAM right
    // now — if the tilemap DMA hasn't fired yet, stale tiles from the previous
    // status screen use would be visible for exactly one frame.
    // CPU fill is synchronous and ensures VRAM is clean before that VBlank fires.
    CpuFill16(0,
              (void *)(STATUS_BG0_MAP_ADDR + STATUS_MAP_FIRST_ROW * 32u * 2u),
              STATUS_MAP_ROWS * 32u * 2u);

    // Only change gBattle_BG0_Y — VBlankCB_Battle applies it to BG0VOFS at the
    // next VBlank, atomically with ProcessDma3Requests. A direct SetGpuReg here
    // would change VOFS mid-frame before the tile restore DMAs fire (1-frame glitch).
    gBattle_BG0_Y = 0;

    // Load palette into slot STATUS_TEXT_PALNUM (0xF):
    //   indices 0-7  = standard overworld textbox colors (transparent, white, grays …)
    //   indices 8-15 = per-hazard type colors from sStatusScreenCustomPalette
    LoadPalette(GetOverworldTextboxPalettePtr(),
                BG_PLTT_ID(STATUS_TEXT_PALNUM),
                PLTT_SIZEOF(8));
    LoadPalette(sStatusScreenCustomPalette,
                BG_PLTT_ID(STATUS_TEXT_PALNUM) + 8,   // +8 colors (not +PLTT_SIZEOF(8)=+16)
                PLTT_SIZEOF(8));
    // LoadPalette writes to gPlttBufferUnfaded only. VBlankCB_Battle's
    // TransferPlttBuffer copies gPlttBufferFaded → CGRAM, and UpdatePaletteFade
    // (which syncs unfaded→faded) runs in the main loop AFTER we return — so
    // our palette would never reach CGRAM on this frame. Fix: copy to faded too.
    CpuCopy16(gPlttBufferUnfaded + BG_PLTT_ID(STATUS_TEXT_PALNUM),
              gPlttBufferFaded   + BG_PLTT_ID(STATUS_TEXT_PALNUM),
              PLTT_SIZE_4BPP);

    // Draw the game's standard window frame so the panel matches the message box
    // and the move-description box instead of sitting on a bare rectangle. The
    // frame occupies one tile outside the window, on rows 0/19 and columns 0/29 —
    // all inside the rows saved above, so closing restores them.
    // FillWindowPixelBuffer puts the white interior in the panel's own tiles and
    // PutWindowTilemap points the window at them; the ring is filled in by hand
    // because its tiles are not consecutive (see STATUS_FRAME_TILE_NUM).
    FillWindowPixelBuffer(sStatusWinId, PIXEL_FILL(1));
    PutWindowTilemap(sStatusWinId);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_TL, STATUS_WIN_LEFT - 1,
                            STATUS_WIN_TOP - 1, 1, 1, STATUS_FRAME_PALNUM);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_TM, STATUS_WIN_LEFT,
                            STATUS_WIN_TOP - 1, STATUS_WIN_WIDTH, 1, STATUS_FRAME_PALNUM);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_TR, STATUS_WIN_LEFT + STATUS_WIN_WIDTH,
                            STATUS_WIN_TOP - 1, 1, 1, STATUS_FRAME_PALNUM);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_LM, STATUS_WIN_LEFT - 1,
                            STATUS_WIN_TOP, 1, STATUS_WIN_HEIGHT, STATUS_FRAME_PALNUM);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_RM, STATUS_WIN_LEFT + STATUS_WIN_WIDTH,
                            STATUS_WIN_TOP, 1, STATUS_WIN_HEIGHT, STATUS_FRAME_PALNUM);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_BL, STATUS_WIN_LEFT - 1,
                            STATUS_WIN_TOP + STATUS_WIN_HEIGHT, 1, 1, STATUS_FRAME_PALNUM);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_BM, STATUS_WIN_LEFT,
                            STATUS_WIN_TOP + STATUS_WIN_HEIGHT, STATUS_WIN_WIDTH, 1, STATUS_FRAME_PALNUM);
    FillBgTilemapBufferRect(0, STATUS_FRAME_TILE_BR, STATUS_WIN_LEFT + STATUS_WIN_WIDTH,
                            STATUS_WIN_TOP + STATUS_WIN_HEIGHT, 1, 1, STATUS_FRAME_PALNUM);

    // ── Column headers — PARTY (player) on left, OPPONENT (foe) on right ──
    PrintHeader(sStatusWinId, sText_YourSide, COL_LEFT_PX, 2);
    PrintHeader(sStatusWinId, sText_FoeSide,  COL_RIGHT_PX, 2);

    y = LINE_H + 2;

    // ── Hazards + side effects — PARTY (player) left, OPPONENT right ──
    yLeft  = DrawSideInfo(sStatusWinId, B_SIDE_PLAYER,   COL_LEFT_PX,  y);
    yRight = DrawSideInfo(sStatusWinId, B_SIDE_OPPONENT, COL_RIGHT_PX, y);
    y = (yLeft > yRight ? yLeft : yRight) + 2;

    // ── Field effects ──
    PrintHeader(sStatusWinId, sText_Field, COL_LEFT_PX, y);
    y += LINE_H;

    // Weather (left column). Color-coded so active weather is distinguishable
    // from "Clear" (grey) instead of blending into the no-effect look.
    if (gBattleWeather & B_WEATHER_RAIN)
        PrintHazard(sStatusWinId, sText_Rain, COL_LEFT_PX, y, STATUS_CLR_REFLECT);     // blue
    else if (gBattleWeather & B_WEATHER_SUN)
        PrintHazard(sStatusWinId, sText_Sun, COL_LEFT_PX, y, STATUS_CLR_SCREEN);        // yellow
    else if (gBattleWeather & B_WEATHER_SANDSTORM)
        PrintHazard(sStatusWinId, sText_Sandstorm, COL_LEFT_PX, y, STATUS_CLR_ROCK);    // brown
    else if (gBattleWeather & B_WEATHER_ICY_ANY)
        PrintHazard(sStatusWinId, sText_SnowHail, COL_LEFT_PX, y, STATUS_CLR_TAILWIND); // icy cyan
    else if (gBattleWeather & B_WEATHER_FOG)
        PrintHazard(sStatusWinId, sText_Fog, COL_LEFT_PX, y, STATUS_CLR_STEEL);        // silver
    else
        PrintLabel(sStatusWinId, sText_Clear, COL_LEFT_PX, y);

    // Terrain (right column, same line as weather)
    {
        u8 terrain = gFieldTimers.terrain;
        u8 tTimer  = gFieldTimers.terrainTimer;
        const u8 *terrainStr = NULL;
        switch (terrain)
        {
        case B_TERRAIN_GRASSY:   terrainStr = sText_GrassyTerr;  break;
        case B_TERRAIN_MISTY:    terrainStr = sText_MistyTerr;   break;
        case B_TERRAIN_ELECTRIC: terrainStr = sText_ElecTerr;    break;
        case B_TERRAIN_PSYCHIC:  terrainStr = sText_PsychicTerr; break;
        default: break;
        }
        if (terrainStr != NULL)
        {
            // Each terrain prints in the colour the battle scene paints the field
            // with: green grass, pink mist, yellow electricity, purple psychic.
            u8 color;
            switch (terrain)
            {
            case B_TERRAIN_GRASSY:   color = TEXT_COLOR_GREEN;   break;
            case B_TERRAIN_MISTY:    color = STATUS_CLR_VEIL;    break;  // pink
            case B_TERRAIN_ELECTRIC: color = STATUS_CLR_SCREEN;  break;  // yellow
            default:                 color = STATUS_CLR_TOXIC;   break;  // purple
            }
            p = StringCopy(buf, terrainStr);
            p = WriteDec(p, tTimer);
            *p = EOS;
            PrintHazard(sStatusWinId, buf, COL_RIGHT_PX, y, color);
        }
    }
    y += LINE_H;

    if (gFieldStatuses & STATUS_FIELD_TRICK_ROOM)
    {
        p = StringCopy(buf, sText_TrickRoom);
        p = WriteDec(p, gFieldTimers.trickRoomTimer);
        *p = EOS;
        PrintGood(sStatusWinId, buf, COL_LEFT_PX, y);
        y += LINE_H;
    }
    if (gFieldStatuses & STATUS_FIELD_WONDER_ROOM)
    {
        p = StringCopy(buf, sText_WonderRoom);
        p = WriteDec(p, gFieldTimers.wonderRoomTimer);
        *p = EOS;
        PrintGood(sStatusWinId, buf, COL_LEFT_PX, y);
        y += LINE_H;
    }
    if (gFieldStatuses & STATUS_FIELD_MAGIC_ROOM)
    {
        p = StringCopy(buf, sText_MagicRoom);
        p = WriteDec(p, gFieldTimers.magicRoomTimer);
        *p = EOS;
        PrintGood(sStatusWinId, buf, COL_LEFT_PX, y);
        y += LINE_H;
    }
    if (gFieldStatuses & STATUS_FIELD_GRAVITY)
    {
        p = StringCopy(buf, sText_Gravity);
        p = WriteDec(p, gFieldTimers.gravityTimer);
        *p = EOS;
        PrintGood(sStatusWinId, buf, COL_LEFT_PX, y);
        y += LINE_H;
    }

    y += 2;

    // ── Battler stat stages ──
    // Each Pokemon's name acts as the section header; no separate "STAGES" title.
    // Player battlers go under the PARTY (left) column, foe under OPPONENT (right).
    {
        u16 yBattlerLeft  = y;
        u16 yBattlerRight = y;

        for (b = 0; b < gBattlersCount; b++)
        {
            bool32 isPlayer = (GetBattlerSide(b) == B_SIDE_PLAYER);

            if (isPlayer)
            {
                PrintHeader(sStatusWinId,
                            gSpeciesInfo[gBattleMons[b].species].speciesName,
                            COL_LEFT_PX, yBattlerLeft);
                yBattlerLeft += LINE_H;
                DrawBattlerStats(sStatusWinId, b, COL_LEFT_PX, &yBattlerLeft);
            }
            else
            {
                PrintHeader(sStatusWinId,
                            gSpeciesInfo[gBattleMons[b].species].speciesName,
                            COL_RIGHT_PX, yBattlerRight);
                yBattlerRight += LINE_H;
                DrawBattlerStats(sStatusWinId, b, COL_RIGHT_PX, &yBattlerRight);
            }
        }
    }

    // Synchronous-ish order matters here. The window upload writes all 504 tiles
    // of our own buffer; the frame tiles sit just above that range, so loading
    // them after it can never collide. Only the 8 drawn tiles of the 9-tile frame
    // art are loaded: tile 4 is the unused centre of the ring.
    CopyWindowToVram(sStatusWinId, COPYWIN_FULL);
    {
        const struct TilesPal *frame = GetWindowFrameTilesPal(gSaveBlock2Ptr->optionsWindowFrameType);

        LoadBgTiles(0, frame->tiles + 0x00, 0x80, STATUS_FRAME_TILE_NUM);    // tiles 0-3
        LoadBgTiles(0, frame->tiles + 0xA0, 0x80, STATUS_FRAME_TILE_SPLIT); // tiles 5-8
        LoadPalette(frame->pal, BG_PLTT_ID(STATUS_FRAME_PALNUM), PLTT_SIZE_4BPP);
    }
    CpuCopy16(gPlttBufferUnfaded + BG_PLTT_ID(STATUS_FRAME_PALNUM),
              gPlttBufferFaded   + BG_PLTT_ID(STATUS_FRAME_PALNUM),
              PLTT_SIZE_4BPP);
    // Synchronous copy (not scheduled) so the tilemap reaches VRAM on THIS frame.
    // A ScheduleBgCopyTilemapToVram fires one VBlank later — with VOFS=0 already
    // active, that one-frame gap shows a blank BG0 = white flash.
    CopyBgTilemapBufferToVram(0);

    sStatusWinOpen = TRUE;
}

void CloseBattleStatusScreen(void)
{
    u32 i;

    if (!sStatusWinOpen)
        return;

    // Free the status window's tile data. We do NOT call ClearWindowTilemap first:
    // ClearWindowTilemap writes palette-15 entries (0xF000) to the BG0 CPU tilemap
    // buffer. We restore the original saved entries instead.
    RemoveWindow(sStatusWinId);

    // Char block 0 held the textbox tileset, the window border tiles and the tile
    // data of every BG0 window the panel covered. Replay the engine's own load
    // order — LoadBattleTextboxAndBackground makes exactly these two calls, in
    // this order, before any window is drawn — and then let the windows that lost
    // tiles re-upload themselves. That restores the state the battle was in
    // without keeping a copy of VRAM that the battle heap cannot afford.
    LoadChosenBattleElement(BATTLE_ELEMENT_TEXTBOX_TILES);
    LoadChosenBattleElement(BATTLE_ELEMENT_WINDOW_GFX);

    // Only BG0 windows whose tile range actually overlaps the panel's: re-uploading
    // all 32 slots would queue ~15 KB of DMA3 copies in one frame for nothing.
    for (i = 0; i < WINDOWS_MAX; i++)
    {
        if (gWindows[i].window.bg != 0)
            continue;
        if (gWindows[i].window.baseBlock >= STATUS_CHAR_END_TILE)
            continue;
        if (gWindows[i].window.baseBlock
            + gWindows[i].window.width * gWindows[i].window.height <= STATUS_WIN_BASEBLOCK)
            continue;

        CopyWindowToVram((u8)i, COPYWIN_FULL);
    }

    // LoadBattleMenuWindowGfx writes its palettes into the unfaded buffer only,
    // while CGRAM follows the faded one: without this sync the menu text and its
    // frame keep the panel's colours until something else updates the fade.
    CpuCopy16(gPlttBufferUnfaded + BG_PLTT_ID(STATUS_MENU_BORDER_PALNUM),
              gPlttBufferFaded   + BG_PLTT_ID(STATUS_MENU_BORDER_PALNUM),
              PLTT_SIZE_4BPP);
    CpuCopy16(gPlttBufferUnfaded + BG_PLTT_ID(STATUS_MENU_TEXT_PALNUM),
              gPlttBufferFaded   + BG_PLTT_ID(STATUS_MENU_TEXT_PALNUM),
              PLTT_SIZE_4BPP);

    // Hand back the two palette slots exactly as they were. Copying to both buffers
    // means CGRAM is correct on the next VBlank instead of whenever UpdatePaletteFade
    // next runs — during that gap anything referencing these slots used our colors.
    CpuCopy16(sSavedPaletteSlots[0], gPlttBufferUnfaded + BG_PLTT_ID(STATUS_FRAME_PALNUM), PLTT_SIZE_4BPP);
    CpuCopy16(sSavedPaletteSlots[1], gPlttBufferUnfaded + BG_PLTT_ID(STATUS_TEXT_PALNUM),  PLTT_SIZE_4BPP);
    CpuCopy16(sSavedPaletteSlots[2], gPlttBufferFaded   + BG_PLTT_ID(STATUS_FRAME_PALNUM), PLTT_SIZE_4BPP);
    CpuCopy16(sSavedPaletteSlots[3], gPlttBufferFaded   + BG_PLTT_ID(STATUS_TEXT_PALNUM),  PLTT_SIZE_4BPP);

    // Restore BG0 CPU tilemap rows 0–19 to the entries saved on open, so the HP bar,
    // message box and platform tilemap data are valid again and any later
    // CopyBgTilemapBufferToVram(0) from a cursor stamp re-DMAs the real entries.
    // gWindowBgTilemapBuffers[0] is still valid: B_WIN_ACTION_MENU/PROMPT are also
    // on BG0 so RemoveWindow keeps the buffer alive.
    CpuCopy16(sSavedBg0TilemapRows,
              (u16 *)gWindowBgTilemapBuffers[0] + STATUS_MAP_FIRST_ROW * 32,
              STATUS_MAP_ROWS * 32 * sizeof(u16));

    // Also restore VRAM synchronously (CpuCopy16 is immediate, unlike the async DMA
    // from CopyBgTilemapBufferToVram). VBlankCB_Battle writes REG_BG0VOFS BEFORE
    // ProcessDma3Requests fires, so the hardware could show these rows at BG0_Y=0
    // before the queued DMA arrives. The synchronous copy ensures VRAM matches
    // immediately. CopyBgTilemapBufferToVram(0) below will redundantly DMA the same
    // data later, which is harmless.
    CpuCopy16(sSavedBg0TilemapRows,
              (void *)(STATUS_BG0_MAP_ADDR + STATUS_MAP_FIRST_ROW * 32u * 2u),
              STATUS_MAP_ROWS * 32u * sizeof(u16));

    // Schedule a full BG0 tilemap DMA so the restored entries reach VRAM
    // even if VBlank fires between now and the cursor-stamp CopyBgTilemapBufferToVram.
    CopyBgTilemapBufferToVram(0);

    gBattle_BG0_Y = DISPLAY_HEIGHT;

    // Restore OBJ sprites hidden in OpenBattleStatusScreen.
    ShowHazardIndicatorSprites();
    ShowActionHintSpritesInstant();
    SetHealthboxesInvisible(FALSE);

    sStatusWinId = WINDOW_NONE;
    sStatusWinOpen = FALSE;
}
