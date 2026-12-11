GraniteCave_regice_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, GraniteCave_regice_OnResume
	.byte 0

GraniteCave_regice_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, GraniteCave_regice_EventScript_TryRemoveRegice
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved/quit
@ during the battle), so a caught Regice is not left standing here.
GraniteCave_regice_EventScript_TryRemoveRegice::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_REGICE
	removeobject VAR_LAST_TALKED
	return

GraniteCave_regice_EventScript_Regice::
	lock
	faceplayer
	fadeoutbgm 1
	waitse
	playmoncry SPECIES_REGICE, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	msgbox GraniteCave_regice_Text_RegiceAwakens, MSGBOX_DEFAULT
	setwildbattle SPECIES_REGICE, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special StartRegiBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, GraniteCave_regice_EventScript_DefeatedRegice
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, GraniteCave_regice_EventScript_RanFromRegice
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, GraniteCave_regice_EventScript_RanFromRegice
	@ Caught - FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map.
	setflag FLAG_DEFEATED_REGICE
	release
	end

GraniteCave_regice_EventScript_DefeatedRegice::
	setflag FLAG_DEFEATED_REGICE
	goto Common_EventScript_RemoveStaticPokemon
	end

GraniteCave_regice_EventScript_RanFromRegice::
	setvar VAR_0x8004, SPECIES_REGICE
	goto Common_EventScript_LegendaryFlewAway
	end

GraniteCave_regice_Text_RegiceAwakens:
	.string "Regice awakens!$"
