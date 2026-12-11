// battle_hazard_indicators.c
// Displays small icon stacks showing active field hazards and screens
// during battle. Icons slide in from the screen edges when the player
// opens the move-selection menu, mimicking the type-indicator behavior.
//
// Opponent hazards slide in from the LEFT edge (x=4, top of screen).
// Player hazards slide in from the RIGHT edge (x=224, bottom of screen).

#include "global.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_util.h"
#include "battle_hazard_indicators.h"
#include "constants/battle.h"
#include "sprite.h"
#include "task.h"

// -----------------------------------------------------------------
// Sprite sheet / palette tags
// -----------------------------------------------------------------
#define TAG_HAZARD_INDICATOR  0xD730

// -----------------------------------------------------------------
// Tile indices within the spritesheet (one 8×16 icon = 2 tiles each)
// -----------------------------------------------------------------
#define HAZARD_TILE_STEALTH_ROCK    0
#define HAZARD_TILE_SPIKES_1        1
#define HAZARD_TILE_SPIKES_2        2
#define HAZARD_TILE_SPIKES_3        3
#define HAZARD_TILE_TOXIC_SPIKES_1  4
#define HAZARD_TILE_TOXIC_SPIKES_2  5
#define HAZARD_TILE_STICKY_WEB      6
#define HAZARD_TILE_STEELSURGE      7
#define HAZARD_TILE_REFLECT         8
#define HAZARD_TILE_LIGHT_SCREEN    9
#define HAZARD_TILE_AURORA_VEIL    10
#define HAZARD_TILE_TAILWIND       11
#define HAZARD_TILE_COUNT          12

// Tiles per icon (8×16 sprite = 2 tiles of 8×8)
#define HAZARD_TILES_PER_ICON       2

// -----------------------------------------------------------------
// Layout constants
// -----------------------------------------------------------------
#define HAZARD_ICONS_PER_SIDE   8          // max icons shown per side
#define HAZARD_ICON_TOTAL      (HAZARD_ICONS_PER_SIDE * NUM_BATTLE_SIDES)
#define HAZARD_SPRITE_NONE      0xFF

// Vertical spacing between stacked icons (px)
#define HAZARD_ICON_SPACING    16

// Opponent column: left edge, stacking down from top
#define HAZARD_OPP_X_ON          4
#define HAZARD_OPP_X_OFF        -20   // off-screen left
#define HAZARD_OPP_Y_TOP          8

// Player column: right edge, stacking down from middle
#define HAZARD_PLR_X_ON         224
#define HAZARD_PLR_X_OFF        252   // off-screen right
#define HAZARD_PLR_Y_TOP         48

// Slide animation speed (px per frame)
#define HAZARD_SLIDE_SPEED       2

// Number of frames to count when slide-out completes (offscreen distance / speed)
#define HAZARD_SLIDE_OUT_FRAMES  12

#define HAZARD_OAM_PRIORITY      0
#define HAZARD_SUBPRIORITY       5

// -----------------------------------------------------------------
// Sprite data slots (parallels type_icons.h pattern)
// -----------------------------------------------------------------
#define sTargetX     data[0]   // on-screen resting X
#define sOffscreenX  data[1]   // off-screen start/end X
#define sSlotIndex   data[2]   // index into sHazardSpriteIds[]
#define sState       data[3]   // 0=sliding in, 1=visible, 2=sliding out

// -----------------------------------------------------------------
// OAM / anim data  — 8×16 to match type indicator badge size
// -----------------------------------------------------------------
static const struct OamData sOamData_HazardIndicator =
{
    .y          = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode    = ST_OAM_OBJ_NORMAL,
    .bpp        = ST_OAM_4BPP,
    .shape      = SPRITE_SHAPE(8x16),
    .x          = 0,
    .size       = SPRITE_SIZE(8x16),
    .tileNum    = 0,
    .priority   = HAZARD_OAM_PRIORITY,
    .paletteNum = 0,
};

// Slide-in / slide-out sprite callback
static void SpriteCB_HazardIndicator(struct Sprite *sprite);

static const union AnimCmd sSpriteAnim_HazardIndicator[] =
{
    ANIMCMD_FRAME(0, 0),
    ANIMCMD_END
};

static const union AnimCmd *const sSpriteAnimTable_HazardIndicator[] =
{
    sSpriteAnim_HazardIndicator,
    NULL,
};

static const struct SpriteTemplate sSpriteTemplate_HazardIndicator =
{
    .tileTag     = TAG_HAZARD_INDICATOR,
    .paletteTag  = TAG_HAZARD_INDICATOR,
    .oam         = &sOamData_HazardIndicator,
    .anims       = sSpriteAnimTable_HazardIndicator,
    .images      = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback    = SpriteCB_HazardIndicator,
};

