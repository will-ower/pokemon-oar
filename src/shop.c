#include "global.h"
#include "battle_main.h"
#include "bg.h"
#include "data.h"
#include "decompress.h"
#include "decoration.h"
#include "decoration_inventory.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "fieldmap.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "international_string_util.h"
#include "item.h"
#include "item_icon.h"
#include "item_menu.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "money.h"
#include "move.h"
#include "nuzlocke.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokemon_icon.h"
#include "pokemon.h"
#include "scanline_effect.h"
#include "script.h"
#include "shop.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "text_window.h"
#include "tv.h"
#include "window.h"
#include "shop_criteria.h"
#include "pokemon_summary_screen.h"
#include "constants/characters.h"
#include "constants/decorations.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/metatile_behaviors.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define TAG_SCROLL_ARROW   2100
#define TAG_ITEM_ICON_BASE 9110 // immune to time blending

#define MAX_ITEMS_SHOWN 8    // Vanilla mart list: eight 16px rows
#define MAX_ITEMS_SHOWN_TM 5 // The machine's list is shorter: the info box sits under it

// Where the chip goes in its own window: the window's top left sits on the move
// box's (3,14) tile, so the chip lands on screen x 26, y 116, one px right of the
// 16x16 category icon.
#define TM_TYPE_CHIP_X 2
#define TM_TYPE_CHIP_Y 4
#define SHOP_MENU_PALETTE_ID (gMapHeader.mapLayout->isFrlg ? 11 : 12)
#define TAG_TM_GREY_PAL_BASE 9200 // One desaturated copy per mon icon palette
#define TAG_TM_CURSOR 9210 // The hovering arrow that marks the selected TM
#define TM_GREY_PAL_COUNT 8 // Mirrors gMonIconPaletteTable

enum {
    WIN_BUY_SELL_QUIT,
    WIN_BUY_QUIT,
};

enum {
    WIN_MONEY,
    WIN_ITEM_LIST,
    WIN_ITEM_DESCRIPTION,
    WIN_QUANTITY_IN_BAG,
    WIN_QUANTITY_PRICE,
    WIN_MESSAGE,
    WIN_TM_PARTY,
    WIN_TM_INFO,
    WIN_TM_TYPE,
};

enum {
    COLORID_NORMAL,      // Item descriptions, quantity in bag, and quantity/price
    COLORID_ITEM_LIST,   // The text in the item list
    COLORID_TM_BAR,      // Text on the white move info bar
};

enum {
    MART_TYPE_NORMAL,
    MART_TYPE_DECOR,
    MART_TYPE_DECOR2,
};

// shop view window NPC info enum
enum
{
    OBJ_EVENT_ID,
    X_COORD,
    Y_COORD,
    ANIM_NUM,
    LAYER_TYPE
};

struct MartInfo
{
    void (*callback)(void);
    const struct MenuAction *menuActions;
    const u16 *itemList;
    u16 itemCount;
    u8 windowId;
    u8 martType;
};

struct ShopData
{
    u16 tilemapBuffers[4][0x400];
    u32 totalCost;
    u16 itemsShowed;
    u16 selectedRow;
    u16 scrollOffset;
    u16 maxQuantity;
    u8 scrollIndicatorsTaskId;
    u8 iconSlot;
    u8 itemSpriteIds[2];
    u8 cursorSpriteId;
    s16 viewportObjects[OBJECT_EVENTS_COUNT][5];
};

static EWRAM_DATA struct MartInfo sMartInfo = {0};
static EWRAM_DATA struct ShopData *sShopData = NULL;
static EWRAM_DATA struct ListMenuItem *sListMenuItems = NULL;
static EWRAM_DATA u8 (*sItemNames)[ITEM_NAME_LENGTH + 2] = {0};
static EWRAM_DATA u8 sPurchaseHistoryId = 0;
static EWRAM_DATA u8 sTMPartyIconSpriteIds[PARTY_SIZE] = {0};
static EWRAM_DATA u8 sTMCategoryIconSpriteId = 0;
static EWRAM_DATA bool8 sTMCategoryIconGfxLoaded = FALSE;
static EWRAM_DATA bool8 sTMInfoShown = FALSE;
static EWRAM_DATA bool8 sTMGreyPaletteLoaded[TM_GREY_PAL_COUNT] = {0};
static EWRAM_DATA u16 sTMGreyPaletteData[TM_GREY_PAL_COUNT][16] = {0};
EWRAM_DATA struct ItemSlot gMartPurchaseHistory[SMARTSHOPPER_NUM_ITEMS] = {0};

static void Task_ShopMenu(u8 taskId);
static void Task_HandleShopMenuQuit(u8 taskId);
static void CB2_InitBuyMenu(void);
static void Task_GoToBuyOrSellMenu(u8 taskId);
static void MapPostLoadHook_ReturnToShopMenu(void);
static void Task_ReturnToShopMenu(u8 taskId);
static void ShowShopMenuAfterExitingBuyOrSellMenu(u8 taskId);
static void BuyMenuDrawGraphics(void);
static void BuyMenuAddScrollIndicatorArrows(void);
static void BuyMenuRemoveScrollIndicatorArrows(void);
static void BuyMenuLoadTMCursor(void);
static void BuyMenuUpdateSelectionCursor(u8 taskId);
static void Task_BuyMenu(u8 taskId);
static void BuyMenuBuildListMenuTemplate(void);
static void BuyMenuInitBgs(void);
static void BuyMenuInitWindows(void);
static void BuyMenuDecompressBgGraphics(void);
static void BuyMenuSetListEntry(struct ListMenuItem *, enum Item, u8 *);
static void BuyMenuAddItemIcon(enum Item, u8);
static void BuyMenuRemoveItemIcon(enum Item, u8);
static void BuyMenuPrint(u8 windowId, const u8 *text, u8 x, u8 y, s8 speed, u8 colorSet);
static void BuyMenuDrawMapGraphics(void);
static void BuyMenuCopyMenuBgToBg1TilemapBuffer(void);
static void BuyMenuCollectObjectEventData(void);
static void BuyMenuDrawObjectEvents(void);
static void BuyMenuDrawMapBg(void);
static bool8 BuyMenuCheckForOverlapWithMenuBg(int, int);
static void BuyMenuDrawMapMetatile(s16, s16, const u16 *, u8);
static void BuyMenuDrawMapMetatileLayer(u16 *dest, s16 offset1, s16 offset2, const u16 *src);
static bool8 BuyMenuCheckIfObjectEventOverlapsMenuBg(s16 *);
static void ExitBuyMenu(u8 taskId);
static void Task_ExitBuyMenu(u8 taskId);
static void BuyMenuTryMakePurchase(u8 taskId);
static void BuyMenuReturnToItemList(u8 taskId);
static void Task_BuyHowManyDialogueInit(u8 taskId);
static void BuyMenuConfirmPurchase(u8 taskId);
static void BuyMenuPrintItemQuantityAndPrice(u8 taskId);
static void BuyMenuDrawTMInfoFrame(void);
static void Task_BuyHowManyDialogueHandleInput(u8 taskId);
static void BuyMenuSubtractMoney(u8 taskId);
static void RecordItemPurchase(u8 taskId);
static void Task_ReturnToItemListAfterItemPurchase(u8 taskId);
static void Task_ReturnToItemListAfterDecorationPurchase(u8 taskId);
static void Task_HandleShopMenuBuy(u8 taskId);
static void Task_HandleShopMenuSell(u8 taskId);
static void BuyMenuPrintItemDescriptionAndShowItemIcon(s32 item, bool8 onInit, struct ListMenu *list);
static void BuyMenuPrintPriceInList(u8 windowId, u32 itemId, u8 y);
static void BuyMenuShowTMInfo(enum Item item);
static void BuyMenuHideTMInfo(void);
static void BuyMenuDestroyTMIconSprites(void);

static const struct YesNoFuncTable sShopPurchaseYesNoFuncs =
{
    BuyMenuTryMakePurchase,
    BuyMenuReturnToItemList
};

static const struct MenuAction sShopMenuActions_BuySellQuit[] =
{
    { gText_ShopBuy, {.void_u8=Task_HandleShopMenuBuy} },
    { gText_ShopSell, {.void_u8=Task_HandleShopMenuSell} },
    { gText_ShopQuit, {.void_u8=Task_HandleShopMenuQuit} }
};

static const struct MenuAction sShopMenuActions_BuyQuit[] =
{
    { gText_ShopBuy, {.void_u8=Task_HandleShopMenuBuy} },
    { gText_ShopQuit, {.void_u8=Task_HandleShopMenuQuit} }
};

static const struct WindowTemplate sShopMenuWindowTemplates[] =
{
    [WIN_BUY_SELL_QUIT] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 1,
        .width = 9,
        .height = 6,
        .paletteNum = 15,
        .baseBlock = 0x0008,
    },
    // Separate shop menu window for decorations, which can't be sold
    [WIN_BUY_QUIT] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 1,
        .width = 9,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x0008,
    }
};

static const struct ListMenuTemplate sShopBuyMenuListTemplate =
{
    .items = NULL,
    .moveCursorFunc = BuyMenuPrintItemDescriptionAndShowItemIcon,
    .itemPrintFunc = BuyMenuPrintPriceInList,
    .totalItems = 0,
    .maxShowed = 0,
    .windowId = WIN_ITEM_LIST,
    .header_X = 0,
    .item_X = 0, // The name starts where the old arrow's column was
    .cursor_X = 0,
    .upText_Y = 1,
    .cursorPal = 2,
    .fillValue = 0,
    .cursorShadowPal = 3,
    .lettersSpacing = 0,
    .itemVerticalPadding = 0,
    .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
    .fontId = FONT_NARROW,
    .cursorKind = CURSOR_INVISIBLE,
    .textNarrowWidth = 84,
};

static const struct BgTemplate sShopBuyMenuBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 2,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0
    },
    {
        .bg = 2,
        .charBaseIndex = 0,
        .mapBaseIndex = 29,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0
    },
    {
        .bg = 3,
        .charBaseIndex = 0,
        .mapBaseIndex = 28,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0
    }
};

