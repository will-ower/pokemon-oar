#include "global.h"
#include "item.h"
#include "script.h"
#include "event_data.h"
#include "malloc.h"
#include "string_util.h"
#include "shop_criteria.h"

static EWRAM_DATA const u16 *sDynamicShopItemListRef = NULL;

// Remove the UNUSED if you'll use the functions!
static bool32 ShopCriteriaByBadgeCount(u32 count);
static bool32 ShopCriteriaByFlag(u32 flagId);
static UNUSED bool32 ShopCriteriaByVar(u32 varId, u32 varValue);

void TryBuildDynamicShopItemList(const u16 **ogItemList, u16 *resultingTotal)
{
    sDynamicShopItemListRef = *ogItemList;

    u16 *list = AllocZeroed((*resultingTotal + 1) * sizeof(u16));
    u32 overallIdx = 0, idx = 0;

    while (idx < *resultingTotal)
    {
        enum Item item = sDynamicShopItemListRef[idx];

        if (IsItemShopCriteriaFulfilled(item))
        {
            list[overallIdx] = item;
            overallIdx++;
        }

        idx++;
    }

    list[overallIdx] = ITEM_NONE;

    *ogItemList = list;
    *resultingTotal = overallIdx;
}

void TryFreeDynamicShopItemList(const u16 **ogItemList)
{
    Free((u16 *)*ogItemList);
    *ogItemList = sDynamicShopItemListRef;
}

// Add new Criterias below!

static u32 GetOwnedBadgeCount(void)
{
    u32 badgeCount = 0;

    for (u32 badgeFlag = FLAG_BADGE01_GET; badgeFlag < FLAG_BADGE01_GET + NUM_BADGES; badgeFlag++)
    {
        if (FlagGet(badgeFlag))
            badgeCount++;
    }

    return badgeCount;
}

static bool32 ShopCriteriaByBadgeCount(u32 count)
{
    if (GetOwnedBadgeCount() >= count)
        return TRUE;

    return FALSE;
}

// TM machine stock: one badge count per TM, indexed by GetItemTMHMIndex() - 1
// (the FOREACH_TM order in include/constants/tms_hms.h). Retune the whole
// vending machine from this table. 0 means the TM is on sale from the start.
static const u8 sTMUnlockBadges[NUM_TECHNICAL_MACHINES] =
{
    8, // TM01 Focus Punch
    7, // TM02 Dragon Claw
    8, // TM03 Water Pulse
    7, // TM04 Calm Mind
    6, // TM05 Will-O-Wisp
    4, // TM06 Toxic
    6, // TM07 Hail
    2, // TM08 Bulk Up
    0, // TM09 Bullet Seed
    1, // TM10 Hidden Power
    6, // TM11 Sunny Day
    3, // TM12 Taunt
    6, // TM13 Ice Beam (Lilycove Dept Store)
    6, // TM14 Blizzard
    8, // TM15 Hyper Beam
    3, // TM16 Light Screen
    3, // TM17 Protect
    6, // TM18 Rain Dance
    4, // TM19 Giga Drain
    4, // TM20 Safeguard
    5, // TM21 Swords Dance
    7, // TM22 Solar Beam
    4, // TM23 Iron Tail
    6, // TM24 Thunderbolt (Lilycove Dept Store)
    6, // TM25 Thunder
    6, // TM26 Earthquake
    0, // TM27 Return
    2, // TM28 Dig
    5, // TM29 Psychic
    5, // TM30 Shadow Ball
    2, // TM31 Brick Break
    3, // TM32 Double Team
    3, // TM33 Reflect
    3, // TM34 Shock Wave
    6, // TM35 Flamethrower (Lilycove Dept Store)
    4, // TM36 Sludge Bomb
    3, // TM37 Sandstorm
    7, // TM38 Fire Blast
    1, // TM39 Rock Tomb
    6, // TM40 Aerial Ace
    4, // TM41 Substitute
    5, // TM42 Facade
    0, // TM43 Secret Power
    4, // TM44 Rest
    0, // TM45 Attract
    1, // TM46 Thief
    2, // TM47 Steel Wing
    8, // TM48 Stone Edge
    8, // TM49 Focus Blast
    4, // TM50 Overheat
    7, // TM51 Knock Off
    8, // TM52 Stealth Rock
    7, // TM53 U-turn
    8, // TM54 Earth Power
    8, // TM55 Dark Pulse
    7, // TM56 Scald
    5, // TM57 Crunch
    3, // TM58 Zen Headbutt
    4, // TM59 Air Slash
    5, // TM60 Poison Jab
    4, // TM61 Aqua Tail
    4, // TM62 Seed Bomb
    7, // TM63 Wild Charge
    3, // TM64 Shadow Claw
    3, // TM65 Iron Head
    4, // TM66 Bug Buzz
    7, // TM67 Play Rough
    6, // TM68 Dazzling Gleam
    5, // TM69 Body Press
    1, // TM70 Grass Knot
    2, // TM71 Power-Up Punch
    3, // TM72 Volt Switch
    3, // TM73 Flip Turn
    7, // TM74 Ice Spinner
    6, // TM75 Psychic Fangs
    6, // TM76 Trick Room
    8, // TM77 Flare Blitz
    8, // TM78 Close Combat
    8, // TM79 Dragon Pulse
    8, // TM80 Outrage
    7, // TM81 Nasty Plot
    5, // TM82 Power Gem
    5, // TM83 Hex
    2, // TM84 Trailblaze
    3, // TM85 Pounce
    3, // TM86 Chilling Water
    6, // TM87 Burning Jealousy
    3, // TM88 Snowscape
    7, // TM89 Foul Play
    8, // TM90 Poltergeist
    7, // TM91 Scale Shot
    5, // TM92 Dual Wingbeat
    5, // TM93 Coaching
    8, // TM94 Meteor Beam
    6, // TM95 Grassy Glide
    6, // TM96 Expanding Force
    5, // TM97 Skitter Smack
    5, // TM98 Lunge
    5, // TM99 Breaking Swipe
    4, // TM100 Electroweb
};

