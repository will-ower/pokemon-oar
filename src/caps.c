#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "event_data.h"
#include "caps.h"
#include "nuzlocke.h"
#include "pokemon.h"
#include "constants/opponents.h"
#include "constants/vars.h"


// Post-game stages. The flag list below ends at FLAG_IS_CHAMPION. The visiting
// leaders come first: they are the bridge into the LEAGUE, so nothing past the
// CHAMPION's level opens until every one of them has been beaten. After that
// each hard-mode stage lifts the ceiling to the levels of the fights it unlocks.
static const u16 sHardGymRematchTrainers[] =
{
    TRAINER_ROXANNE_5, TRAINER_BRAWLY_5, TRAINER_WATTSON_5, TRAINER_FLANNERY_5,
    TRAINER_NORMAN_5, TRAINER_WINONA_5, TRAINER_TATE_AND_LIZA_5, TRAINER_JUAN_5,
};

#define HARD_GYM_STAGE_CAP       70  // eight tier-5 GYM rematches (65-70)
#define HARD_LEAGUE_STAGE_CAP    80  // hard ELITE FOUR and STEVEN (77-82)
#define VISITING_LEADER_STAGE_CAP 58 // the six visitors are fought at 46-52; the cap stays at the CHAMPION's level until all are beaten

static bool32 AllHardGymRematchesBeaten(void)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sHardGymRematchTrainers); i++)
    {
        if (!HasTrainerBeenFought(sHardGymRematchTrainers[i]))
            return FALSE;
    }

    return TRUE;
}

bool32 AreAllVisitingLeadersBeaten(void)
{
    return HasTrainerBeenFought(TRAINER_ERIKA_OVERWORLD)
        && HasTrainerBeenFought(TRAINER_BUGSY_OVERWORLD)
        && HasTrainerBeenFought(TRAINER_WHITNEY_OVERWORLD)
        && HasTrainerBeenFought(TRAINER_JANINE_OVERWORLD)
        && HasTrainerBeenFought(TRAINER_JASMINE_OVERWORLD)
        && HasTrainerBeenFought(TRAINER_GIOVANNI_OVERWORLD);
}

static u32 PostGameLevelCap(void)
{
    if (!AreAllVisitingLeadersBeaten())
        return VISITING_LEADER_STAGE_CAP;
    if (!AllHardGymRematchesBeaten())
        return HARD_GYM_STAGE_CAP;
    if (!HasTrainerBeenFought(TRAINER_STEVEN_5))
        return HARD_LEAGUE_STAGE_CAP;

    return MAX_LEVEL;
}

// Badge milestones in progression order.  The first unset flag is the cap the
// player is currently working towards.  Shared by both getters below.
static const u32 sLevelCapFlagMap[][2] =
{
    {FLAG_BADGE01_GET, 15},
    {FLAG_BADGE02_GET, 19},
    {FLAG_BADGE03_GET, 26},
    {FLAG_BADGE04_GET, 29},
    {FLAG_BADGE05_GET, 31},
    {FLAG_BADGE06_GET, 35},
    {FLAG_BADGE07_GET, 42},
    {FLAG_BADGE08_GET, 46},
    {FLAG_IS_CHAMPION, 58},
};

// Cap derived from config alone — the VAR_LEVEL_CAP on/off toggle is applied by
// the callers, because Cap Candy must ignore it.
static u32 FlagListLevelCap(void)
{
    u32 i;

    if (B_LEVEL_CAP_TYPE == LEVEL_CAP_FLAG_LIST)
    {
        for (i = 0; i < ARRAY_COUNT(sLevelCapFlagMap); i++)
        {
            if (!FlagGet(sLevelCapFlagMap[i][0]))
                return sLevelCapFlagMap[i][1];
        }

        // Everything in the badge list is set: the player is champion.
        return PostGameLevelCap();
    }
    else if (B_LEVEL_CAP_TYPE == LEVEL_CAP_VARIABLE)
    {
        return VarGet(B_LEVEL_CAP_VARIABLE);
    }

    return MAX_LEVEL;
}