// Window tile data sits in BG0's character area (charBaseIndex 2, so 0x8000) and
// tile n lands at 0x8000 + 32n. BG3's tilemap starts at 0xE000, which is tile
// 0x300, so the whole pool has to end before it: blocks past 0x300 overwrite the
// map graphics and show up as corrupted scenery behind the windows.
static const struct WindowTemplate sShopBuyMenuWindowTemplates[] =
{
    [WIN_MONEY] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 1,
        .width = 10,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x001E,
    },
    [WIN_ITEM_LIST] = {
        .bg = 0,
        .tilemapLeft = 15, // One tile right: its frame must clear the party box's
        .tilemapTop = 2,
        .width = 14,
        .height = 16, // MAX_ITEMS_SHOWN rows of 16px
        .paletteNum = 15,
        .baseBlock = 0x0032,
    },
    [WIN_ITEM_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 13,
        .width = 14, // Vanilla panel: a transparent window over the white box
        .height = 6, // the shop background already draws behind it
        .paletteNum = 15,
        .baseBlock = 0x0122, // Follows the full-height list (0x32 + 15*16)
    },
    [WIN_QUANTITY_IN_BAG] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 11,
        .width = 12,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x0176,
    },
    [WIN_QUANTITY_PRICE] = {
        .bg = 0,
        .tilemapLeft = 18,
        .tilemapTop = 11,
        .width = 10,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x018E,
    },
    [WIN_MESSAGE] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 15,
        .width = 27,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x01A2,
    },
    [WIN_TM_PARTY] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 5,
        .width = 12, // Exactly three 32px icon columns
        .height = 7, // Two 32px icon rows, one row shorter so the info bar's frame fits below
        .paletteNum = 13, // Frame palette: its colour 14 is white, used for the fill
        .baseBlock = 0x020E,
    },
    [WIN_TM_INFO] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 14,
        .width = 27, // One box: stats on the left, the wrapped summary on the right
        .height = 5,
        .paletteNum = 15, // Standard menu palette; the box loads white/black into it
        .baseBlock = 0x0276, // Follows the yes/no window (0x262 + 5*4)
    },
    [WIN_TM_TYPE] = {
        .bg = 0,
        // The type tag is drawn inside the machine's move box: this window's top
        // left is the box's (3,14) tile, so the chip lands on screen x 26, y 116.
        .tilemapLeft = 3,
        .tilemapTop = 14,
        .width = 6, // Four tiles of chip plus the 2 px offset
        .height = 2,
        .paletteNum = 12, // menu_info2, the palette the bag's type tag reads
        .baseBlock = 0x0276, // A mart never draws it; the machine relocates it
    },
    DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sShopBuyMenuYesNoWindowTemplates =
{
    .bg = 0,
    .tilemapLeft = 21,
    .tilemapTop = 9,
    .width = 5,
    .height = 4,
    .paletteNum = 15,
    .baseBlock = 0x0262, // Follows the party box (0x20E + 12*7)
};

static const u8 sShopBuyMenuTextColors[][3] =
{
    [COLORID_NORMAL]      = {1, 2, 3},
    [COLORID_ITEM_LIST]   = {0, 2, 3},
    // The printer paints colour 0 around every glyph, so on the white bar the
    // background has to be the bar's white (index 14 in the frame palette).
    [COLORID_TM_BAR]      = {14, 9, 3},
};

// The selection is marked by a hovering arrow, here as a sprite so it can sit
// left of the name without the list repainting: the Easy Chat triangle cursor
// (graphics/easy_chat/triangle_cursor.png, copied here as 8x8 art, index 12 the
// outline and 13 the body). A printed arrow could not sit there, because a
// window can only draw inside its own box.
static const u32 sTMCursorGfx[] = INCGFX_U32("graphics/interface/tm_cursor.png", ".4bpp.smol");
static const u16 sTMCursorPal[] = INCGFX_U16("graphics/interface/tm_cursor.png", ".gbapal");

static const struct CompressedSpriteSheet sTMCursorSpriteSheet =
{
    .data = sTMCursorGfx,
    .size = 0x20, // One 8x8 4bpp tile
    .tag = TAG_TM_CURSOR,
};

static const struct SpritePalette sTMCursorSpritePalette =
{
    .data = sTMCursorPal,
    .tag = TAG_TM_CURSOR,
};

static const union AnimCmd sTMCursorAnim[] =
{
    ANIMCMD_FRAME(0, 30),
    ANIMCMD_END
};

static const union AnimCmd *const sTMCursorAnimTable[] =
{
    sTMCursorAnim
};

static const struct OamData sTMCursorOam =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0
};

static const struct SpriteTemplate sTMCursorSpriteTemplate =
{
    .tileTag = TAG_TM_CURSOR,
    .paletteTag = TAG_TM_CURSOR,
    .oam = &sTMCursorOam,
    .anims = sTMCursorAnimTable,
    .callback = SpriteCallbackDummy,
};

static const enum Item sShopItemsListDummy[] = { ITEM_NONE };

// TRUE while the shop in progress is the TM vending machine: a mart that sells
// nothing but TMs. It skips the Buy/Sell/Quit menu and uses the shorter list.
static bool8 sIsTMMachine;

static u8 CreateShopMenu(u8 martType)
{
    int numMenuItems;

    LockPlayerFieldControls();
    sMartInfo.martType = martType;

    if (martType == MART_TYPE_NORMAL)
    {
        struct WindowTemplate winTemplate = sShopMenuWindowTemplates[WIN_BUY_SELL_QUIT];
        winTemplate.width = GetMaxWidthInMenuTable(sShopMenuActions_BuySellQuit, ARRAY_COUNT(sShopMenuActions_BuySellQuit));
        sMartInfo.windowId = AddWindow(&winTemplate);
        sMartInfo.menuActions = sShopMenuActions_BuySellQuit;
        numMenuItems = ARRAY_COUNT(sShopMenuActions_BuySellQuit);
    }
    else
    {
        struct WindowTemplate winTemplate = sShopMenuWindowTemplates[WIN_BUY_QUIT];
        winTemplate.width = GetMaxWidthInMenuTable(sShopMenuActions_BuyQuit, ARRAY_COUNT(sShopMenuActions_BuyQuit));
        sMartInfo.windowId = AddWindow(&winTemplate);
        sMartInfo.menuActions = sShopMenuActions_BuyQuit;
        numMenuItems = ARRAY_COUNT(sShopMenuActions_BuyQuit);
    }

    SetStandardWindowBorderStyle(sMartInfo.windowId, FALSE);
    PrintMenuTable(sMartInfo.windowId, numMenuItems, sMartInfo.menuActions);
    InitMenuInUpperLeftCornerNormal(sMartInfo.windowId, numMenuItems, 0);
    PutWindowTilemap(sMartInfo.windowId);
    CopyWindowToVram(sMartInfo.windowId, COPYWIN_MAP);

    return CreateTask(Task_ShopMenu, 8);
}

static void SetShopMenuCallback(void (*callback)(void))
{
    sMartInfo.callback = callback;
}

static void SetShopItemsForSale(const u16 *items)
{
    u16 i = 0;

    sMartInfo.itemList = items;
    sMartInfo.itemCount = 0;

    assertf(items != NULL, "Shop items list should never be set as NULL")
    {
        sMartInfo.itemList = sShopItemsListDummy;
        return;
    }

    // Read items until ITEM_NONE / DECOR_NONE is reached
    while (sMartInfo.itemList[i])
    {
        sMartInfo.itemCount++;
        i++;
    }
}

static void Task_ShopMenu(u8 taskId)
{
    s8 inputCode = Menu_ProcessInputNoWrap();
    switch (inputCode)
    {
    case MENU_NOTHING_CHOSEN:
        break;
    case MENU_B_PRESSED:
        PlaySE(SE_SELECT);
        Task_HandleShopMenuQuit(taskId);
        break;
    default:
        sMartInfo.menuActions[inputCode].func.void_u8(taskId);
        break;
    }
}

#define tItemCount  data[1]
#define tItemId     data[5]
#define tListTaskId data[7]
#define tCallbackHi data[8]
#define tCallbackLo data[9]

static void Task_HandleShopMenuBuy(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    tCallbackHi = (u32)CB2_InitBuyMenu >> 16;
    tCallbackLo = (u32)CB2_InitBuyMenu;
    gTasks[taskId].func = Task_GoToBuyOrSellMenu;
    FadeScreen(FADE_TO_BLACK, 0);
}

static void Task_HandleShopMenuSell(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    tCallbackHi = (u32)CB2_GoToSellMenu >> 16;
    tCallbackLo = (u32)CB2_GoToSellMenu;
    gTasks[taskId].func = Task_GoToBuyOrSellMenu;
    FadeScreen(FADE_TO_BLACK, 0);
}

void CB2_ExitSellMenu(void)
{
    gFieldCallback = MapPostLoadHook_ReturnToShopMenu;
    SetMainCallback2(CB2_ReturnToField);
}

static void Task_HandleShopMenuQuit(u8 taskId)
{
    ClearStdWindowAndFrameToTransparent(sMartInfo.windowId, 2); // Incorrect use, making it not copy it to vram.
    RemoveWindow(sMartInfo.windowId);
    TryPutSmartShopperOnAir();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);

    if (sMartInfo.callback)
        sMartInfo.callback();
}

static void Task_GoToBuyOrSellMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    if (!gPaletteFade.active)
    {
        DestroyTask(taskId);
        SetMainCallback2((MainCallback)((u16)tCallbackHi << 16 | (u16)tCallbackLo));
    }
}

// The machine has no shop menu to go back to, so it hands control straight
// back to the script the same way quitting that menu would.
static void Task_ReturnFromTMMachine(u8 taskId)
{
    if (IsWeatherNotFadingIn() == TRUE)
    {
        sIsTMMachine = FALSE;
        UnlockPlayerFieldControls();
        DestroyTask(taskId);
        if (sMartInfo.callback)
            sMartInfo.callback();
    }
}

static void MapPostLoadHook_ReturnToShopMenu(void)
{
    FadeInFromBlack();
    if (sIsTMMachine)
        CreateTask(Task_ReturnFromTMMachine, 8);
    else
        CreateTask(Task_ReturnToShopMenu, 8);
}

static void Task_ReturnToShopMenu(u8 taskId)
{
    if (IsWeatherNotFadingIn() == TRUE)
    {
        if (sMartInfo.martType == MART_TYPE_DECOR2)
            DisplayItemMessageOnField(taskId, gText_CanIHelpWithAnythingElse, ShowShopMenuAfterExitingBuyOrSellMenu);
        else
            DisplayItemMessageOnField(taskId, gText_AnythingElseICanHelp, ShowShopMenuAfterExitingBuyOrSellMenu);
    }
}