// -----------------------------------------------------------------
// Graphics (8×192 px spritesheet: 12 icons × 8×16, 4bpp)
// Each icon uses 2 consecutive 8×8 tiles (top then bottom half).
// -----------------------------------------------------------------
static const u32 sHazardIndicatorGfx[] = INCGFX_U32("graphics/battle_interface/hazard_indicators.png", ".4bpp", "-mwidth 1 -mheight 24");
static const u16 sHazardIndicatorPal[] = INCGFX_U16("graphics/battle_interface/hazard_indicators.png", ".gbapal");

static const struct SpriteSheet sSpriteSheet_HazardIndicator =
{
    sHazardIndicatorGfx, sizeof(sHazardIndicatorGfx), TAG_HAZARD_INDICATOR
};

static const struct SpritePalette sSpritePalette_HazardIndicator =
{
    sHazardIndicatorPal, TAG_HAZARD_INDICATOR
};

// -----------------------------------------------------------------
// State tracking
// -----------------------------------------------------------------
static u8  sHazardSpriteIds[HAZARD_ICON_TOTAL]; // HAZARD_SPRITE_NONE = empty
static u8  sPrevTileList[NUM_BATTLE_SIDES][HAZARD_ICONS_PER_SIDE];
static u8  sPrevCount[NUM_BATTLE_SIDES];
static bool8 sPrevInMoveSelect;

// -----------------------------------------------------------------
// Determine whether the player is currently in move selection
// (same function list as type_icons.c / ShouldHideTypeIcon)
// -----------------------------------------------------------------
static bool32 IsInMoveSelection(void)
{
    static void (*const sMoveSelectFuncs[])(enum BattlerId) =
    {
        PlayerHandleChooseMove,
        HandleChooseMoveAfterDma3,
        HandleInputChooseTarget,
        HandleInputShowTargets,
        HandleInputShowEntireFieldTargets,
        HandleMoveSwitching,
        HandleInputChooseMove,
    };
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sMoveSelectFuncs); i++)
        if (gBattlerControllerFuncs[B_POSITION_PLAYER_LEFT] == sMoveSelectFuncs[i])
            return TRUE;
    return FALSE;
}

// -----------------------------------------------------------------
// Sprite callback: slide in from edge when entering move selection,
// slide back out when leaving.
// -----------------------------------------------------------------
static void SpriteCB_HazardIndicator(struct Sprite *sprite)
{
    s16 targetX  = sprite->sTargetX;
    s16 offX     = sprite->sOffscreenX;
    bool32 sliding;

    switch (sprite->sState)
    {
    case 0: // Sliding in toward on-screen target
        if (sprite->x < targetX)
        {
            sprite->x += HAZARD_SLIDE_SPEED;
            if (sprite->x > targetX)
                sprite->x = targetX;
        }
        else if (sprite->x > targetX)
        {
            sprite->x -= HAZARD_SLIDE_SPEED;
            if (sprite->x < targetX)
                sprite->x = targetX;
        }

        if (sprite->x == targetX)
            sprite->sState = 1;
        break;

    case 1: // Visible — wait for move selection to end
        if (!IsInMoveSelection())
            sprite->sState = 2;
        break;

    case 2: // Sliding back off-screen
        sliding = FALSE;
        if (sprite->x < offX)
        {
            sprite->x += HAZARD_SLIDE_SPEED;
            sliding = TRUE;
        }
        else if (sprite->x > offX)
        {
            sprite->x -= HAZARD_SLIDE_SPEED;
            sliding = TRUE;
        }

        if (!sliding)
        {
            // Fully off-screen — destroy self and mark slot empty
            u32 slot = (u32)(u16)sprite->sSlotIndex;
            if (slot < HAZARD_ICON_TOTAL)
                sHazardSpriteIds[slot] = HAZARD_SPRITE_NONE;
            DestroySprite(sprite);
        }
        break;
    }
}

