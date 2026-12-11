#include "global.h"
#include "event_data.h"
#include "battle_setup.h"
#include "gym_leader_rematch.h"

// Gym leaders no longer call the player for rematches. After the first Hall of
// Fame they are always ready and always fight their strongest roster, so the
// player can simply walk up to them (see ShouldTryRematchBattleForTrainerId and
// GetRematchTrainerIdFromTable in src/battle_setup.c). This entry point is kept
// for the battle counters that used to roll for a rematch call.
void UpdateGymLeaderRematch(void)
{
}

s32 GetCurrentGymLeaderRematchLevel(void)
{
    u32 i, j;
    u32 maxLevel = REMATCHES_COUNT;
    if (!FlagGet(FLAG_SYS_GAME_CLEAR))
        return 0;
    for (i = REMATCH_SPECIAL_TRAINER_START; i < REMATCH_ELITE_FOUR_ENTRIES; i++)
    {
        for (j = 0; j < REMATCHES_COUNT; j++)
        {
            if (!HasTrainerBeenFought(gRematchTable[i].trainerIds[j]))
                break;
        }
        if (maxLevel > j)
            j = maxLevel;
    }
    return maxLevel;
}
