AlteringCave_B1F_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, AlteringCave_B1F_OnResume
	.byte 0

AlteringCave_B1F_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, AlteringCave_B1F_EventScript_TryRemoveMewtwo
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved/quit
@ during the battle), so a caught Mewtwo is not left standing here.
AlteringCave_B1F_EventScript_TryRemoveMewtwo::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_MEWTWO
	removeobject VAR_LAST_TALKED
	return

AlteringCave_B1F_EventScript_Mewtwo::
	lock
	faceplayer
	playmoncry SPECIES_MEWTWO, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	msgbox AlteringCave_B1F_Text_MewtwoAwakens, MSGBOX_DEFAULT
	setwildbattle SPECIES_MEWTWO, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	dowildbattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, AlteringCave_B1F_EventScript_DefeatedMewtwo
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, AlteringCave_B1F_EventScript_RanFromMewtwo
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, AlteringCave_B1F_EventScript_RanFromMewtwo
	@ Caught - FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map.
	setflag FLAG_DEFEATED_MEWTWO
	release
	end

AlteringCave_B1F_EventScript_DefeatedMewtwo::
	setflag FLAG_DEFEATED_MEWTWO
	goto Common_EventScript_RemoveStaticPokemon

AlteringCave_B1F_EventScript_RanFromMewtwo::
	setvar VAR_0x8004, SPECIES_MEWTWO
	goto Common_EventScript_LegendaryFlewAway

AlteringCave_B1F_Text_MewtwoAwakens:
	.string "Mewtwo awakens!$"
