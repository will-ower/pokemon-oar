PetalburgGrove_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, PetalburgGrove_OnResume
	map_script MAP_SCRIPT_ON_LOAD, PetalburgGrove_OnLoad
	.byte 0

PetalburgGrove_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, PetalburgGrove_EventScript_TryRemoveMosslax
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved/quit during battle).
@ Check outcome and clean up if Mosslax was caught.
PetalburgGrove_EventScript_TryRemoveMosslax::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_MOSSLAX
	removeobject LOCALID_PETALBURG_GROVE_MOSSLAX
	return

@ If the Regi caves have been unsealed and Mosslax hasn't been defeated,
@ switch its movement to idle (faces south) so it looks awake.
PetalburgGrove_OnLoad:
	goto_if_unset FLAG_REGI_DOORS_OPENED, PetalburgGrove_OnLoad_End
	goto_if_set FLAG_DEFEATED_MOSSLAX, PetalburgGrove_OnLoad_End
	setobjectmovementtype LOCALID_PETALBURG_GROVE_MOSSLAX, MOVEMENT_TYPE_FACE_DOWN
PetalburgGrove_OnLoad_End:
	end

@ Player interacts with Mosslax.
PetalburgGrove_EventScript_Mosslax::
	goto_if_set FLAG_REGI_DOORS_OPENED, PetalburgGrove_EventScript_MosslaxAwake
	lock
	message PetalburgGrove_Text_MosslaxAsleep
	waitbuttonpress
	release
	end

@ Sealed Chamber opened — Mosslax is awake and will battle.
PetalburgGrove_EventScript_MosslaxAwake::
	lockall
	msgbox PetalburgGrove_Text_MosslaxWokeUp, MSGBOX_DEFAULT
	setwildbattle SPECIES_MOSSLAX, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, PetalburgGrove_EventScript_MosslaxDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, PetalburgGrove_EventScript_MosslaxFled
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, PetalburgGrove_EventScript_MosslaxFled
	@ Caught — FLAG_SYS_CTRL_OBJ_DELETE already removed the NPC; mark as gone.
	setflag FLAG_DEFEATED_MOSSLAX
	releaseall
	end

@ Player defeated Mosslax.
PetalburgGrove_EventScript_MosslaxDefeated::
	setflag FLAG_DEFEATED_MOSSLAX
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_PETALBURG_GROVE_MOSSLAX
	fadescreenswapbuffers FADE_FROM_BLACK
	releaseall
	end

@ Player ran or teleported — Mosslax stays so the player can try again.
PetalburgGrove_EventScript_MosslaxFled::
	releaseall
	end

PetalburgGrove_Text_MosslaxAsleep:
	.string "This Pokémon appears to be deeply asleep...\n"
	.string "and for so long it's been overgrown...$"

PetalburgGrove_Text_MosslaxWokeUp:
	.string "The sleeping Pokémon woke up!$"
