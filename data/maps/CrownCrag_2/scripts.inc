CrownCrag_2_MapScripts::
	.byte 0

@ The bird is the only trigger on the shelf, so one that has bolted out of reach
@ has to be chased down again rather than walked into.
CrownCrag_2_EventScript_Zapdos::
	goto_if_set FLAG_DEFEATED_CROWN_CRAG_ZAPDOS, Common_EventScript_NopReturn
	lockall
	faceplayer
	fadeoutbgm 1
	playmoncry SPECIES_ZAPDOS_GALAR, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_ZAPDOS_GALAR, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, CrownCrag_2_EventScript_ZapdosDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, CrownCrag_2_EventScript_ZapdosCaught
	releaseall
	end

CrownCrag_2_EventScript_ZapdosDefeated::
	setflag FLAG_DEFEATED_CROWN_CRAG_ZAPDOS
	releaseall
	end

@ FLAG_SYS_CTRL_OBJ_DELETE already took the object off the map; only the flag is left.
CrownCrag_2_EventScript_ZapdosCaught::
	setflag FLAG_DEFEATED_CROWN_CRAG_ZAPDOS
	releaseall
	end
