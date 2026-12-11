SafariZone_North_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SafariZone_North_OnTransition
	.byte 0

SafariZone_North_EventScript_Fisherman::
	msgbox SafariZone_North_Text_Fisherman, MSGBOX_NPC
	end

SafariZone_North_EventScript_Man::
	msgbox SafariZone_North_Text_Man, MSGBOX_NPC
	end

@ The Kantonian bird only shows itself to someone who has caught its Galarian
@ counterpart, so the hide flag its object event watches is rebuilt from the
@ Pokedex on every load instead of being saved as a fact of its own.
SafariZone_North_OnTransition:
	getcaughtmon SPECIES_ARTICUNO_GALAR
	goto_if_eq VAR_RESULT, FALSE, SafariZone_North_EventScript_HideArticuno
	goto_if_set FLAG_DEFEATED_SAFARI_ARTICUNO, SafariZone_North_EventScript_HideArticuno
	clearflag FLAG_HIDE_SAFARI_ZONE_NORTH_ARTICUNO
	@ The beast gate keys off the paradox trio, and off the beast's own Pokedex entry
	@ so one that has already been caught never comes back.
	getcaughtmon SPECIES_WALKING_WAKE
	goto_if_eq VAR_RESULT, FALSE, SafariZone_North_EventScript_HideSuicune
	getcaughtmon SPECIES_GOUGING_FIRE
	goto_if_eq VAR_RESULT, FALSE, SafariZone_North_EventScript_HideSuicune
	getcaughtmon SPECIES_RAGING_BOLT
	goto_if_eq VAR_RESULT, FALSE, SafariZone_North_EventScript_HideSuicune
	getcaughtmon SPECIES_SUICUNE
	goto_if_eq VAR_RESULT, TRUE, SafariZone_North_EventScript_HideSuicune
	clearflag FLAG_HIDE_SAFARI_ZONE_NORTH_SUICUNE
	end

SafariZone_North_EventScript_HideArticuno::
	setflag FLAG_HIDE_SAFARI_ZONE_NORTH_ARTICUNO
	end

SafariZone_North_EventScript_Articuno::
	lock
	faceplayer
	msgbox SafariZone_North_Text_ArticunoStatic, MSGBOX_DEFAULT
	fadeoutbgm 1
	playmoncry SPECIES_ARTICUNO, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_ARTICUNO, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, SafariZone_North_EventScript_ArticunoDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, SafariZone_North_EventScript_ArticunoCaught
	release
	end

SafariZone_North_EventScript_ArticunoDefeated::
	setflag FLAG_DEFEATED_SAFARI_ARTICUNO
	release
	end

@ FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map; only the flag is left.
SafariZone_North_EventScript_ArticunoCaught::
	setflag FLAG_DEFEATED_SAFARI_ARTICUNO
	release
	end

@ Running or blacking out leaves the flag unset, so the bird is back on the next
@ visit rather than lost for good.
SafariZone_North_Text_ArticunoStatic:
	.string "Frost creeps out over the water.\p"
	.string "The bird has been waiting for you.$"

@ The beasts roam with MOVEMENT_TYPE_FLEE_PLAYER_OWE: they wander until they see
@ the player, then run, so they only stand and fight once cornered or spoken to.
SafariZone_North_EventScript_Suicune::
	lock
	faceplayer
	msgbox SafariZone_North_Text_SuicuneRuns, MSGBOX_DEFAULT
	fadeoutbgm 1
	playmoncry SPECIES_SUICUNE, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_SUICUNE, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	release
	end

SafariZone_North_EventScript_HideSuicune::
	setflag FLAG_HIDE_SAFARI_ZONE_NORTH_SUICUNE
	end

SafariZone_North_Text_SuicuneRuns:
	.string "The grass leans north as it goes.\p"
	.string "The beast watches you, then bolts.$"