static void ShowShopMenuAfterExitingBuyOrSellMenu(u8 taskId)
{
    CreateShopMenu(sMartInfo.martType);
    DestroyTask(taskId);
}

static void CB2_BuyMenu(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void VBlankCB_BuyMenu(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_InitBuyMenu(void)
{
    u8 taskId;
    u8 i;

    switch (gMain.state)
    {
    case 0:
        SetVBlankHBlankCallbacksToNull();
        CpuFastFill(0, (void *)OAM, OAM_SIZE);
        ScanlineEffect_Stop();
        ResetTempTileDataBuffers();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        ResetSpriteData();
        // Only the party's own icon palettes: loading all eight left no sprite
        // palette slots for the grayscale copies or the category icon.
        for (i = 0; i < PARTY_SIZE; i++)
        {
            enum Species species = GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES);
            if (species != SPECIES_NONE)
                LoadMonIconPalette(species);
        }
        ResetTasks();
        ClearScheduledBgCopiesToVram();
        if (sIsTMMachine)
            BuyMenuLoadTMCursor();
        sShopData = AllocZeroed(sizeof(struct ShopData));
        sShopData->scrollIndicatorsTaskId = TASK_NONE;
        sShopData->itemSpriteIds[0] = SPRITE_NONE;
        sShopData->itemSpriteIds[1] = SPRITE_NONE;
        sShopData->cursorSpriteId = SPRITE_NONE;
        for (i = 0; i < PARTY_SIZE; i++)
            sTMPartyIconSpriteIds[i] = SPRITE_NONE;
        sTMCategoryIconSpriteId = SPRITE_NONE;
        sTMInfoShown = FALSE;
        // The sheet and the greyscale copies are loaded again on the next TM
        // view: this reset the sprite palette table, and ResetSpriteData above
        // cleared the tile ranges, so the machine's tags are gone either way.
        sTMCategoryIconGfxLoaded = FALSE;
        for (i = 0; i < TM_GREY_PAL_COUNT; i++)
            sTMGreyPaletteLoaded[i] = FALSE;
        if (sMartInfo.martType == MART_TYPE_NORMAL)
            TryBuildDynamicShopItemList(&sMartInfo.itemList, &sMartInfo.itemCount);
        BuyMenuBuildListMenuTemplate();
        // The field may have left a BG tilemap buffer behind in
        // gWindowBgTilemapBuffers. ResetBgs() (called by BuyMenuInitBgs) does not
        // clear that array, so AddWindow() would reuse - and later double-free -
        // that stale pointer. Release it here (only if it is still a live heap
        // block) and let the shop allocate its own.
        {
            u8 bg;
            for (bg = 0; bg < NUM_BACKGROUNDS; bg++)
            {
                void *buf = gWindowBgTilemapBuffers[bg];
                if (buf == NULL)
                    continue;
                // DummyWindowBgTilemap (a ROM pointer) means bg.c owns the
                // buffer: leave it alone. A live heap block is released. Anything
                // else (e.g. a stale/garbage pointer) is discarded without free.
                if ((u32)buf >= (u32)gHeap && (u32)buf < (u32)gHeap + HEAP_SIZE)
                {
                    Free(buf);
                    gWindowBgTilemapBuffers[bg] = NULL;
                }
                else if ((u32)buf < 0x08000000 || (u32)buf >= 0x0A000000)
                {
                    // Not a heap block and not a ROM sentinel: garbage.
                    gWindowBgTilemapBuffers[bg] = NULL;
                }
            }
        }
        BuyMenuInitBgs();
        FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, 0x20, 0x20);
        FillBgTilemapBufferRect_Palette0(1, 0, 0, 0, 0x20, 0x20);
        FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 0x20, 0x20);
        FillBgTilemapBufferRect_Palette0(3, 0, 0, 0, 0x20, 0x20);
        BuyMenuInitWindows();
        BuyMenuDecompressBgGraphics();
        gMain.state++;
        break;
    case 1:
        if (!FreeTempTileDataBuffersIfPossible())
            gMain.state++;
        break;
    default:
        BuyMenuDrawGraphics();
        BuyMenuAddScrollIndicatorArrows();
        taskId = CreateTask(Task_BuyMenu, 8);
        gTasks[taskId].tListTaskId = ListMenuInit(&gMultiuseListMenuTemplate, 0, 0);
        // ListMenuInit paints the rows into the window buffer but never uploads it.
        CopyWindowToVram(WIN_ITEM_LIST, COPYWIN_GFX);
        if (sIsTMMachine)
        {
            sShopData->cursorSpriteId = CreateSprite(&sTMCursorSpriteTemplate, 0, 0, 0);
            // x2/y2 make x/y the sprite's top-left corner, as with the list menu's
            // own cursor sprites.
            gSprites[sShopData->cursorSpriteId].x2 = 4;
            gSprites[sShopData->cursorSpriteId].y2 = 4;
            BuyMenuUpdateSelectionCursor(taskId);
        }
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        SetVBlankCallback(VBlankCB_BuyMenu);
        SetMainCallback2(CB2_BuyMenu);
        break;
    }
}

static void BuyMenuFreeMemory(void)
{
    // The list's scroll arrows keep a pointer to sShopData->scrollOffset for as
    // long as their task lives. A mart's list never scrolls past its eight rows,
    // so it never creates them; the machine sells 100 TMs in five, so it does -
    // and freeing sShopData underneath them left that pointer dangling to the
    // heap. The arrows then wrote what they read there into the BG tilemap every
    // frame after the field came back, which is the black screen and the stall
    // on leaving the machine. A plain mart never reaches this.
    BuyMenuRemoveScrollIndicatorArrows();

    // Leaving hands the screen back to the field, and that transition plus the
    // next CB2_InitBuyMenu (FreeAllSpritePalettes, ResetSpriteData) reset the
    // sprite tile ranges, the sprite palette tags and the scheduled BG copies.
    // So the teardown destroys the panel's sprites and writes nothing else:
    // freeing the sheets and palette tags by tag here, clearing the panel's
    // windows and scheduling BG0's copy - which, one line after this freed
    // sShopData, queued a DMA of the map's tilemap buffer out of freed heap -
    // were the only exit-time writes into that bookkeeping a plain mart never
    // makes, and the game still left the machine into a jump to garbage with
    // mGBA's unimplemented BIOS call warning.
    sTMInfoShown = FALSE;
    BuyMenuDestroyTMIconSprites();

    if (sShopData->cursorSpriteId != SPRITE_NONE)
        DestroySprite(&gSprites[sShopData->cursorSpriteId]);

    if (sMartInfo.martType == MART_TYPE_NORMAL)
        TryFreeDynamicShopItemList(&sMartInfo.itemList);

    // The rest of this frame's CB2_BuyMenu still runs
    // DoScheduledBgTilemapCopiesToVram, and a copy queued from one of the
    // buffers below would DMA it out of freed heap after Free() has run.
    ClearScheduledBgCopiesToVram();

    Free(sShopData);
    Free(sListMenuItems);
    Free(sItemNames);
    FreeAllWindowBuffers();
}

static void BuyMenuBuildListMenuTemplate(void)
{
    u16 i;
    u8 maxItemsShown = sIsTMMachine ? MAX_ITEMS_SHOWN_TM : MAX_ITEMS_SHOWN;

    sListMenuItems = Alloc((sMartInfo.itemCount + 1) * sizeof(*sListMenuItems));
    sItemNames = Alloc((sMartInfo.itemCount + 1) * sizeof(*sItemNames));
    for (i = 0; i < sMartInfo.itemCount; i++)
        BuyMenuSetListEntry(&sListMenuItems[i], sMartInfo.itemList[i], sItemNames[i]);

    StringCopy(sItemNames[i], gText_Cancel2);
    sListMenuItems[i].name = sItemNames[i];
    sListMenuItems[i].id = LIST_CANCEL;

    gMultiuseListMenuTemplate = sShopBuyMenuListTemplate;
    gMultiuseListMenuTemplate.items = sListMenuItems;
    gMultiuseListMenuTemplate.totalItems = sMartInfo.itemCount + 1;
    if (gMultiuseListMenuTemplate.totalItems > maxItemsShown)
        gMultiuseListMenuTemplate.maxShowed = maxItemsShown;
    else
        gMultiuseListMenuTemplate.maxShowed = gMultiuseListMenuTemplate.totalItems;

    // The list menu clears the window and paints entry backgrounds with fillValue,
    // so the machine's white box has to be set here; with 0 the rows stay
    // transparent and the black text lands on the mart scenery.
    if (sIsTMMachine)
        gMultiuseListMenuTemplate.fillValue = 1;
    // The machine marks the selection with its own arrow sprite; a normal mart
    // still uses the list menu's black arrow and the column it frees up.
    else
    {
        gMultiuseListMenuTemplate.item_X = 8;
        gMultiuseListMenuTemplate.cursorKind = CURSOR_BLACK_ARROW;
    }

    sShopData->itemsShowed = gMultiuseListMenuTemplate.maxShowed;
}

static void BuyMenuSetListEntry(struct ListMenuItem *menuItem, enum Item item, u8 *name)
{
    if (sMartInfo.martType == MART_TYPE_NORMAL)
        CopyItemName(item, name);
    else
        StringCopy(name, gDecorations[item].name);

    menuItem->name = name;
    menuItem->id = item;
}

static void BuyMenuPrintItemDescriptionAndShowItemIcon(s32 item, bool8 onInit, struct ListMenu *list)
{
    const u8 *description;
    bool32 isTM = (item != LIST_CANCEL && sMartInfo.martType == MART_TYPE_NORMAL
                && GetItemPocket(item) == POCKET_TM_HM);

    if (onInit != TRUE)
        PlaySE(SE_SELECT);

    // No icon for TMs: swapping the disc's palette in and out of the sprite
    // palette table kept clobbering the party icons' greyed-out palettes.
    if (isTM)
    {
        BuyMenuRemoveItemIcon(item, sShopData->iconSlot);
        BuyMenuRemoveItemIcon(item, sShopData->iconSlot ^ 1);
    }
    else
    {
        if (item != LIST_CANCEL)
            BuyMenuAddItemIcon(item, sShopData->iconSlot);
        else
            BuyMenuAddItemIcon(ITEM_LIST_END, sShopData->iconSlot);

        BuyMenuRemoveItemIcon(item, sShopData->iconSlot ^ 1);
        sShopData->iconSlot ^= 1;
    }

    if (item != LIST_CANCEL)
    {
        if (sMartInfo.martType == MART_TYPE_NORMAL)
            description = GetItemDescription(item);
        else
            description = gDecorations[item].description;
    }
    else
    {
        description = gText_QuitShopping;
    }

    // TMs get a panel with the party's compatibility and the move's stats.
    if (isTM && ItemIdToBattleMoveId(item) != MOVE_NONE)
    {
        BuyMenuShowTMInfo(item);
    }
    else
    {
        BuyMenuHideTMInfo();
        // Everything else keeps the vanilla panel: no frame, no fill, the text
        // is drawn straight onto the white box in the background.
        PutWindowTilemap(WIN_ITEM_DESCRIPTION);
        FillWindowPixelBuffer(WIN_ITEM_DESCRIPTION, PIXEL_FILL(0));
        BuyMenuPrint(WIN_ITEM_DESCRIPTION, description, 3, 1, 0, COLORID_NORMAL);
        ScheduleBgCopyTilemapToVram(0);
    }
}

