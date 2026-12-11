SafariZone_Northwest_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SafariZone_Northwest_OnTransition
	.byte 0

SafariZone_Northwest_EventScript_Man::
	msgbox SafariZone_Northwest_Text_Man, MSGBOX_NPC
	end

@ The Kantonian bird only shows itself to someone who has caught its Galarian
@ counterpart, so the hide flag its object event watches is rebuilt from the
@ Pokedex on every load instead of being saved as a fact of its own.
SafariZone_Northwest_OnTransition:
	getcaughtmon SPECIES_MOLTRES_GALAR
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northwest_EventScript_HideMoltres
	goto_if_set FLAG_DEFEATED_SAFARI_MOLTRES, SafariZone_Northwest_EventScript_HideMoltres
	clearflag FLAG_HIDE_SAFARI_ZONE_NORTHWEST_MOLTRES
	@ The beast gate keys off the paradox trio, and off the beast's own Pokedex entry
	@ so one that has already been caught never comes back.
	getcaughtmon SPECIES_WALKING_WAKE
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northwest_EventScript_HideEntei
	getcaughtmon SPECIES_GOUGING_FIRE
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northwest_EventScript_HideEntei
	getcaughtmon SPECIES_RAGING_BOLT
	goto_if_eq VAR_RESULT, FALSE, SafariZone_Northwest_EventScript_HideEntei
	getcaughtmon SPECIES_ENTEI
	goto_if_eq VAR_RESULT, TRUE, SafariZone_Northwest_EventScript_HideEntei
	clearflag FLAG_HIDE_SAFARI_ZONE_NORTHWEST_ENTEI
	end

SafariZone_Northwest_EventScript_HideMoltres::
	setflag FLAG_HIDE_SAFARI_ZONE_NORTHWEST_MOLTRES
	end

SafariZone_Northwest_EventScript_Moltres::
	lock
	faceplayer
	msgbox SafariZone_Northwest_Text_MoltresStatic, MSGBOX_DEFAULT
	fadeoutbgm 1
	playmoncry SPECIES_MOLTRES, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_MOLTRES, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, SafariZone_Northwest_EventScript_MoltresDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, SafariZone_Northwest_EventScript_MoltresCaught
	release
	end

SafariZone_Northwest_EventScript_MoltresDefeated::
	setflag FLAG_DEFEATED_SAFARI_MOLTRES
	release
	end

@ FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map; only the flag is left.
SafariZone_Northwest_EventScript_MoltresCaught::
	setflag FLAG_DEFEATED_SAFARI_MOLTRES
	release
	end

@ Running or blacking out leaves the flag unset, so the bird is back on the next
@ visit rather than lost for good.
SafariZone_Northwest_Text_MoltresStatic:
	.string "The ground is warm through your boots.\p"
	.string "The bird burns without a sound.$"

@ The beasts roam with MOVEMENT_TYPE_FLEE_PLAYER_OWE: they wander until they see
@ the player, then run, so they only stand and fight once cornered or spoken to.
SafariZone_Northwest_EventScript_Entei::
	lock
	faceplayer
	msgbox SafariZone_Northwest_Text_EnteiRuns, MSGBOX_DEFAULT
	fadeoutbgm 1
	playmoncry SPECIES_ENTEI, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_ENTEI, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	release
	end

SafariZone_Northwest_EventScript_HideEntei::
	setflag FLAG_HIDE_SAFARI_ZONE_NORTHWEST_ENTEI
	end

SafariZone_Northwest_Text_EnteiRuns:
	.string "Ash drifts down from the rise.\p"
	.string "The beast turns and runs.$"