// -----------------------------------------------------------------
// Build the ordered list of tile indices for a side's current state.
// Returns the number of icons to show.
// -----------------------------------------------------------------
static u8 BuildHazardIconList(u8 side, u8 *tileList)
{
    u8 count = 0;

    if (IsHazardOnSide(side, HAZARDS_STEALTH_ROCK))
        tileList[count++] = HAZARD_TILE_STEALTH_ROCK;

    if (IsHazardOnSide(side, HAZARDS_SPIKES))
    {
        u8 layers = gSideTimers[side].spikesAmount;
        if (layers <= 1)       tileList[count++] = HAZARD_TILE_SPIKES_1;
        else if (layers == 2)  tileList[count++] = HAZARD_TILE_SPIKES_2;
        else                   tileList[count++] = HAZARD_TILE_SPIKES_3;
    }

    if (IsHazardOnSide(side, HAZARDS_TOXIC_SPIKES))
    {
        u8 layers = gSideTimers[side].toxicSpikesAmount;
        if (layers <= 1) tileList[count++] = HAZARD_TILE_TOXIC_SPIKES_1;
        else             tileList[count++] = HAZARD_TILE_TOXIC_SPIKES_2;
    }

    if (IsHazardOnSide(side, HAZARDS_STICKY_WEB))
        tileList[count++] = HAZARD_TILE_STICKY_WEB;

    if (IsHazardOnSide(side, HAZARDS_STEELSURGE))
        tileList[count++] = HAZARD_TILE_STEELSURGE;

    if (gSideStatuses[side] & SIDE_STATUS_REFLECT)
        tileList[count++] = HAZARD_TILE_REFLECT;

    if (gSideStatuses[side] & SIDE_STATUS_LIGHTSCREEN)
        tileList[count++] = HAZARD_TILE_LIGHT_SCREEN;

    if (gSideStatuses[side] & SIDE_STATUS_AURORA_VEIL)
        tileList[count++] = HAZARD_TILE_AURORA_VEIL;

    if (gSideStatuses[side] & SIDE_STATUS_TAILWIND)
        tileList[count++] = HAZARD_TILE_TAILWIND;

    if (count > HAZARD_ICONS_PER_SIDE)
        count = HAZARD_ICONS_PER_SIDE;

    return count;
}

// -----------------------------------------------------------------
// Destroy all sprites for one side (instant, no animation)
// -----------------------------------------------------------------
static void DestroySideSprites(u8 side)
{
    u8 base = side * HAZARD_ICONS_PER_SIDE;
    u8 i;
    for (i = 0; i < HAZARD_ICONS_PER_SIDE; i++)
    {
        if (sHazardSpriteIds[base + i] != HAZARD_SPRITE_NONE)
        {
            DestroySprite(&gSprites[sHazardSpriteIds[base + i]]);
            sHazardSpriteIds[base + i] = HAZARD_SPRITE_NONE;
        }
    }
    sPrevCount[side] = 0;
}

// -----------------------------------------------------------------
// Begin slide-out for all sprites on a side (animated)
// -----------------------------------------------------------------
static void StartSlideOutSideSprites(u8 side)
{
    u8 base = side * HAZARD_ICONS_PER_SIDE;
    u8 i;
    for (i = 0; i < HAZARD_ICONS_PER_SIDE; i++)
    {
        if (sHazardSpriteIds[base + i] != HAZARD_SPRITE_NONE)
            gSprites[sHazardSpriteIds[base + i]].sState = 2;
    }
}

// -----------------------------------------------------------------
// (Re)build sprites for one side from tileList, starting off-screen
// and sliding in.
// -----------------------------------------------------------------
static void BuildSideSprites(u8 side, const u8 *tileList, u8 count)
{
    u8 base = side * HAZARD_ICONS_PER_SIDE;
    s16 xOnScreen, xOffScreen, yTop;
    u8 i;

    if (side == B_SIDE_OPPONENT)
    {
        xOnScreen  = HAZARD_OPP_X_ON;
        xOffScreen = HAZARD_OPP_X_OFF;
        yTop       = HAZARD_OPP_Y_TOP;
    }
    else
    {
        xOnScreen  = HAZARD_PLR_X_ON;
        xOffScreen = HAZARD_PLR_X_OFF;
        yTop       = HAZARD_PLR_Y_TOP;
    }

    for (i = 0; i < count; i++)
    {
        s16 y = yTop + (s16)(i * HAZARD_ICON_SPACING);
        // Spawn off-screen so the slide-in animation brings it on
        u8 spriteId = CreateSprite(&sSpriteTemplate_HazardIndicator,
                                   xOffScreen, y, HAZARD_SUBPRIORITY);
        if (spriteId != MAX_SPRITES)
        {
            struct Sprite *spr = &gSprites[spriteId];
            // Point at the correct icon — each icon is HAZARD_TILES_PER_ICON tiles wide
            spr->oam.tileNum += tileList[i] * HAZARD_TILES_PER_ICON;
            spr->sTargetX    = xOnScreen;
            spr->sOffscreenX = xOffScreen;
            spr->sSlotIndex  = (s16)(base + i);
            spr->sState      = 0; // begin slide-in
            sHazardSpriteIds[base + i] = spriteId;
        }
        else
        {
            sHazardSpriteIds[base + i] = HAZARD_SPRITE_NONE;
        }
    }

    // Record current state
    sPrevCount[side] = count;
    for (i = 0; i < count; i++)
        sPrevTileList[side][i] = tileList[i];
}