// The move panel is one box across the bottom strip: stats on the left, the
// wrapped summary on the right. One window gives the summary the whole
// remaining width and room for three lines of the small font.
static void BuyMenuDrawTMInfoFrame(void)
{
    // The box borrows two free high indices of the standard menu palette (14 for
    // the white fill, 9 for the black text) instead of the window frame palette,
    // whose high indices are used by some window frame graphics.
    static const u16 sBarWhite = RGB(31, 31, 31);
    static const u16 sBarBlack = RGB(0, 0, 0);

    LoadPalette(&sBarWhite, BG_PLTT_ID(15) + 14, PLTT_SIZEOF(1));
    LoadPalette(&sBarBlack, BG_PLTT_ID(15) + 9, PLTT_SIZEOF(1));

    // The vanilla description window sits in this strip too, but the box covers
    // its whole tilemap. Do not clear its frame area: that window is one row
    // higher than the box, so the clear would also wipe the party box's bottom
    // frame row at row 12.
    ClearWindowTilemap(WIN_ITEM_DESCRIPTION);

    PutWindowTilemap(WIN_TM_INFO);
    DrawStdFrameWithCustomTileAndPalette(WIN_TM_INFO, FALSE, 1, 13);
    FillWindowPixelBuffer(WIN_TM_INFO, PIXEL_FILL(14)); // White
}

// The window text printer only breaks lines at explicit breaks, and the move
// descriptions are written for the two-line battle text box (hard \n and short
// lines). Reflow them at word boundaries onto the bar's full width instead.
static u8 sTMDescription[0x100];

static void WrapTMDescription(const u8 *src, u8 *dest, u32 width)
{
    u8 word[0x20];
    u8 *line = dest;
    u8 *dst = dest;
    u32 wordLen;

    *dst = EOS;
    while (*src != EOS)
    {
        while (*src == CHAR_SPACE || *src == CHAR_NEWLINE)
            src++;

        wordLen = 0;
        while (*src != EOS && *src != CHAR_SPACE && *src != CHAR_NEWLINE
               && wordLen < ARRAY_COUNT(word) - 1)
            word[wordLen++] = *src++;
        word[wordLen] = EOS;

        if (wordLen == 0)
            break;

        // Try the word on the current line first; if it no longer fits, back
        // the separator off into a line break. A lone word is always kept.
        if (dst != line)
        {
            *dst = CHAR_SPACE;
            StringCopy(dst + 1, word);
            if ((u32)GetStringWidth(FONT_SMALL, line, 0) <= width)
            {
                dst += wordLen + 1;
                continue;
            }

            *dst++ = CHAR_NEWLINE;
            line = dst;
        }

        StringCopy(dst, word);
        dst += wordLen;
    }
}

// A mon that cannot learn the highlighted move is drawn with a desaturated copy
// of its own icon palette, so it reads as greyed out but keeps its shape.
// Species share icon palettes, so one copy per palette covers the party and
// keeps the sprite palette table from running out of slots. The icons stay for
// the whole time the panel is up; only this swap follows the cursor.
static void BuyMenuSetTMIconPalette(u8 partyIndex, enum Move move)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][partyIndex];
    enum Species species;
    u8 palIndex;
    u8 palSlot;

    if (sTMPartyIconSpriteIds[partyIndex] == SPRITE_NONE)
        return;

    species = GetMonData(mon, MON_DATA_SPECIES);
    palIndex = GetMonIconPaletteIndexFromSpecies(species);

    if (CanLearnTeachableMove(species, move))
    {
        // Back to the mon's own palette, for a mon the previous TM greyed out.
        palSlot = IndexOfSpritePaletteTag(gMonIconPaletteTable[palIndex].tag);
    }
    else
    {
        if (!sTMGreyPaletteLoaded[palIndex])
        {
            struct SpritePalette palette;

            CpuCopy16(gMonIconPaletteTable[palIndex].data, sTMGreyPaletteData[palIndex], PLTT_SIZE_4BPP);
            TintPalette_GrayScale2(sTMGreyPaletteData[palIndex], 16);
            palette.data = sTMGreyPaletteData[palIndex];
            palette.tag = TAG_TM_GREY_PAL_BASE + palIndex;
            if (LoadSpritePalette(&palette) != 0xFF)
                sTMGreyPaletteLoaded[palIndex] = TRUE;
        }

        // If the sprite palette table is full, keep the icon in colour rather
        // than pointing it at an invalid slot.
        palSlot = sTMGreyPaletteLoaded[palIndex] ? IndexOfSpritePaletteTag(TAG_TM_GREY_PAL_BASE + palIndex) : 0xFF;
    }

    if (palSlot != 0xFF)
        gSprites[sTMPartyIconSpriteIds[partyIndex]].oam.paletteNum = palSlot;
}

static void BuyMenuShowTMInfo(enum Item item)
{
    enum Move move = ItemIdToBattleMoveId(item);
    u8 text[64];
    u8 *ptr;
    u8 i;

    // The party box, its icons and the category icon are the panel, not the
    // cursor: they come up with it and go with it in BuyMenuHideTMInfo. Rebuilding
    // them on every cursor move destroyed and re-created seven sprites,
    // re-decompressed six icon sheets and re-uploaded the box's 84 tiles plus a
    // whole BG0 tilemap mid-frame. That is several KB of the 40 KiB a VBlank can
    // spend, and on the moves that ran over that budget the strip showed its
    // cleared cells for a frame - the flashing every couple of lines scrolled.
    if (!sTMInfoShown)
    {
        sTMInfoShown = TRUE;

        PutWindowTilemap(WIN_TM_PARTY);
        DrawStdFrameWithCustomTileAndPalette(WIN_TM_PARTY, FALSE, 1, 13);
        // The window is the interior: fill all of it white (the draw call above
        // leaves colour 1 there), then upload both its tilemap and its tile data.
        FillWindowPixelBuffer(WIN_TM_PARTY, PIXEL_FILL(14));
        CopyWindowToVram(WIN_TM_PARTY, COPYWIN_FULL);

        for (i = 0; i < PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
            enum Species species = GetMonData(mon, MON_DATA_SPECIES);
            u32 personality;
            u8 spriteId;

            if (species == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
                continue;

            personality = GetMonData(mon, MON_DATA_PERSONALITY);
            // Sprites are placed by their centre; the window spans x 8..104, y 40..96.
            // The rows sit 30px apart so the pair stays inside the box: the lower
            // row's cell ends exactly on the box's bottom edge.
            spriteId = CreateMonIcon(species, SpriteCallbackDummy,
                                     24 + (i % 3) * 32, 50 + (i / 3) * 30, 1, personality);
            // A full sprite table returns MAX_SPRITES, and that slot must not be
            // handed to BuyMenuDestroyTMIconSprites as if it were a live icon.
            if (spriteId == MAX_SPRITES)
            {
                sTMPartyIconSpriteIds[i] = SPRITE_NONE;
                continue;
            }
            sTMPartyIconSpriteIds[i] = spriteId;
            // The shop BGs run at priority 0; equal priority puts the OBJ in front.
            gSprites[spriteId].oam.priority = 0;
        }

        // Damage category as the physical/special/status icon, the same sprite the
        // move summary and the battle FIGHT menu use.
        if (!sTMCategoryIconGfxLoaded)
        {
            LoadCompressedSpriteSheet(&gSpriteSheet_CategoryIcons);
            LoadSpritePalette(&gSpritePal_CategoryIcons);
            sTMCategoryIconGfxLoaded = TRUE;
        }
        sTMCategoryIconSpriteId = CreateSprite(&gSpriteTemplate_CategoryIcons, 16, 120, 0);
        // Same as the party icons: a full sprite table returns MAX_SPRITES, which
        // is not a sprite to start an animation on.
        if (sTMCategoryIconSpriteId == MAX_SPRITES)
            sTMCategoryIconSpriteId = SPRITE_NONE;
    }

    // Which mons cannot learn the highlighted move changes with every TM, so
    // only the icons' palettes are swapped - the sprites themselves stay.
    for (i = 0; i < PARTY_SIZE; i++)
        BuyMenuSetTMIconPalette(i, move);
    if (sTMCategoryIconSpriteId != SPRITE_NONE)
    {
        switch (GetMoveCategory(move))
        {
        case DAMAGE_CATEGORY_PHYSICAL:
            StartSpriteAnim(&gSprites[sTMCategoryIconSpriteId], 1);
            break;
        case DAMAGE_CATEGORY_SPECIAL:
            StartSpriteAnim(&gSprites[sTMCategoryIconSpriteId], 2);
            break;
        default:
            StartSpriteAnim(&gSprites[sTMCategoryIconSpriteId], 3);
            break;
        }
        gSprites[sTMCategoryIconSpriteId].oam.priority = 0;
    }

    BuyMenuDrawTMInfoFrame();

    // The type tag, the same menu info chip the bag's TM panel draws, so both panels
    // name the type the same way with menu_info2's own colours. The chip needs a
    // window on palette 12, the one the bag loads menu_info2 into: in a shop palette
    // 12 holds gShopMenu_Pal (the menu panel's colours), but that is only loaded by
    // BuyMenuDecompressBgGraphics, which the machine skips, and neither tileset of a
    // mart interior uses palette 12 - the type tag is the only thing that needs it.
    ListMenuLoadStdPalAt(BG_PLTT_ID(12), 1);
    PutWindowTilemap(WIN_TM_TYPE);
    FillWindowPixelBuffer(WIN_TM_TYPE, PIXEL_FILL(15)); // White, like the box behind it
    BlitMenuInfoIcon(WIN_TM_TYPE, GetMoveType(move) + 1, TM_TYPE_CHIP_X, TM_TYPE_CHIP_Y);
    CopyWindowToVram(WIN_TM_TYPE, COPYWIN_FULL);

    // Every string renders into the window's pixel buffer with TEXT_SKIP_DRAW and
    // not one of them uploads on its own: the single CopyWindowToVram at the end
    // is the only request for this window, so the tilemap and the tile data it
    // points at always land in the same VBlank. At speed 0 each print queued a
    // full 28x5 tile upload (~22 KB per cursor move), which pushed that final
    // request past the 40 KiB VBlank budget and let the strip's cleared cells
    // show for a frame now and then.

    // PP rides the top line past the type tag; PWR and ACC take the line under
    // it, ACC pushed to its own column. The damage category is the icon sprite.
    ptr = StringCopy(text, COMPOUND_STRING("PP "));
    ptr = ConvertIntToDecimalStringN(ptr, GetMovePP(move), STR_CONV_MODE_LEFT_ALIGN, 2);
    *ptr = EOS;
    AddTextPrinterParameterized4(WIN_TM_INFO, FONT_NARROW, 64, 4, 0, 0,
                                 sShopBuyMenuTextColors[COLORID_TM_BAR], TEXT_SKIP_DRAW, text);

    ptr = StringCopy(text, COMPOUND_STRING("PWR "));
    if (GetMovePower(move) == 0)
        ptr = StringCopy(ptr, COMPOUND_STRING("--"));
    else
        ptr = ConvertIntToDecimalStringN(ptr, GetMovePower(move), STR_CONV_MODE_LEFT_ALIGN, 3);
    *ptr = EOS;
    AddTextPrinterParameterized4(WIN_TM_INFO, FONT_NARROW, 4, 18, 0, 0,
                                 sShopBuyMenuTextColors[COLORID_TM_BAR], TEXT_SKIP_DRAW, text);

    ptr = StringCopy(text, COMPOUND_STRING("ACC "));
    if (GetMoveAccuracy(move) == 0)
        ptr = StringCopy(ptr, COMPOUND_STRING("--"));
    else
        ptr = ConvertIntToDecimalStringN(ptr, GetMoveAccuracy(move), STR_CONV_MODE_LEFT_ALIGN, 3);
    *ptr = EOS;
    AddTextPrinterParameterized4(WIN_TM_INFO, FONT_NARROW, 48, 18, 0, 0,
                                 sShopBuyMenuTextColors[COLORID_TM_BAR], TEXT_SKIP_DRAW, text);

    // The box is 28 tiles, a 224px buffer whose last 8px are the right frame, so
    // the summary runs from x=104 to 216. Measuring 124 here ended at 228, past
    // the buffer, which clipped the last letter of the first line. FONT_SMALL is
    // 12px tall, so three lines fill the box's 40px interior; FONT_NORMAL is 16px
    // and would only fit two, cutting most move texts off.
    // y=0 is the box's inner top, which is also the top of the 16x16 category icon
    // (centre y=120, so it spans 112-127).
    WrapTMDescription(GetMoveDescription(move), sTMDescription, 112);
    AddTextPrinterParameterized4(WIN_TM_INFO, FONT_SMALL, 104, 0, 0, 0,
                                 sShopBuyMenuTextColors[COLORID_TM_BAR], TEXT_SKIP_DRAW, sTMDescription);

    // Tilemap and tile data in one request: scheduled separately they land a
    // frame apart, and the strip showed its cleared cells in between.
    CopyWindowToVram(WIN_TM_INFO, COPYWIN_FULL);
}

// The panel's sprites exist only while it is on screen.
static void BuyMenuDestroyTMIconSprites(void)
{
    u8 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (sTMPartyIconSpriteIds[i] != SPRITE_NONE)
        {
            FreeAndDestroyMonIconSprite(&gSprites[sTMPartyIconSpriteIds[i]]);
            sTMPartyIconSpriteIds[i] = SPRITE_NONE;
        }
    }

    if (sTMCategoryIconSpriteId != SPRITE_NONE)
    {
        DestroySprite(&gSprites[sTMCategoryIconSpriteId]);
        sTMCategoryIconSpriteId = SPRITE_NONE;
    }
}

