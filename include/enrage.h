#ifndef GUARD_ENRAGE_H
#define GUARD_ENRAGE_H

#include "global.h"
#include "battle.h"

// Static "enrage" (see B_ENRAGE_ENABLED). A scripted legendary opens the fight
// with a free stat boost and cannot be damaged past a low HP floor. Reaching
// that floor ends the enrage, drops the stages it raised and improves the catch
// rate, so grinding the boss down is what makes the ball worth throwing.
void EnrageInitForBattle(void);
bool32 EnrageIsPending(void);
void EnrageStartAnnouncement(void);
bool32 EnrageQueueNextStatBoost(void);
bool32 EnrageIsActive(enum BattlerId battler);
bool32 EnrageWasBroken(enum BattlerId battler);
bool32 EnrageTryEnd(enum BattlerId battler);
s32 EnrageClampDamage(enum BattlerId battler, s32 damage);
s32 EnrageAdjustedCatchRate(enum BattlerId battler, s32 catchRate);

#endif // GUARD_ENRAGE_H
