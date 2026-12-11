GraniteCave_regirock_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, GraniteCave_regirock_OnResume
	.byte 0

GraniteCave_regirock_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, GraniteCave_regirock_EventScript_TryRemoveRegirock
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved/quit
@ during the battle), so a caught Regirock is not left standing here.
GraniteCave_regirock_EventScript_TryRemoveRegirock::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_REGIROCK
	removeobject VAR_LAST_TALKED
	return

GraniteCave_regirock_EventScript_Regirock::
	lock
	faceplayer
	fadeoutbgm 1
	waitse
	playmoncry SPECIES_REGIROCK, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	msgbox GraniteCave_regirock_Text_RegirockAwakens, MSGBOX_DEFAULT
	setwildbattle SPECIES_REGIROCK, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special StartRegiBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, GraniteCave_regirock_EventScript_DefeatedRegirock
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, GraniteCave_regirock_EventScript_RanFromRegirock
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, GraniteCave_regirock_EventScript_RanFromRegirock
	@ Caught - FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map.
	setflag FLAG_DEFEATED_REGIROCK
	release
	end

GraniteCave_regirock_EventScript_DefeatedRegirock::
	setflag FLAG_DEFEATED_REGIROCK
	goto Common_EventScript_RemoveStaticPokemon
	end

GraniteCave_regirock_EventScript_RanFromRegirock::
	setvar VAR_0x8004, SPECIES_REGIROCK
	goto Common_EventScript_LegendaryFlewAway
	end

GraniteCave_regirock_Text_RegirockAwakens:
	.string "Regirock awakens!$"