// Takes the whole panel off the screen, for when the highlight leaves the TMs.
static void BuyMenuHideTMInfo(void)
{
    // Without this check the clear below also runs on every cursor move in a
    // normal mart, and the box's frame area (cols 0-29, rows 13-19) covers the
    // item list's lower rows, which made them vanish as soon as the list scrolled.
    if (!sTMInfoShown)
        return;

    sTMInfoShown = FALSE;
    BuyMenuDestroyTMIconSprites();

    // The type tag's window sits inside the move box, so it goes first.
    ClearWindowTilemap(WIN_TM_TYPE);
    ClearWindowTilemap(WIN_TM_PARTY);
    ClearStdWindowAndFrameToTransparent(WIN_TM_PARTY, FALSE);
    ClearWindowTilemap(WIN_TM_INFO);
    ClearStdWindowAndFrameToTransparent(WIN_TM_INFO, FALSE);
    ScheduleBgCopyTilemapToVram(0);
}

// Which items are one copy only, i.e. shown as Sold Out once the player owns
// one. An important item never needs a second copy, which is the vanilla rule.
// A TM is only in that position while TMs are reusable: the bag copy never
// disappears, so the row is sold out after the first purchase. In a finite run
// the TM is consumed when it teaches its move and the player has to be able to
// buy a replacement, so the row must never sell out.
static bool32 IsItemOneCopyOnly(enum Item itemId)
{
    u32 tmIndex = GetItemTMHMIndex(itemId);

    if (tmIndex != 0 && tmIndex <= NUM_TECHNICAL_MACHINES)
        return IsInfiniteTMsEnabled();

    return GetItemImportance(itemId);
}

static void BuyMenuPrintPriceInList(u8 windowId, u32 itemId, u8 y)
{
    u8 x;

    if (itemId != LIST_CANCEL)
    {
        if (sMartInfo.martType == MART_TYPE_NORMAL)
        {
            ConvertIntToDecimalStringN(
                gStringVar1,
                GetItemPrice(itemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT),
                STR_CONV_MODE_LEFT_ALIGN,
                6);
        }
        else
        {
            ConvertIntToDecimalStringN(
                gStringVar1,
                gDecorations[itemId].price,
                STR_CONV_MODE_LEFT_ALIGN,
                6);
        }

        if (IsItemOneCopyOnly(itemId) && (CheckBagHasItem(itemId, 1) || CheckPCHasItem(itemId, 1)))
            StringCopy(gStringVar4, gText_SoldOut);
        else
            StringExpandPlaceholders(gStringVar4, gText_PokedollarVar1);
        x = GetStringRightAlignXOffset(FONT_NARROW, gStringVar4, 112); // 14 tiles wide
        AddTextPrinterParameterized4(windowId, FONT_NARROW, x, y, 0, 0, sShopBuyMenuTextColors[COLORID_ITEM_LIST], TEXT_SKIP_DRAW, gStringVar4);
    }
}

static void BuyMenuLoadTMCursor(void)
{
    LoadCompressedSpriteSheet(&sTMCursorSpriteSheet);
    LoadSpritePalette(&sTMCursorSpritePalette);
}

// One tile left of the list, so the arrow sits in the gap and its tip ends on the
// name's first pixel, and 3px down the row so the 8px arrow is centred in it.
static void BuyMenuUpdateSelectionCursor(u8 taskId)
{
    u8 y = ListMenuGetYCoordForPrintingArrowCursor(gTasks[taskId].tListTaskId);

    gSprites[sShopData->cursorSpriteId].x = GetWindowAttribute(WIN_ITEM_LIST, WINDOW_TILEMAP_LEFT) * 8 - 8;
    gSprites[sShopData->cursorSpriteId].y = GetWindowAttribute(WIN_ITEM_LIST, WINDOW_TILEMAP_TOP) * 8 + y + 3;
}

static void BuyMenuAddScrollIndicatorArrows(void)
{
    if (sShopData->scrollIndicatorsTaskId == TASK_NONE && sMartInfo.itemCount + 1 > sShopData->itemsShowed)
    {
        sShopData->scrollIndicatorsTaskId = AddScrollIndicatorArrowPairParameterized(
            SCROLL_ARROW_UP,
            172,
            12,
            12 + sShopData->itemsShowed * 16 + 8, // Clears the last row like the top arrow clears the first
            sMartInfo.itemCount - (sShopData->itemsShowed - 1),
            TAG_SCROLL_ARROW,
            TAG_SCROLL_ARROW,
            &sShopData->scrollOffset);
    }
}

static void BuyMenuRemoveScrollIndicatorArrows(void)
{
    if (sShopData->scrollIndicatorsTaskId != TASK_NONE)
    {
        RemoveScrollIndicatorArrowPair(sShopData->scrollIndicatorsTaskId);
        sShopData->scrollIndicatorsTaskId = TASK_NONE;
    }
}

static void BuyMenuAddItemIcon(enum Item item, u8 iconSlot)
{
    u8 spriteId;
    u8 *spriteIdPtr = &sShopData->itemSpriteIds[iconSlot];
    if (*spriteIdPtr != SPRITE_NONE)
        return;

    if (sMartInfo.martType == MART_TYPE_NORMAL || item == ITEM_LIST_END)
    {
        spriteId = AddItemIconSprite(iconSlot + TAG_ITEM_ICON_BASE, iconSlot + TAG_ITEM_ICON_BASE, item);
        if (spriteId != MAX_SPRITES)
        {
            *spriteIdPtr = spriteId;
            gSprites[spriteId].x2 = 24;
            gSprites[spriteId].y2 = 88;
        }
    }
    else
    {
        spriteId = AddDecorationIconObject(item, 20, 84, 1, iconSlot + TAG_ITEM_ICON_BASE, iconSlot + TAG_ITEM_ICON_BASE);
        if (spriteId != MAX_SPRITES)
            *spriteIdPtr = spriteId;
    }
}

