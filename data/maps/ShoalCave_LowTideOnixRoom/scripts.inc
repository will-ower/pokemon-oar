ShoalCave_LowTideOnixRoom_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, ShoalCave_LowTideOnixRoom_OnResume
	.byte 0

ShoalCave_LowTideOnixRoom_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, ShoalCave_LowTideOnixRoom_EventScript_TryRemoveCrystalOnix
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved/quit during the battle).
@ Check the outcome and clean up if Crystal Onix was caught.
ShoalCave_LowTideOnixRoom_EventScript_TryRemoveCrystalOnix::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_CRYSTAL_ONIX
	removeobject LOCALID_SHOAL_CAVE_LOW_TIDE_ONIX_ROOM_CRYSTAL_ONIX
	return

@ Coord event fires when the player steps on (10, 9).
@ Freezes the player, plays the cry, Crystal Onix advances, then battle begins.
ShoalCave_LowTideOnixRoom_EventScript_CrystalOnixTrigger::
	goto_if_set FLAG_DEFEATED_CRYSTAL_ONIX, Common_EventScript_NopReturn
	lockall
	waitse
	playmoncry SPECIES_CRYSTAL_ONIX, CRY_MODE_ENCOUNTER
	waitmoncry
	applymovement LOCALID_SHOAL_CAVE_LOW_TIDE_ONIX_ROOM_CRYSTAL_ONIX, ShoalCave_LowTideOnixRoom_Movement_OnixApproach
	waitmovement 0
	setwildbattle SPECIES_CRYSTAL_ONIX, 35
	special ForceScriptedWildMonShiny
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, ShoalCave_LowTideOnixRoom_EventScript_DefeatedCrystalOnix
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, ShoalCave_LowTideOnixRoom_EventScript_RanFromCrystalOnix
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, ShoalCave_LowTideOnixRoom_EventScript_RanFromCrystalOnix
	@ Fall-through: Crystal Onix was caught — fade out and remove NPC.
	setflag FLAG_DEFEATED_CRYSTAL_ONIX
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_SHOAL_CAVE_LOW_TIDE_ONIX_ROOM_CRYSTAL_ONIX
	fadescreenswapbuffers FADE_FROM_BLACK
	releaseall
	end

@ Player defeated (knocked out) Crystal Onix.
ShoalCave_LowTideOnixRoom_EventScript_DefeatedCrystalOnix::
	setflag FLAG_DEFEATED_CRYSTAL_ONIX
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_SHOAL_CAVE_LOW_TIDE_ONIX_ROOM_CRYSTAL_ONIX
	fadescreenswapbuffers FADE_FROM_BLACK
	releaseall
	end

@ Player fled or teleported — Crystal Onix retreats so the player can try again.
ShoalCave_LowTideOnixRoom_EventScript_RanFromCrystalOnix::
	applymovement LOCALID_SHOAL_CAVE_LOW_TIDE_ONIX_ROOM_CRYSTAL_ONIX, ShoalCave_LowTideOnixRoom_Movement_OnixRetreat
	waitmovement 0
	releaseall
	end

ShoalCave_LowTideOnixRoom_Movement_OnixApproach:
	walk_down
	walk_down
	step_end

ShoalCave_LowTideOnixRoom_Movement_OnixRetreat:
	walk_up
	walk_up
	step_end
