DesertUnderpass_2_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, DesertUnderpass_2_OnResume
	.byte 0

@ Saving and quitting mid-battle skips the scene's own cleanup, so a Great Tusk that
@ was caught is flagged and taken off the map here.
DesertUnderpass_2_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, DesertUnderpass_2_EventScript_TryRemoveGreatTusk
	end

DesertUnderpass_2_EventScript_TryRemoveGreatTusk::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	removeobject LOCALID_DESERT_UNDERPASS_2_GREAT_TUSK
	setflag FLAG_DEFEATED_DESERT_UNDERPASS_GREAT_TUSK
	return

@ It waits five tiles down the row it charges along, at (25,11), so it is already on
@ screen when the player crosses the trigger row at x = 20.
DesertUnderpass_2_EventScript_GreatTuskCharge::
	goto_if_set FLAG_DEFEATED_DESERT_UNDERPASS_GREAT_TUSK, Common_EventScript_NopReturn
	setvar VAR_TEMP_1, 1
	lockall
	fadeoutbgm 1
	playmoncry SPECIES_GREAT_TUSK, CRY_MODE_ENCOUNTER
	waitmoncry
	applymovement LOCALID_DESERT_UNDERPASS_2_GREAT_TUSK, DesertUnderpass_2_Movement_Charge
	waitmovement 0
	setwildbattle SPECIES_GREAT_TUSK, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, DesertUnderpass_2_EventScript_GreatTuskDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, DesertUnderpass_2_EventScript_GreatTuskDefeated
	@ It broke off the charge: back to its corner, and the scene can be replayed.
	setvar VAR_TEMP_1, 0
	applymovement LOCALID_DESERT_UNDERPASS_2_GREAT_TUSK, DesertUnderpass_2_Movement_Return
	waitmovement 0
	fadedefaultbgm
	releaseall
	end

DesertUnderpass_2_EventScript_GreatTuskDefeated::
	setflag FLAG_DEFEATED_DESERT_UNDERPASS_GREAT_TUSK
	fadedefaultbgm
	releaseall
	end

@ Talking to it skips the charge, since the player is already in its face.
DesertUnderpass_2_EventScript_GreatTusk::
	goto_if_set FLAG_DEFEATED_DESERT_UNDERPASS_GREAT_TUSK, Common_EventScript_NopReturn
	setvar VAR_TEMP_1, 1
	lockall
	faceplayer
	fadeoutbgm 1
	playmoncry SPECIES_GREAT_TUSK, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_GREAT_TUSK, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, DesertUnderpass_2_EventScript_GreatTuskDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, DesertUnderpass_2_EventScript_GreatTuskDefeated
	fadedefaultbgm
	releaseall
	end

@ Four fast steps west, from (25,11) to (21,11). Movement actions ignore collision, so
@ the charge stays inside the open row; the trigger row at x = 20 is what stops it from
@ running through the player.
DesertUnderpass_2_Movement_Charge:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

DesertUnderpass_2_Movement_Return:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end