// -----------------------------------------------------------------
// Check whether any hazard sprites currently exist for a side
// -----------------------------------------------------------------
static bool32 SideHasSprites(u8 side)
{
    u8 base = side * HAZARD_ICONS_PER_SIDE;
    u8 i;
    for (i = 0; i < HAZARD_ICONS_PER_SIDE; i++)
        if (sHazardSpriteIds[base + i] != HAZARD_SPRITE_NONE)
            return TRUE;
    return FALSE;
}

// -----------------------------------------------------------------
// Per-frame update task
// -----------------------------------------------------------------
static void Task_UpdateHazardIndicators(u8 taskId)
{
    bool8 inMoveSelect = IsInMoveSelection();
    u8 side;

    if (inMoveSelect && !sPrevInMoveSelect)
    {
        // Just entered move selection — build icons for each side
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            u8 tileList[HAZARD_ICONS_PER_SIDE];
            u8 count = BuildHazardIconList(side, tileList);

            if (count > 0 && !SideHasSprites(side))
                BuildSideSprites(side, tileList, count);
        }
    }
    else if (!inMoveSelect && sPrevInMoveSelect)
    {
        // Just left move selection — trigger slide-out for all sprites
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            StartSlideOutSideSprites(side);
            sPrevCount[side] = 0;
        }
    }
    else if (inMoveSelect)
    {
        // In move selection — rebuild if hazard state changed
        for (side = 0; side < NUM_BATTLE_SIDES; side++)
        {
            u8 tileList[HAZARD_ICONS_PER_SIDE];
            u8 count = BuildHazardIconList(side, tileList);
            bool8 changed = (count != sPrevCount[side]);
            u8 i;

            if (!changed)
            {
                for (i = 0; i < count; i++)
                {
                    if (tileList[i] != sPrevTileList[side][i])
                    {
                        changed = TRUE;
                        break;
                    }
                }
            }

            if (changed)
            {
                DestroySideSprites(side);
                if (count > 0)
                    BuildSideSprites(side, tileList, count);
            }
        }
    }

    sPrevInMoveSelect = inMoveSelect;
}

// -----------------------------------------------------------------
// Public API
// -----------------------------------------------------------------

void CreateHazardIndicatorSprites(void)
{
    u8 i;

    for (i = 0; i < HAZARD_ICON_TOTAL; i++)
        sHazardSpriteIds[i] = HAZARD_SPRITE_NONE;

    for (i = 0; i < NUM_BATTLE_SIDES; i++)
        sPrevCount[i] = 0;

    sPrevInMoveSelect = FALSE;

    // Load graphics and palette
    if (IndexOfSpritePaletteTag(TAG_HAZARD_INDICATOR) == 0xFF)
        LoadSpritePalette(&sSpritePalette_HazardIndicator);

    if (IndexOfSpriteTileTag(TAG_HAZARD_INDICATOR) == 0xFF)
        LoadSpriteSheet(&sSpriteSheet_HazardIndicator);

    // Spawn the per-frame update task
    if (FindTaskIdByFunc(Task_UpdateHazardIndicators) == TASK_NONE)
        CreateTask(Task_UpdateHazardIndicators, 10);
}

void DestroyHazardIndicatorSprites(void)
{
    u8 taskId;
    u8 i;

    // Destroy all active sprites
    for (i = 0; i < HAZARD_ICON_TOTAL; i++)
    {
        if (sHazardSpriteIds[i] != HAZARD_SPRITE_NONE)
        {
            DestroySprite(&gSprites[sHazardSpriteIds[i]]);
            sHazardSpriteIds[i] = HAZARD_SPRITE_NONE;
        }
    }

    // Free shared resources
    FreeSpriteTilesByTag(TAG_HAZARD_INDICATOR);
    FreeSpritePaletteByTag(TAG_HAZARD_INDICATOR);

    // Kill the update task
    taskId = FindTaskIdByFunc(Task_UpdateHazardIndicators);
    if (taskId != TASK_NONE)
        DestroyTask(taskId);
}

// Hide all active hazard indicator sprites without destroying them.
// Used by OpenBattleStatusScreen so hazard OBJ sprites don't show
// on top of the status overlay (OBJ layer is above BG layers).
void HideHazardIndicatorSprites(void)
{
    u8 i;
    for (i = 0; i < HAZARD_ICON_TOTAL; i++)
        if (sHazardSpriteIds[i] != HAZARD_SPRITE_NONE)
            gSprites[sHazardSpriteIds[i]].invisible = TRUE;
}

// Restore visibility of any hazard indicator sprites hidden by
// HideHazardIndicatorSprites. Called by CloseBattleStatusScreen.
void ShowHazardIndicatorSprites(void)
{
    u8 i;
    for (i = 0; i < HAZARD_ICON_TOTAL; i++)
        if (sHazardSpriteIds[i] != HAZARD_SPRITE_NONE)
            gSprites[sHazardSpriteIds[i]].invisible = FALSE;
}
