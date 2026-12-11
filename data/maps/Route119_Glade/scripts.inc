Route119_Glade_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, Route119_Glade_OnResume
	.byte 0

Route119_Glade_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, Route119_Glade_EventScript_TryRemoveCelebi
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved or
@ quit during the battle), so a caught Celebi is not left standing here.
Route119_Glade_EventScript_TryRemoveCelebi::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_CELEBI
	removeobject VAR_LAST_TALKED
	return

Route119_Glade_EventScript_Celebi::
	lock
	faceplayer
	playmoncry SPECIES_CELEBI, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	msgbox Route119_Glade_Text_CelebiStirs, MSGBOX_DEFAULT
	setwildbattle SPECIES_CELEBI, 30
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	dowildbattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, Route119_Glade_EventScript_CelebiDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, Route119_Glade_EventScript_CelebiFled
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, Route119_Glade_EventScript_CelebiFled
	@ Caught - FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map.
	setflag FLAG_DEFEATED_CELEBI
	release
	end

Route119_Glade_EventScript_CelebiDefeated::
	setflag FLAG_DEFEATED_CELEBI
	goto Common_EventScript_RemoveStaticPokemon

Route119_Glade_EventScript_CelebiFled::
	setvar VAR_0x8004, SPECIES_CELEBI
	goto Common_EventScript_LegendaryFlewAway

Route119_Glade_Text_CelebiStirs:
	.string "The glade's air goes still, then\n"
	.string "shivers.\p"
	.string "CELEBI stirs!$"