static void BuyMenuRemoveItemIcon(enum Item item, u8 iconSlot)
{
    u8 *spriteIdPtr = &sShopData->itemSpriteIds[iconSlot];
    if (*spriteIdPtr == SPRITE_NONE)
        return;

    FreeSpriteTilesByTag(iconSlot + TAG_ITEM_ICON_BASE);
    FreeSpritePaletteByTag(iconSlot + TAG_ITEM_ICON_BASE);
    DestroySprite(&gSprites[*spriteIdPtr]);
    *spriteIdPtr = SPRITE_NONE;
}

static void BuyMenuInitBgs(void)
{
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sShopBuyMenuBgTemplates, ARRAY_COUNT(sShopBuyMenuBgTemplates));
    SetBgTilemapBuffer(1, sShopData->tilemapBuffers[1]);
    SetBgTilemapBuffer(2, sShopData->tilemapBuffers[3]);
    SetBgTilemapBuffer(3, sShopData->tilemapBuffers[2]);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    ShowBg(3);
}

static void BuyMenuDecompressBgGraphics(void)
{
    // The machine's windows sit on the mart's own scenery; only the marts put the
    // shop interface (white boxes, counters, money box) over the map.
    if (sIsTMMachine)
        return;

    DecompressAndCopyTileDataToVram(1, gShopMenu_Gfx, 0x3A0, 0x3E3, 0);
    DecompressDataWithHeaderWram(gShopMenu_Tilemap, sShopData->tilemapBuffers[0]);
    LoadPalette(gShopMenu_Pal, BG_PLTT_ID(SHOP_MENU_PALETTE_ID), PLTT_SIZE_4BPP);
}

// The mart's scenery carried the orange; the machine's only colour comes from the
// window frames, so shift their warm tones to blue. Swapping red and blue keeps
// the ramp's brightness (so dark orange becomes dark blue) and leaves the greys
// and the white/black frame colours alone.
static void BuyMenuRecolorFramesBlue(void)
{
    u16 pal[16];
    u8 i;

    CpuCopy16(gPlttBufferUnfaded + BG_PLTT_ID(13), pal, sizeof(pal));
    for (i = 0; i < ARRAY_COUNT(pal); i++)
    {
        u16 color = pal[i];
        u32 r = color & 0x1F, g = (color >> 5) & 0x1F, b = (color >> 10) & 0x1F;

        pal[i] = RGB(b, g, r);
    }
    LoadPalette(pal, BG_PLTT_ID(13), sizeof(pal));
}

// Palette 15 is the field's text box palette in a normal mart, and that is also
// what supplies the game's default grey text. The machine skips the field, so
// load that palette explicitly: white box, dark grey letters, light grey shadow.
static void BuyMenuLoadTMTextPalette(void)
{
    LoadPalette(GetTextWindowPalette(0), BG_PLTT_ID(15), PLTT_SIZE_4BPP);
}

static void BuyMenuInitWindows(void)
{
    struct WindowTemplate templates[ARRAY_COUNT(sShopBuyMenuWindowTemplates)];

    memcpy(templates, sShopBuyMenuWindowTemplates, sizeof(templates));
    // The machine needs the strip under the list for its move info box, so its
    // list shows five rows instead of the marts' eight.
    if (sIsTMMachine)
    {
        // The machine's list is five rows instead of eight, so every window after
        // it moves up: the two rows the list gives up also pay for the type tag's
        // window (the move box needs its 28 tiles of width to reach the screen's
        // right edge, so there is no room left between it and its neighbours).
        u16 block = 0x0032;

        templates[WIN_ITEM_LIST].height = MAX_ITEMS_SHOWN_TM * 2;
        templates[WIN_ITEM_LIST].baseBlock = block;
        block += 14 * MAX_ITEMS_SHOWN_TM * 2;

        templates[WIN_TM_INFO].baseBlock = block;
        templates[WIN_TM_INFO].width = 28;
        block += 28 * 5;

        templates[WIN_TM_TYPE].baseBlock = block;
        block += 6 * 2;

        templates[WIN_ITEM_DESCRIPTION].baseBlock = block;
        block += 14 * 6;

        templates[WIN_QUANTITY_IN_BAG].baseBlock = block;
        block += 12 * 2;
        templates[WIN_QUANTITY_PRICE].baseBlock = block;
        block += 10 * 2;
        templates[WIN_MESSAGE].baseBlock = block;
        block += 27 * 4;

        templates[WIN_TM_PARTY].baseBlock = block;
    }

    InitWindows(templates);
    DeactivateAllTextPrinters();
    LoadUserWindowBorderGfx(WIN_MONEY, 1, BG_PLTT_ID(13));
    if (sIsTMMachine)
    {
        BuyMenuRecolorFramesBlue();
        BuyMenuLoadTMTextPalette();
    }
    LoadMessageBoxGfx(WIN_MONEY, 0xA, BG_PLTT_ID(14));
    PutWindowTilemap(WIN_MONEY);
    PutWindowTilemap(WIN_ITEM_LIST);
    PutWindowTilemap(WIN_ITEM_DESCRIPTION);
}

static void BuyMenuPrint(u8 windowId, const u8 *text, u8 x, u8 y, s8 speed, u8 colorSet)
{
    AddTextPrinterParameterized4(windowId, FONT_NORMAL, x, y, 0, 0, sShopBuyMenuTextColors[colorSet], speed, text);
}

static void BuyMenuDisplayMessage(u8 taskId, const u8 *text, TaskFunc callback)
{
    DisplayMessageAndContinueTask(taskId, WIN_MESSAGE, 10, 14, FONT_NORMAL, GetPlayerTextSpeedDelay(), text, callback);
    ScheduleBgCopyTilemapToVram(0);
}

static void BuyMenuDrawGraphics(void)
{
    BuyMenuDrawMapGraphics();

    if (sIsTMMachine)
    {
        // No shop interface behind the machine: the mart scenery is the whole
        // background, so the list carries its own frame and light interior.
        DrawStdFrameWithCustomTileAndPalette(WIN_ITEM_LIST, FALSE, 1, 13);
        FillWindowPixelBuffer(WIN_ITEM_LIST, PIXEL_FILL(1));
        CopyWindowToVram(WIN_ITEM_LIST, COPYWIN_FULL);
    }
    else
    {
        BuyMenuCopyMenuBgToBg1TilemapBuffer();
    }

    AddMoneyLabelObject(19, 11);
    PrintMoneyAmountInMoneyBoxWithBorder(WIN_MONEY, 1, 13, GetMoney(&gSaveBlock1Ptr->money));
    ScheduleBgCopyTilemapToVram(0);
    ScheduleBgCopyTilemapToVram(1);
    ScheduleBgCopyTilemapToVram(2);
    ScheduleBgCopyTilemapToVram(3);
}

static void BuyMenuDrawMapGraphics(void)
{
    BuyMenuCollectObjectEventData();
    BuyMenuDrawObjectEvents();
    BuyMenuDrawMapBg();
}

static void BuyMenuDrawMapBg(void)
{
    s16 i, j;
    s16 x, y;
    const struct MapLayout *mapLayout;
    u16 metatile;
    u16 numMetatilesInPrimary;
    u8 metatileLayerType;

    mapLayout = gMapHeader.mapLayout;
    numMetatilesInPrimary = GetNumMetatilesInPrimary(mapLayout);
    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    x -= 4;
    y -= 4;

    for (j = 0; j < 10; j++)
    {
        for (i = 0; i < 15; i++)
        {
            metatile = MapGridGetMetatileIdAt(x + i, y + j);
            if (BuyMenuCheckForOverlapWithMenuBg(i, j) == TRUE)
                metatileLayerType = MapGridGetMetatileLayerTypeAt(x + i, y + j);
            else
                metatileLayerType = METATILE_LAYER_TYPE_COVERED;

            if (metatile < numMetatilesInPrimary)
                BuyMenuDrawMapMetatile(i, j, mapLayout->primaryTileset->metatiles + metatile * NUM_TILES_PER_METATILE, metatileLayerType);
            else
                BuyMenuDrawMapMetatile(i, j, mapLayout->secondaryTileset->metatiles + ((metatile - numMetatilesInPrimary) * NUM_TILES_PER_METATILE), metatileLayerType);
        }
    }
}

static void BuyMenuDrawMapMetatile(s16 x, s16 y, const u16 *src, u8 metatileLayerType)
{
    u16 offset1 = x * 2;
    u16 offset2 = y * 64;

    switch (metatileLayerType)
    {
    case METATILE_LAYER_TYPE_NORMAL:
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[3], offset1, offset2, src);
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[1], offset1, offset2, src + 4);
        break;
    case METATILE_LAYER_TYPE_COVERED:
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[2], offset1, offset2, src);
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[3], offset1, offset2, src + 4);
        break;
    case METATILE_LAYER_TYPE_SPLIT:
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[2], offset1, offset2, src);
        BuyMenuDrawMapMetatileLayer(sShopData->tilemapBuffers[1], offset1, offset2, src + 4);
        break;
    }
}

static void BuyMenuDrawMapMetatileLayer(u16 *dest, s16 offset1, s16 offset2, const u16 *src)
{
    // This function draws a whole 2x2 metatile.
    dest[offset1 + offset2] = src[0]; // top left
    dest[offset1 + offset2 + 1] = src[1]; // top right
    dest[offset1 + offset2 + 32] = src[2]; // bottom left
    dest[offset1 + offset2 + 33] = src[3]; // bottom right
}

static void BuyMenuCollectObjectEventData(void)
{
    s16 facingX;
    s16 facingY;
    u8 y;
    u8 x;
    u8 numObjects = 0;

    GetXYCoordsOneStepInFrontOfPlayer(&facingX, &facingY);

    for (y = 0; y < OBJECT_EVENTS_COUNT; y++)
        sShopData->viewportObjects[y][OBJ_EVENT_ID] = OBJECT_EVENTS_COUNT;

    for (y = 0; y < 5; y++)
    {
        for (x = 0; x < 7; x++)
        {
            u8 objEventId = GetObjectEventIdByXY(facingX - 4 + x, facingY - 2 + y);

            // skip if invalid or an overworld Pokémon that is not following the player
            if (objEventId != OBJECT_EVENTS_COUNT && !(gObjectEvents[objEventId].active && gObjectEvents[objEventId].graphicsId & OBJ_EVENT_MON && gObjectEvents[objEventId].localId != OBJ_EVENT_ID_FOLLOWER))
            {
                sShopData->viewportObjects[numObjects][OBJ_EVENT_ID] = objEventId;
                sShopData->viewportObjects[numObjects][X_COORD] = x;
                sShopData->viewportObjects[numObjects][Y_COORD] = y;
                sShopData->viewportObjects[numObjects][LAYER_TYPE] = MapGridGetMetatileLayerTypeAt(facingX - 4 + x, facingY - 2 + y);

                switch (gObjectEvents[objEventId].facingDirection)
                {
                case DIR_SOUTH:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_SOUTH;
                    break;
                case DIR_NORTH:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_NORTH;
                    break;
                case DIR_WEST:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_WEST;
                    break;
                case DIR_EAST:
                default:
                    sShopData->viewportObjects[numObjects][ANIM_NUM] = ANIM_STD_FACE_EAST;
                    break;
                }
                numObjects++;
            }
        }
    }
}

