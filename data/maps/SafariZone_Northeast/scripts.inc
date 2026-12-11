SafariZone_Northeast_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SafariZone_Northeast_OnTransition
	.byte 0

@ Event scripts for SafariZone_Northeast are in SafariZone_South/scripts.inc

@ The Kantonian bird only shows itself to someone who has caught its Galarian
@ counterpart, so the hide flag its object event watches is rebuilt from the
@ Pokedex on every load instead of being saved as a fact of its own.
SafariZone_Northeast_OnTransition:
	getcaughtmon SPECIES_ZAPDOS_GALAR
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northeast_EventScript_HideZapdos
	goto_if_set FLAG_DEFEATED_SAFARI_ZAPDOS, SafariZone_Northeast_EventScript_HideZapdos
	clearflag FLAG_HIDE_SAFARI_ZONE_NORTHEAST_ZAPDOS
	@ The beast gate keys off the paradox trio, and off the beast's own Pokedex entry
	@ so one that has already been caught never comes back.
	getcaughtmon SPECIES_WALKING_WAKE
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northeast_EventScript_HideRaikou
	getcaughtmon SPECIES_GOUGING_FIRE
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northeast_EventScript_HideRaikou
	getcaughtmon SPECIES_RAGING_BOLT
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northeast_EventScript_HideRaikou
	getcaughtmon SPECIES_RAIKOU
	goto_if_eq VAR_RESULT, TRUE, SafariZone_Northeast_EventScript_HideRaikou
	clearflag FLAG_HIDE_SAFARI_ZONE_NORTHEAST_RAIKOU
	end

SafariZone_Northeast_EventScript_HideZapdos::
	setflag FLAG_HIDE_SAFARI_ZONE_NORTHEAST_ZAPDOS
	end

SafariZone_Northeast_EventScript_Zapdos::
	lock
	faceplayer
	msgbox SafariZone_Northeast_Text_ZapdosStatic, MSGBOX_DEFAULT
	fadeoutbgm 1
	playmoncry SPECIES_ZAPDOS, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_ZAPDOS, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, SafariZone_Northeast_EventScript_ZapdosDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, SafariZone_Northeast_EventScript_ZapdosCaught
	release
	end

SafariZone_Northeast_EventScript_ZapdosDefeated::
	setflag FLAG_DEFEATED_SAFARI_ZAPDOS
	release
	end

@ FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map; only the flag is left.
SafariZone_Northeast_EventScript_ZapdosCaught::
	setflag FLAG_DEFEATED_SAFARI_ZAPDOS
	release
	end

@ Running or blacking out leaves the flag unset, so the bird is back on the next
@ visit rather than lost for good.
SafariZone_Northeast_Text_ZapdosStatic:
	.string "The rocks hum with a charge that has\n"
	.string "nowhere to go.\p"
	.string "The bird's crest spits sparks.$"

@ The beasts roam with MOVEMENT_TYPE_FLEE_PLAYER_OWE: they wander until they see
@ the player, then run, so they only stand and fight once cornered or spoken to.
SafariZone_Northeast_EventScript_Raikou::
	lock
	faceplayer
	msgbox SafariZone_Northeast_Text_RaikouRuns, MSGBOX_DEFAULT
	fadeoutbgm 1
	playmoncry SPECIES_RAIKOU, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_RAIKOU, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	release
	end

SafariZone_Northeast_EventScript_HideRaikou::
	setflag FLAG_HIDE_SAFARI_ZONE_NORTHEAST_RAIKOU
	end

SafariZone_Northeast_Text_RaikouRuns:
	.string "A charge crawls over the rocks.\p"
	.string "The beast is already running.$"
