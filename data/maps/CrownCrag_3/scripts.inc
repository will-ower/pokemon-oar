CrownCrag_3_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, CrownCrag_3_OnResume
	.byte 0

@ Saving and quitting inside the battle skips the post-battle cleanup, so a caught
@ Moltres would still be standing here. Settle that when the map comes back.
CrownCrag_3_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, CrownCrag_3_EventScript_TryRemoveMoltres
	end

CrownCrag_3_EventScript_TryRemoveMoltres::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_CROWN_CRAG_MOLTRES
	removeobject LOCALID_CROWN_CRAG_3_MOLTRES
	return

@ Walking under the perch. VAR_TEMP_1 holds the trigger down for the rest of the
@ cutscene: nothing may interrupt the drop, the cry and the battle.
CrownCrag_3_EventScript_MoltresEncounter::
	goto_if_set FLAG_DEFEATED_CROWN_CRAG_MOLTRES, CrownCrag_3_EventScript_MoltresGone
	setvar VAR_TEMP_1, 1
	lockall
	fadeoutbgm 1
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	applymovement LOCALID_CROWN_CRAG_3_MOLTRES, CrownCrag_3_Movement_MoltresDescend
	waitmovement 0
	waitse
	playmoncry SPECIES_MOLTRES_GALAR, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_MOLTRES_GALAR, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, CrownCrag_3_EventScript_MoltresDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, CrownCrag_3_EventScript_MoltresCaught
	goto CrownCrag_3_EventScript_MoltresGotAway

@ The trigger is dead once the bird is gone, but the tile can still be walked on.
CrownCrag_3_EventScript_MoltresGone::
	end

CrownCrag_3_EventScript_MoltresDefeated::
	setflag FLAG_DEFEATED_CROWN_CRAG_MOLTRES
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_CROWN_CRAG_3_MOLTRES
	fadescreenswapbuffers FADE_FROM_BLACK
	releaseall
	end

@ FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map; only the flag is left.
CrownCrag_3_EventScript_MoltresCaught::
	setflag FLAG_DEFEATED_CROWN_CRAG_MOLTRES
	releaseall
	end

@ Ran away or blacked out: the bird climbs back onto its perch so the player can
@ return to the trigger tile for another attempt.
CrownCrag_3_EventScript_MoltresGotAway::
	applymovement LOCALID_CROWN_CRAG_3_MOLTRES, CrownCrag_3_Movement_MoltresReturn
	waitmovement 0
	setvar VAR_TEMP_1, 0
	releaseall
	end

CrownCrag_3_EventScript_Moltres::
	lock
	faceplayer
	msgbox CrownCrag_3_Text_MoltresPerch, MSGBOX_DEFAULT
	release
	end

@ The shelf stops at a one-tile wall over the player's corridor, so the last
@ step onto the wall is a hop: jumps shift the coords without a collision check.
CrownCrag_3_Movement_MoltresDescend:
	walk_down
	walk_down
	jump_down
	step_end

CrownCrag_3_Movement_MoltresReturn:
	jump_up
	walk_up
	walk_up
	step_end

CrownCrag_3_Text_MoltresPerch:
	.string "You're hit with a blast of hot air.\n"
	.string "The Pokémon ignores you.$"