static void BuyMenuDrawObjectEvents(void)
{
    u8 i;
    u8 spriteId;
    const struct ObjectEventGraphicsInfo *graphicsInfo;
    u8 weatherTemp = gWeatherPtr->palProcessingState;

    // This function runs during fadeout, so the weather palette processing state must be temporarily changed,
    // so that time-blending will work properly
    if (weatherTemp == WEATHER_PAL_STATE_SCREEN_FADING_OUT)
        gWeatherPtr->palProcessingState = WEATHER_PAL_STATE_IDLE;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        if (sShopData->viewportObjects[i][OBJ_EVENT_ID] == OBJECT_EVENTS_COUNT)
            continue;

        graphicsInfo = GetObjectEventGraphicsInfo(gObjectEvents[sShopData->viewportObjects[i][OBJ_EVENT_ID]].graphicsId);

        spriteId = CreateObjectGraphicsSprite(
            gObjectEvents[sShopData->viewportObjects[i][OBJ_EVENT_ID]].graphicsId,
            SpriteCallbackDummy,
            (u16)sShopData->viewportObjects[i][X_COORD] * 16 + 8,
            (u16)sShopData->viewportObjects[i][Y_COORD] * 16 + 48 - graphicsInfo->height / 2,
            2);

        if (BuyMenuCheckIfObjectEventOverlapsMenuBg(sShopData->viewportObjects[i]) == TRUE)
        {
            gSprites[spriteId].subspriteTableNum = 4;
            gSprites[spriteId].subspriteMode = SUBSPRITES_ON;
        }

        StartSpriteAnim(&gSprites[spriteId], sShopData->viewportObjects[i][ANIM_NUM]);
    }

    gWeatherPtr->palProcessingState = weatherTemp; // restore weather state
    CpuFastCopy(gPlttBufferFaded + 16*16, gPlttBufferUnfaded + 16*16, PLTT_BUFFER_SIZE);
}

static bool8 BuyMenuCheckIfObjectEventOverlapsMenuBg(s16 *object)
{
    if (!BuyMenuCheckForOverlapWithMenuBg(object[X_COORD], object[Y_COORD] + 2) && object[LAYER_TYPE] != METATILE_LAYER_TYPE_COVERED)
        return TRUE;
    else
        return FALSE;
}

static void BuyMenuCopyMenuBgToBg1TilemapBuffer(void)
{
    s16 i;
    u16 *dest = sShopData->tilemapBuffers[1];
    const u16 *src = sShopData->tilemapBuffers[0];

    for (i = 0; i < 1024; i++)
    {
        if (src[i] != 0)
            dest[i] = src[i] + ((SHOP_MENU_PALETTE_ID << 12) | 0x3E3);
    }
}

static bool8 BuyMenuCheckForOverlapWithMenuBg(int x, int y)
{
    const u16 *metatile = sShopData->tilemapBuffers[0];
    int offset1 = x * 2;
    int offset2 = y * 64;

    if (metatile[offset2 + offset1] == 0 &&
        metatile[offset2 + offset1 + 32] == 0 &&
        metatile[offset2 + offset1 + 1] == 0 &&
        metatile[offset2 + offset1 + 33] == 0)
        return TRUE;

    return FALSE;
}

static void Task_BuyMenu(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (!gPaletteFade.active)
    {
        s32 itemId = ListMenu_ProcessInput(tListTaskId);

        ListMenuGetScrollAndRow(tListTaskId, &sShopData->scrollOffset, &sShopData->selectedRow);

        if (sIsTMMachine)
            BuyMenuUpdateSelectionCursor(taskId);

        switch (itemId)
        {
        case LIST_NOTHING_CHOSEN:
            break;
        case LIST_CANCEL:
            // Leaving the machine logs off like the PC does.
            PlaySE(sIsTMMachine ? SE_PC_OFF : SE_SELECT);
            ExitBuyMenu(taskId);
            break;
        default:
            PlaySE(SE_SELECT);
            tItemId = itemId;
            ClearWindowTilemap(WIN_ITEM_DESCRIPTION);
            BuyMenuHideTMInfo();
            BuyMenuRemoveScrollIndicatorArrows();

            if (sMartInfo.martType == MART_TYPE_NORMAL)
                sShopData->totalCost = (GetItemPrice(itemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT));
            else
                sShopData->totalCost = gDecorations[itemId].price;

            if (IsItemOneCopyOnly(itemId) && (CheckBagHasItem(itemId, 1) || CheckPCHasItem(itemId, 1)))
                BuyMenuDisplayMessage(taskId, gText_ThatItemIsSoldOut, BuyMenuReturnToItemList);
            else if (!IsEnoughMoney(&gSaveBlock1Ptr->money, sShopData->totalCost))
            {
                BuyMenuDisplayMessage(taskId, gText_YouDontHaveMoney, BuyMenuReturnToItemList);
            }
            else
            {
                if (sMartInfo.martType == MART_TYPE_NORMAL)
                {
                    CopyItemName(itemId, gStringVar1);
                    if (GetItemImportance(itemId))
                    {
                        ConvertIntToDecimalStringN(gStringVar2, sShopData->totalCost, STR_CONV_MODE_LEFT_ALIGN, 6);
                        StringExpandPlaceholders(gStringVar4, gText_YouWantedVar1ThatllBeVar2);
                        tItemCount = 1;
                        sShopData->totalCost = (GetItemPrice(tItemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT)) * tItemCount;
                        BuyMenuDisplayMessage(taskId, gStringVar4, BuyMenuConfirmPurchase);
                    }
                    else if (GetItemPocket(itemId) == POCKET_TM_HM)
                    {
                        StringCopy(gStringVar2, GetMoveName(ItemIdToBattleMoveId(itemId)));
                        BuyMenuDisplayMessage(taskId, gText_Var1CertainlyHowMany2, Task_BuyHowManyDialogueInit);
                    }
                    else
                    {
                        BuyMenuDisplayMessage(taskId, gText_Var1CertainlyHowMany, Task_BuyHowManyDialogueInit);
                    }
                }
                else
                {
                    StringCopy(gStringVar1, gDecorations[itemId].name);
                    ConvertIntToDecimalStringN(gStringVar2, sShopData->totalCost, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);

                    if (sMartInfo.martType == MART_TYPE_DECOR)
                        StringExpandPlaceholders(gStringVar4, gText_Var1IsItThatllBeVar2);
                    else // MART_TYPE_DECOR2
                        StringExpandPlaceholders(gStringVar4, gText_YouWantedVar1ThatllBeVar2);

                    BuyMenuDisplayMessage(taskId, gStringVar4, BuyMenuConfirmPurchase);
                }
            }
            break;
        }
    }
}

static void Task_BuyHowManyDialogueInit(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    u16 quantityInBag = CountTotalItemQuantityInBag(tItemId);
    u16 maxQuantity;

    DrawStdFrameWithCustomTileAndPalette(WIN_QUANTITY_IN_BAG, FALSE, 1, 13);
    ConvertIntToDecimalStringN(gStringVar1, quantityInBag, STR_CONV_MODE_RIGHT_ALIGN, MAX_ITEM_DIGITS + 1);
    StringExpandPlaceholders(gStringVar4, gText_InBagVar1);
    BuyMenuPrint(WIN_QUANTITY_IN_BAG, gStringVar4, 0, 1, 0, COLORID_NORMAL);
    tItemCount = 1;
    DrawStdFrameWithCustomTileAndPalette(WIN_QUANTITY_PRICE, FALSE, 1, 13);
    BuyMenuPrintItemQuantityAndPrice(taskId);
    ScheduleBgCopyTilemapToVram(0);

    // Avoid division by zero in-case something costs 0 pokedollars.
    if (sShopData->totalCost == 0)
        maxQuantity = MAX_BAG_ITEM_CAPACITY;
    else
        maxQuantity = GetMoney(&gSaveBlock1Ptr->money) / sShopData->totalCost;

    if (maxQuantity > MAX_BAG_ITEM_CAPACITY)
        sShopData->maxQuantity = MAX_BAG_ITEM_CAPACITY;
    else
        sShopData->maxQuantity = maxQuantity;

    gTasks[taskId].func = Task_BuyHowManyDialogueHandleInput;
}

static void Task_BuyHowManyDialogueHandleInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (AdjustQuantityAccordingToDPadInput(&tItemCount, sShopData->maxQuantity) == TRUE)
    {
        sShopData->totalCost = (GetItemPrice(tItemId) >> IsPokeNewsActive(POKENEWS_SLATEPORT)) * tItemCount;
        BuyMenuPrintItemQuantityAndPrice(taskId);
    }
    else
    {
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_PRICE, FALSE);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_IN_BAG, FALSE);
            ClearWindowTilemap(WIN_QUANTITY_PRICE);
            ClearWindowTilemap(WIN_QUANTITY_IN_BAG);
            PutWindowTilemap(WIN_ITEM_LIST);
            CopyItemName(tItemId, gStringVar1);
            ConvertIntToDecimalStringN(gStringVar2, tItemCount, STR_CONV_MODE_LEFT_ALIGN, MAX_ITEM_DIGITS);
            ConvertIntToDecimalStringN(gStringVar3, sShopData->totalCost, STR_CONV_MODE_LEFT_ALIGN, MAX_MONEY_DIGITS);
            BuyMenuDisplayMessage(taskId, gText_Var1AndYouWantedVar2, BuyMenuConfirmPurchase);
        }
        else if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_PRICE, FALSE);
            ClearStdWindowAndFrameToTransparent(WIN_QUANTITY_IN_BAG, FALSE);
            ClearWindowTilemap(WIN_QUANTITY_PRICE);
            ClearWindowTilemap(WIN_QUANTITY_IN_BAG);
            BuyMenuReturnToItemList(taskId);
        }
    }
}