// Return MAX_LEVEL (effectively no cap) when the player has turned it off.
// The Options menu only *displays* the cap as ON while Nuzlocke is active - it
// writes VAR_LEVEL_CAP on save, and a run that never opens the menu keeps the
// variable at 0 - so the run itself has to force the cap here.
u32 GetCurrentLevelCap(void)
{
    if (!VarGet(VAR_LEVEL_CAP) && !IsNuzlockeActive())
        return MAX_LEVEL;

    return FlagListLevelCap();
}

// Returns the badge-indexed level cap regardless of the VAR_LEVEL_CAP on/off
// toggle.  Cap Candy must always raise to the current badge threshold, even on
// saves where the soft-cap EXP scaling has been disabled by the player.
u32 GetBadgeLevelCap(void)
{
    return FlagListLevelCap();
}

// Whether a cap is actually enforced right now.  Same rule as GetCurrentLevelCap,
// but answered as a yes/no so callers that need the badge number itself (Cap
// Candy) can refuse outright instead of jumping to MAX_LEVEL.
bool32 IsLevelCapOn(void)
{
    if (B_LEVEL_CAP_TYPE == LEVEL_CAP_NONE)
        return FALSE;

    return VarGet(VAR_LEVEL_CAP) || IsNuzlockeActive();
}

u32 GetSoftLevelCapExpValue(u32 level, u32 expValue)
{
    static const u32 sExpScalingDown[5] = { 4, 8, 16, 32, 64 };
    static const u32 sExpScalingUp[5]   = { 16, 8, 4, 2, 1 };

    u32 levelDifference;
    u32 currentLevelCap = GetCurrentLevelCap();

    if (B_EXP_CAP_TYPE == EXP_CAP_NONE)
        return expValue;

    if (level < currentLevelCap)
    {
        if (B_LEVEL_CAP_EXP_UP)
        {
            levelDifference = currentLevelCap - level;
            if (levelDifference > ARRAY_COUNT(sExpScalingUp) - 1)
                return expValue + (expValue / sExpScalingUp[ARRAY_COUNT(sExpScalingUp) - 1]);
            else
                return expValue + (expValue / sExpScalingUp[levelDifference]);
        }
        else
        {
            return expValue;
        }
    }
    else if (B_EXP_CAP_TYPE == EXP_CAP_HARD)
    {
        return 0;
    }
    else if (B_EXP_CAP_TYPE == EXP_CAP_SOFT)
    {
        levelDifference = level - currentLevelCap;
        if (levelDifference > ARRAY_COUNT(sExpScalingDown) - 1)
            return expValue / sExpScalingDown[ARRAY_COUNT(sExpScalingDown) - 1];
        else
            return expValue / sExpScalingDown[levelDifference];
    }
    else
    {
       return expValue;
    }
}

u32 GetCurrentEVCap(void)
{
    static const u16 sEvCapFlagMap[][2] = {
        // Define EV caps for each milestone
        {FLAG_BADGE01_GET, MAX_TOTAL_EVS *  1 / 17},
        {FLAG_BADGE02_GET, MAX_TOTAL_EVS *  3 / 17},
        {FLAG_BADGE03_GET, MAX_TOTAL_EVS *  5 / 17},
        {FLAG_BADGE04_GET, MAX_TOTAL_EVS *  7 / 17},
        {FLAG_BADGE05_GET, MAX_TOTAL_EVS *  9 / 17},
        {FLAG_BADGE06_GET, MAX_TOTAL_EVS * 11 / 17},
        {FLAG_BADGE07_GET, MAX_TOTAL_EVS * 13 / 17},
        {FLAG_BADGE08_GET, MAX_TOTAL_EVS * 15 / 17},
        {FLAG_IS_CHAMPION, MAX_TOTAL_EVS},
    };

    if (B_EV_CAP_TYPE == EV_CAP_FLAG_LIST)
    {
        for (u32 evCap = 0; evCap < ARRAY_COUNT(sEvCapFlagMap); evCap++)
        {
            if (!FlagGet(sEvCapFlagMap[evCap][0]))
                return sEvCapFlagMap[evCap][1];
        }
    }
    else if (B_EV_CAP_TYPE == EV_CAP_VARIABLE)
    {
        return VarGet(B_EV_CAP_VARIABLE);
    }
    else if (B_EV_CAP_TYPE == EV_CAP_NO_GAIN)
    {
        return 0;
    }

    return MAX_TOTAL_EVS;
}
