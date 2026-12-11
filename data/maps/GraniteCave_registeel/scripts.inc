GraniteCave_registeel_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, GraniteCave_registeel_OnResume
	.byte 0

GraniteCave_registeel_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, GraniteCave_registeel_EventScript_TryRemoveRegisteel
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved/quit
@ during the battle), so a caught Registeel is not left standing here.
GraniteCave_registeel_EventScript_TryRemoveRegisteel::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_REGISTEEL
	removeobject VAR_LAST_TALKED
	return

GraniteCave_registeel_EventScript_Registeel::
	lock
	faceplayer
	fadeoutbgm 1
	waitse
	playmoncry SPECIES_REGISTEEL, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	msgbox GraniteCave_registeel_Text_RegisteelAwakens, MSGBOX_DEFAULT
	setwildbattle SPECIES_REGISTEEL, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special StartRegiBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, GraniteCave_registeel_EventScript_DefeatedRegisteel
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, GraniteCave_registeel_EventScript_RanFromRegisteel
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, GraniteCave_registeel_EventScript_RanFromRegisteel
	@ Caught - FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map.
	setflag FLAG_DEFEATED_REGISTEEL
	release
	end

GraniteCave_registeel_EventScript_DefeatedRegisteel::
	setflag FLAG_DEFEATED_REGISTEEL
	goto Common_EventScript_RemoveStaticPokemon
	end

GraniteCave_registeel_EventScript_RanFromRegisteel::
	setvar VAR_0x8004, SPECIES_REGISTEEL
	goto Common_EventScript_LegendaryFlewAway
	end

GraniteCave_registeel_Text_RegisteelAwakens:
	.string "Registeel awakens!$"
