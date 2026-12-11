#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_interface.h"
#include "battle_stat_change.h"
#include "config/battle.h"
#include "enrage.h"

// One anim id per raised stat, in stage order. playanimation reads the id through
// that pointer, so each stat needs its own slot; the fade script walks this table.
const u16 gEnrageStatDropAnims[STAT_ACC - STAT_ATK] =
{
    STAT_ANIM_MINUS1 + STAT_ATK,
    STAT_ANIM_MINUS1 + STAT_DEF,
    STAT_ANIM_MINUS1 + STAT_SPEED,
    STAT_ANIM_MINUS1 + STAT_SPATK,
    STAT_ANIM_MINUS1 + STAT_SPDEF,
};

// Scripted statics are started by BattleSetup_StartLegendaryBattle, which sets
// BATTLE_TYPE_LEGENDARY and drops BATTLE_TYPE_TRAINER. That flag pair is the
// whole eligibility rule: it covers every static the fork can hand the player
// without a per-map script hook, and it keeps trainer battles out of it.
void EnrageInitForBattle(void)
{
    if (!B_ENRAGE_ENABLED)
        return;
    if (!(gBattleTypeFlags & BATTLE_TYPE_LEGENDARY) || (gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return;

    // Called before gBattleMons is filled, so only the position is read here.
    gBattleStruct->enrageBattler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
    gBattleStruct->enrageActive = TRUE;
    gBattleStruct->enragePending = TRUE;
}

bool32 EnrageIsActive(enum BattlerId battler)
{
    return gBattleStruct->enrageActive && gBattleStruct->enrageBattler == battler;
}

bool32 EnrageWasBroken(enum BattlerId battler)
{
    return gBattleStruct->enrageBroken && gBattleStruct->enrageBattler == battler;
}

bool32 EnrageIsPending(void)
{
    return gBattleStruct->enrageActive && gBattleStruct->enragePending;
}

// Runs once at FIRST_TURN_EVENTS_ENRAGE, before the boost passes.
void EnrageStartAnnouncement(void)
{
    enum BattlerId battler = gBattleStruct->enrageBattler;

    gBattleStruct->enragePending = FALSE;

    // The healthbox is filled during the intro, which runs before this state, so
    // the label is redrawn here to make sure the first turn actually shows it.
    if (IsBattlerAlive(battler))
        UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_NICK);
}

// One stat per pass, through the engine's own stat-change queue: that is what
// plays a rise animation and prints "X rose!" per stat. Queueing all five at
// once would collapse them into a single greyed multi-stat animation.
bool32 EnrageQueueNextStatBoost(void)
{
    enum BattlerId battler = gBattleStruct->enrageBattler;
    enum Stat stat;

    // Without this guard the queue runs in any battle: the battle struct is zeroed per
    // battle, so an ordinary fight has enrageBattler 0 and enrageStat 0 and would apply
    // all five boosts to the player's left mon.
    if (!EnrageIsActive(battler))
        return FALSE;

    // The bound is STAT_ACC, not NUM_BATTLE_STATS: accuracy and evasion scale
    // every exchange rather than one attack, which turns the fight into a coin
    // flip, so neither is raised.
    if (gBattleStruct->enrageStat >= STAT_ACC - STAT_ATK)
        return FALSE;
    if (!IsBattlerAlive(battler))
        return FALSE;

    stat = (enum Stat)(STAT_ATK + gBattleStruct->enrageStat);
    gBattleStruct->enrageStat++;

    gBattleStruct->positiveAnimPlayed = FALSE; // one animation per pass
    SetStatChange(battler, stat, B_ENRAGE_STAT_BOOST);

    return TRUE;
}

static s32 EnrageHpFloor(enum BattlerId battler)
{
    // Never 0: a 1 HP floor is still a floor, and it keeps the clamp from
    // handing back damage that would faint the boss outright.
    return max(gBattleMons[battler].maxHP / B_ENRAGE_HP_FLOOR_DIVISOR, 1);
}

s32 EnrageClampDamage(enum BattlerId battler, s32 damage)
{
    s32 room;

    if (!EnrageIsActive(battler))
        return damage;

    // Strictly below the floor means passive damage (poison, weather) got there
    // first: the wall is spent and the hit lands normally. Sitting exactly ON the
    // floor is the wall working, and must stay walled - with <= here every later
    // hit of a multi-hit move read the floor as "already past" and landed in full.
    if (gBattleMons[battler].hp < EnrageHpFloor(battler))
        return damage;

    room = gBattleMons[battler].hp - EnrageHpFloor(battler);

    return min(damage, room);
}

bool32 EnrageTryEnd(enum BattlerId battler)
{
    if (!EnrageIsActive(battler))
        return FALSE;
    if (gBattleMons[battler].hp == 0)
    {
        // Fainted to something the wall does not cover (poison, weather): there
        // is nothing left to announce and no catch to reward.
        gBattleStruct->enrageActive = FALSE;
        return FALSE;
    }
    if (gBattleMons[battler].hp > EnrageHpFloor(battler))
        return FALSE;

    gBattleStruct->enrageActive = FALSE;
    gBattleStruct->enrageBroken = TRUE;

    // Written straight into statStages[] instead of going through the stat
    // change pipeline: Defiant, Competitive and Mirror Armor must not fire off
    // the boss losing its own opening boost.
    for (enum Stat stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
    {
        if (gBattleMons[battler].statStages[stat] > DEFAULT_STAT_STAGE)
            gBattleMons[battler].statStages[stat] = DEFAULT_STAT_STAGE;
    }

    // The name row is the mechanic's progress readout, so the label has to drop
    // on the same frame the aura does.
    UpdateHealthboxAttribute(gHealthboxSpriteIds[battler], GetBattlerMon(battler), HEALTHBOX_NICK);

    return TRUE;
}

s32 EnrageAdjustedCatchRate(enum BattlerId battler, s32 catchRate)
{
    if (EnrageIsActive(battler))
        return max(catchRate / B_ENRAGE_CATCH_RATE_DIVISOR, 1); // 0 would zero the odds and skip every shake
    if (EnrageWasBroken(battler))
        return catchRate + B_ENRAGE_ENDED_CATCH_RATE_BONUS;

    return catchRate;
}
