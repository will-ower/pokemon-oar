CrownCrag_Peak_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, CrownCrag_Peak_OnResume
	.byte 0

@ Saving and quitting inside the battle skips the post-battle cleanup, so a caught
@ Articuno would still be standing here. Settle that when the map comes back.
CrownCrag_Peak_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, CrownCrag_Peak_EventScript_TryRemoveArticuno
	end

CrownCrag_Peak_EventScript_TryRemoveArticuno::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_CROWN_CRAG_ARTICUNO
	removeobject LOCALID_CROWN_CRAG_PEAK_ARTICUNO
	return

@ Stepping onto the summit approach. VAR_TEMP_1 holds the trigger down for the
@ rest of the cutscene: nothing may interrupt the walk, the cry and the battle.
CrownCrag_Peak_EventScript_ArticunoEncounter::
	goto_if_set FLAG_DEFEATED_CROWN_CRAG_ARTICUNO, CrownCrag_Peak_EventScript_ArticunoGone
	setvar VAR_TEMP_1, 1
	lockall
	fadeoutbgm 1
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	applymovement LOCALID_CROWN_CRAG_PEAK_ARTICUNO, CrownCrag_Peak_Movement_ArticunoDescend
	waitmovement 0
	waitse
	playmoncry SPECIES_ARTICUNO_GALAR, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_ARTICUNO_GALAR, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, CrownCrag_Peak_EventScript_ArticunoDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, CrownCrag_Peak_EventScript_ArticunoCaught
	goto CrownCrag_Peak_EventScript_ArticunoGotAway

@ The trigger is dead once the bird is gone, but the tile can still be walked on.
CrownCrag_Peak_EventScript_ArticunoGone::
	end

CrownCrag_Peak_EventScript_ArticunoDefeated::
	setflag FLAG_DEFEATED_CROWN_CRAG_ARTICUNO
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_CROWN_CRAG_PEAK_ARTICUNO
	fadescreenswapbuffers FADE_FROM_BLACK
	releaseall
	end

@ FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map; only the flag is left.
CrownCrag_Peak_EventScript_ArticunoCaught::
	setflag FLAG_DEFEATED_CROWN_CRAG_ARTICUNO
	releaseall
	end

@ Ran away or blacked out: the bird climbs back to the summit so the player can
@ return to the trigger tile for another attempt.
CrownCrag_Peak_EventScript_ArticunoGotAway::
	applymovement LOCALID_CROWN_CRAG_PEAK_ARTICUNO, CrownCrag_Peak_Movement_ArticunoReturn
	waitmovement 0
	setvar VAR_TEMP_1, 0
	releaseall
	end

CrownCrag_Peak_EventScript_Articuno::
	lock
	faceplayer
	msgbox CrownCrag_Peak_Text_ArticunoWaiting, MSGBOX_DEFAULT
	release
	end

@ (17,5) is the ridge running under the summit: blocked and elevation 0, so the
@ last step is a hop - jumps shift the coords without a collision check.
CrownCrag_Peak_Movement_ArticunoDescend:
	walk_down
	walk_down
	jump_down
	step_end

CrownCrag_Peak_Movement_ArticunoReturn:
	jump_up
	walk_up
	walk_up
	step_end

CrownCrag_Peak_Text_ArticunoWaiting:
	.string "The gale up here tears the clouds apart.\n"
	.string "The bird watches you without blinking.$"