static void BuyMenuConfirmPurchase(u8 taskId)
{
    struct WindowTemplate yesNo = sShopBuyMenuYesNoWindowTemplates;

    // The machine's windows all move up to make room for its move box, so its
    // yes/no box takes the slot after the party box instead of the mart's one.
    if (sIsTMMachine)
        yesNo.baseBlock = 0x0296;

    CreateYesNoMenuWithCallbacks(taskId, &yesNo, 1, 0, 0, 1, 13, &sShopPurchaseYesNoFuncs);
}

// The purchase message sits below the machine's list, so only the selection
// arrow is hidden while it is up; BuyMenuReturnToItemList shows it again.
// Clearing the list's tilemap instead left the empty window cells showing tile
// 0 of BG0's character block over the mart scenery, i.e. black boxes.
static void BuyMenuHideTMCursorForMessage(void)
{
    if (sIsTMMachine && sShopData->cursorSpriteId != SPRITE_NONE)
        gSprites[sShopData->cursorSpriteId].invisible = TRUE;
}

static void BuyMenuTryMakePurchase(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (sIsTMMachine)
        BuyMenuHideTMCursorForMessage();
    else
        PutWindowTilemap(WIN_ITEM_LIST);

    if (sMartInfo.martType == MART_TYPE_NORMAL)
    {
        if (AddBagItem(tItemId, tItemCount) == TRUE)
        {
            GetSetItemObtained(tItemId, FLAG_SET_ITEM_OBTAINED);
            RecordItemPurchase(taskId);
            BuyMenuDisplayMessage(taskId, gText_HereYouGoThankYou, BuyMenuSubtractMoney);
        }
        else
        {
            BuyMenuDisplayMessage(taskId, gText_NoMoreRoomForThis, BuyMenuReturnToItemList);
        }
    }
    else
    {
        if (DecorationAdd(tItemId))
        {
            if (sMartInfo.martType == MART_TYPE_DECOR)
                BuyMenuDisplayMessage(taskId, gText_ThankYouIllSendItHome, BuyMenuSubtractMoney);
            else // MART_TYPE_DECOR2
                BuyMenuDisplayMessage(taskId, gText_ThanksIllSendItHome, BuyMenuSubtractMoney);
        }
        else
        {
            BuyMenuDisplayMessage(taskId, gText_SpaceForVar1Full, BuyMenuReturnToItemList);
        }
    }
}

static void BuyMenuSubtractMoney(u8 taskId)
{
    IncrementGameStat(GAME_STAT_SHOPPED);
    RemoveMoney(&gSaveBlock1Ptr->money, sShopData->totalCost);
    PlaySE(SE_SHOP);
    PrintMoneyAmountInMoneyBox(WIN_MONEY, GetMoney(&gSaveBlock1Ptr->money), 0);

    if (sMartInfo.martType == MART_TYPE_NORMAL)
        gTasks[taskId].func = Task_ReturnToItemListAfterItemPurchase;
    else
        gTasks[taskId].func = Task_ReturnToItemListAfterDecorationPurchase;
}

static void Task_ReturnToItemListAfterItemPurchase(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        u16 premierBallsToAdd = tItemCount / 10;
        if (premierBallsToAdd >= 1
         && ((I_PREMIER_BALL_BONUS <= GEN_7 && tItemId == ITEM_POKE_BALL)
          || (I_PREMIER_BALL_BONUS >= GEN_8 && (GetItemPocket(tItemId) == POCKET_POKE_BALLS))))
        {
            u32 spaceAvailable = GetFreeSpaceForItemInBag(ITEM_PREMIER_BALL);
            if (spaceAvailable < premierBallsToAdd)
                premierBallsToAdd = spaceAvailable;
        }
        else
        {
            premierBallsToAdd = 0;
        }

        PlaySE(SE_SELECT);
        AddBagItem(ITEM_PREMIER_BALL, premierBallsToAdd);
        if (premierBallsToAdd > 0)
        {
            ConvertIntToDecimalStringN(gStringVar1, premierBallsToAdd, STR_CONV_MODE_LEFT_ALIGN, MAX_ITEM_DIGITS);
            BuyMenuDisplayMessage(taskId, (premierBallsToAdd >= 2 ? gText_ThrowInPremierBalls : gText_ThrowInPremierBall), BuyMenuReturnToItemList);
        }
        else
        {
            BuyMenuReturnToItemList(taskId);
        }
    }
}

static void Task_ReturnToItemListAfterDecorationPurchase(u8 taskId)
{
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BuyMenuReturnToItemList(taskId);
    }
}

static void BuyMenuReturnToItemList(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    ClearDialogWindowAndFrameToTransparent(WIN_MESSAGE, FALSE);
    if (sIsTMMachine)
    {
        // The quantity/price windows are drawn over the list's bottom rows, whose
        // frame row (12) is outside the window, so the frame is drawn again here.
        DrawStdFrameWithCustomTileAndPalette(WIN_ITEM_LIST, FALSE, 1, 13);
        FillWindowPixelBuffer(WIN_ITEM_LIST, PIXEL_FILL(1));
        CopyWindowToVram(WIN_ITEM_LIST, COPYWIN_FULL);
    }
    RedrawListMenu(tListTaskId);
    PutWindowTilemap(WIN_ITEM_LIST);
    // The purchase message hid the machine's selection arrow.
    if (sIsTMMachine && sShopData->cursorSpriteId != SPRITE_NONE)
        gSprites[sShopData->cursorSpriteId].invisible = FALSE;
    // A purchase only reprints the amount, and the frame is drawn once when the
    // menu opens, so redraw the whole box on the way back: without this the money
    // box lost its frame after the machine's first sale and never got it back.
    PrintMoneyAmountInMoneyBoxWithBorder(WIN_MONEY, 1, 13, GetMoney(&gSaveBlock1Ptr->money));
    // The move panel takes the description window off the tilemap; put it back.
    PutWindowTilemap(WIN_ITEM_DESCRIPTION);
    // Selecting an item takes the TM panel down for the buy dialogue, so it has
    // to be built again rather than just put back on the tilemap: its box art
    // and text went with it.
    if (sMartInfo.martType == MART_TYPE_NORMAL
     && GetItemPocket(tItemId) == POCKET_TM_HM
     && ItemIdToBattleMoveId(tItemId) != MOVE_NONE)
        BuyMenuShowTMInfo(tItemId);
    ScheduleBgCopyTilemapToVram(0);
    BuyMenuAddScrollIndicatorArrows();
    gTasks[taskId].func = Task_BuyMenu;
}

static void BuyMenuPrintItemQuantityAndPrice(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    FillWindowPixelBuffer(WIN_QUANTITY_PRICE, PIXEL_FILL(1));
    PrintMoneyAmount(WIN_QUANTITY_PRICE, CalculateMoneyTextHorizontalPosition(sShopData->totalCost), 1, sShopData->totalCost, TEXT_SKIP_DRAW);
    ConvertIntToDecimalStringN(gStringVar1, tItemCount, STR_CONV_MODE_LEADING_ZEROS, MAX_ITEM_DIGITS);
    StringExpandPlaceholders(gStringVar4, gText_xVar1);
    BuyMenuPrint(WIN_QUANTITY_PRICE, gStringVar4, 0, 1, 0, COLORID_NORMAL);
}

static void ExitBuyMenu(u8 taskId)
{
    gFieldCallback = MapPostLoadHook_ReturnToShopMenu;
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_ExitBuyMenu;
}

static void Task_ExitBuyMenu(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        RemoveMoneyLabelObject();
        BuyMenuFreeMemory();
        SetMainCallback2(CB2_ReturnToField);
        DestroyTask(taskId);
    }
}

static void ClearItemPurchases(void)
{
    sPurchaseHistoryId = 0;
    memset(gMartPurchaseHistory, 0, sizeof(gMartPurchaseHistory));
}

static void RecordItemPurchase(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    u16 i;

    for (i = 0; i < ARRAY_COUNT(gMartPurchaseHistory); i++)
    {
        if (gMartPurchaseHistory[i].itemId == tItemId && gMartPurchaseHistory[i].quantity != 0)
        {
            if (gMartPurchaseHistory[i].quantity + tItemCount > 255)
                gMartPurchaseHistory[i].quantity = 255;
            else
                gMartPurchaseHistory[i].quantity += tItemCount;
            return;
        }
    }

    if (sPurchaseHistoryId < ARRAY_COUNT(gMartPurchaseHistory))
    {
        gMartPurchaseHistory[sPurchaseHistoryId].itemId = tItemId;
        gMartPurchaseHistory[sPurchaseHistoryId].quantity = tItemCount;
        sPurchaseHistoryId++;
    }
}

#undef tItemCount
#undef tItemId
#undef tListTaskId
#undef tCallbackHi
#undef tCallbackLo

static bool32 ShopItemsAreAllTMs(const u16 *items)
{
    u32 i;

    if (items[0] == ITEM_NONE)
        return FALSE;

    for (i = 0; items[i] != ITEM_NONE; i++)
    {
        if (GetItemPocket(items[i]) != POCKET_TM_HM)
            return FALSE;
    }

    return TRUE;
}

void CreatePokemartMenu(const u16 *itemsForSale)
{
    SetShopItemsForSale(itemsForSale);
    ClearItemPurchases();
    SetShopMenuCallback(ScriptContext_Enable);
    sMartInfo.martType = MART_TYPE_NORMAL;

    // A list of nothing but TMs is the vending machine: there is nothing to sell
    // back to it, so skip the Buy/Sell/Quit menu and open the list directly.
    sIsTMMachine = ShopItemsAreAllTMs(itemsForSale);
    if (sIsTMMachine)
    {
        LockPlayerFieldControls();
        CreateTask(Task_HandleShopMenuBuy, 8);
        return;
    }

    CreateShopMenu(MART_TYPE_NORMAL);
}

void CreateDecorationShop1Menu(const u16 *itemsForSale)
{
    CreateShopMenu(MART_TYPE_DECOR);
    SetShopItemsForSale(itemsForSale);
    SetShopMenuCallback(ScriptContext_Enable);
}

void CreateDecorationShop2Menu(const u16 *itemsForSale)
{
    CreateShopMenu(MART_TYPE_DECOR2);
    SetShopItemsForSale(itemsForSale);
    SetShopMenuCallback(ScriptContext_Enable);
}