bool32 ShopCriteriaTMMachine(enum Item item)
{
    u32 index = GetItemTMHMIndex(item);

    if (index == 0 || index > NUM_TECHNICAL_MACHINES)
        return TRUE;

    return ShopCriteriaByBadgeCount(sTMUnlockBadges[index - 1]);
}

// Battle-item clerk stock: the cumulative held-item stack the marts carry, gated
// on badge count instead of the town it is bought in. Minimal story opens Route
// 112 before Wattson, so a town's position in the route no longer says how far
// the player has got; a badge count does. Retune the whole stack from this table,
// which is the order the towns are meant to reach. 0 means on sale from the start.
struct BattleItemUnlock
{
    enum Item item;
    u8 badges;
};

static const struct BattleItemUnlock sBattleItemUnlocks[] =
{
    {ITEM_FOCUS_SASH,       0}, // Petalburg
    {ITEM_AIR_BALLOON,      0},
    {ITEM_ADRENALINE_ORB,   1}, // Rustboro
    {ITEM_WIDE_LENS,        1},
    {ITEM_ZOOM_LENS,        2}, // Slateport
    {ITEM_METRONOME,        2},
    {ITEM_GRIP_CLAW,        3}, // Mauville, and the Verdanturf and Fallarbor side trips
    {ITEM_BINDING_BAND,     3},
    {ITEM_PROTECTIVE_PADS,  3},
    {ITEM_SAFETY_GOGGLES,   3},
    {ITEM_RED_CARD,         3},
    {ITEM_FLAME_ORB,        4}, // Lavaridge
    {ITEM_CHOICE_SCARF,     5}, // Battle Prep Shop
    {ITEM_TOXIC_ORB,        5},
    {ITEM_LOADED_DICE,      5},
    {ITEM_ASSAULT_VEST,     5},
    {ITEM_CLEAR_AMULET,     5},
    {ITEM_LIFE_ORB,         5},
    {ITEM_EXPERT_BELT,      5},
    {ITEM_THROAT_SPRAY,     5},
    {ITEM_PUNCHING_GLOVE,   6}, // Fortree
    {ITEM_COVERT_CLOAK,     6},
    {ITEM_MIRROR_HERB,      6}, // Lilycove
    {ITEM_ROOM_SERVICE,     6},
    {ITEM_TERRAIN_EXTENDER, 6},
    {ITEM_EJECT_BUTTON,     7}, // Mossdeep
    {ITEM_EJECT_PACK,       7},
    {ITEM_HEAVY_DUTY_BOOTS, 7},
    {ITEM_CHOICE_BAND,      8}, // Sootopolis and the League lobby
    {ITEM_CHOICE_SPECS,     8},
    {ITEM_WEAKNESS_POLICY,  8},
    {ITEM_BOOSTER_ENERGY,   8},
    {ITEM_UTILITY_UMBRELLA, 8},
    {ITEM_BLUNDER_POLICY,   8},
};

bool32 ShopCriteriaBattleItems(enum Item item)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sBattleItemUnlocks); i++)
    {
        if (sBattleItemUnlocks[i].item == item)
            return ShopCriteriaByBadgeCount(sBattleItemUnlocks[i].badges);
    }

    return TRUE;
}

// The card line the TM machine prints after the player's card is "inserted".
// It names the same badge count the stock gate uses, so the line can never
// claim a tier the machine has not unlocked.
static const u8 *const sTMachineBadgeNames[NUM_BADGES + 1] =
{
    COMPOUND_STRING("NO BADGE"), // No badge won yet
    COMPOUND_STRING("STONE BADGE"),
    COMPOUND_STRING("KNUCKLE BADGE"),
    COMPOUND_STRING("DYNAMO BADGE"),
    COMPOUND_STRING("HEAT BADGE"),
    COMPOUND_STRING("BALANCE BADGE"),
    COMPOUND_STRING("FEATHER BADGE"),
    COMPOUND_STRING("MIND BADGE"),
    COMPOUND_STRING("RAIN BADGE"),
};

void BufferTMMachineCardDetails(void)
{
    u32 trainerId = (gSaveBlock2Ptr->playerTrainerId[1] << 8) | gSaveBlock2Ptr->playerTrainerId[0];

    ConvertIntToDecimalStringN(gStringVar1, trainerId, STR_CONV_MODE_LEADING_ZEROS, 5);
    StringCopy(gStringVar2, sTMachineBadgeNames[GetOwnedBadgeCount()]);
}

// These two below are somewhat identical to ShopCriteriaByBadgeCount
// but uses only one specific event var/flag check. Useful if you need
// a specific badge flag instead of just the badge total.

static UNUSED bool32 ShopCriteriaByFlag(u32 flagId)
{
    if (FlagGet(flagId))
        return TRUE;

    return FALSE;
}

static UNUSED bool32 ShopCriteriaByVar(u32 varId, u32 varValue)
{
    if (VarGet(varId) >= varValue)
        return TRUE;

    return FALSE;
}
