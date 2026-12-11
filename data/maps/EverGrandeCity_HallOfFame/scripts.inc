EverGrandeCity_HallOfFame_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, EverGrandeCity_HallOfFame_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, EverGrandeCity_HallOfFame_OnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, EverGrandeCity_HallOfFame_OnWarp
	.byte 0

EverGrandeCity_HallOfFame_OnTransition:
	call Common_EventScript_SetupChampionGfxId
	end

EverGrandeCity_HallOfFame_OnWarp:
	map_script_2 VAR_TEMP_1, 0, EverGrandeCity_HallOfFame_EventScript_TurnPlayerNorth
	.2byte 0

EverGrandeCity_HallOfFame_EventScript_TurnPlayerNorth::
	turnobject LOCALID_PLAYER, DIR_NORTH
	end

EverGrandeCity_HallOfFame_OnFrame:
	map_script_2 VAR_TEMP_1, 0, EverGrandeCity_HallOfFame_EventScript_EnterHallOfFame
	.2byte 0

EverGrandeCity_HallOfFame_EventScript_EnterHallOfFame::
	lockall
	applymovement LOCALID_HALL_OF_FAME_WALLACE, EverGrandeCity_HallOfFame_Movement_WalkIntoHallOfFame1
	applymovement LOCALID_PLAYER, EverGrandeCity_HallOfFame_Movement_WalkIntoHallOfFame1
	waitmovement 0
	applymovement LOCALID_HALL_OF_FAME_WALLACE, Common_Movement_WalkInPlaceFasterRight
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	checktrainerflag TRAINER_STEVEN_5
	goto_if_eq VAR_RESULT, TRUE, EverGrandeCity_HallOfFame_EventScript_StevenHonorsChampion
	msgbox EverGrandeCity_HallOfFame_Text_HereWeHonorLeagueChampions, MSGBOX_DEFAULT
	goto EverGrandeCity_HallOfFame_EventScript_ApproachHofMachine

EverGrandeCity_HallOfFame_EventScript_StevenHonorsChampion::
	msgbox EverGrandeCity_HallOfFame_Text_StevenHonor, MSGBOX_DEFAULT

EverGrandeCity_HallOfFame_EventScript_ApproachHofMachine::
	closemessage
	applymovement LOCALID_HALL_OF_FAME_WALLACE, EverGrandeCity_HallOfFame_Movement_WalkIntoHallOfFame2
	applymovement LOCALID_PLAYER, EverGrandeCity_HallOfFame_Movement_WalkIntoHallOfFame2
	waitmovement 0
	delay 20
	applymovement LOCALID_HALL_OF_FAME_WALLACE, Common_Movement_WalkInPlaceFasterRight
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
@ STEVEN's single line already covers the record prompt.
	checktrainerflag TRAINER_STEVEN_5
	goto_if_eq VAR_RESULT, TRUE, EverGrandeCity_HallOfFame_EventScript_TurnToMachine
	msgbox EverGrandeCity_HallOfFame_Text_LetsRecordYouAndYourPartnersNames, MSGBOX_DEFAULT
	closemessage

EverGrandeCity_HallOfFame_EventScript_TurnToMachine::
	applymovement LOCALID_HALL_OF_FAME_WALLACE, Common_Movement_WalkInPlaceFasterUp
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	delay 20
	dofieldeffect FLDEFF_HALL_OF_FAME_RECORD
	waitfieldeffect FLDEFF_HALL_OF_FAME_RECORD
	delay 40
	@ First championship only: offer to end the NUZLOCKE run here.
	goto_if_set FLAG_SYS_GAME_CLEAR, EverGrandeCity_HallOfFame_EventScript_SkipNuzlockePrompt
	goto_if_unset FLAG_NUZLOCKE_ACTIVE, EverGrandeCity_HallOfFame_EventScript_SkipNuzlockePrompt
	msgbox EverGrandeCity_HallOfFame_Text_NuzlockeRunComplete, MSGBOX_YESNO
	compare VAR_RESULT, NO
	goto_if_eq EverGrandeCity_HallOfFame_EventScript_SkipNuzlockePrompt
	special Script_NuzlockeDisable
	msgbox EverGrandeCity_HallOfFame_Text_NuzlockeRulesEnded, MSGBOX_DEFAULT
EverGrandeCity_HallOfFame_EventScript_SkipNuzlockePrompt::
	setvar VAR_TEMP_1, 1
	call EverGrandeCity_HallOfFame_EventScript_SetGameClearFlags
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, EverGrandeCity_HallOfFame_EventScript_GameClearMale
	goto_if_eq VAR_RESULT, FEMALE, EverGrandeCity_HallOfFame_EventScript_GameClearFemale
	end

EverGrandeCity_HallOfFame_EventScript_GameClearMale::
	setrespawn HEAL_LOCATION_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F
	fadescreenspeed FADE_TO_BLACK, 24
	special GameClear
	releaseall
	end

EverGrandeCity_HallOfFame_EventScript_GameClearFemale::
	setrespawn HEAL_LOCATION_LITTLEROOT_TOWN_MAYS_HOUSE_2F
	fadescreenspeed FADE_TO_BLACK, 24
	special GameClear
	releaseall
	end

EverGrandeCity_HallOfFame_Movement_WalkIntoHallOfFame1:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

EverGrandeCity_HallOfFame_Movement_WalkIntoHallOfFame2:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

EverGrandeCity_HallOfFame_Text_HereWeHonorLeagueChampions:
	.string "WALLACE: This room…\p"
	.string "This is where we keep records of\n"
	.string "POKéMON that prevailed through\l"
	.string "harsh battles.\p"
	.string "It is here that the LEAGUE CHAMPIONS\n"
	.string "are honored.$"

EverGrandeCity_HallOfFame_Text_LetsRecordYouAndYourPartnersNames:
	.string "WALLACE: Come on, let's record your\n"
	.string "name as a TRAINER who triumphed over\l"
	.string "the POKéMON LEAGUE, and the names of\l"
	.string "the partners who battled with you.$"

EverGrandeCity_HallOfFame_Text_NuzlockeRunComplete:
	.string "Your NUZLOCKE run is complete!\p"
	.string "Are you finished with the NUZLOCKE\n"
	.string "rules for this adventure?$"

EverGrandeCity_HallOfFame_Text_NuzlockeRulesEnded:
	.string "The NUZLOCKE rules are now off.\n"
	.string "You may catch and heal your POKéMON\l"
	.string "however you like from here on.$"

EverGrandeCity_HallOfFame_Text_StevenHonor:
	.string "STEVEN: You already know it's here\n"
	.string "that we honor the POKéMON who\l"
	.string "conquer the LEAGUE.\p"
	.string "Come, record your POKéMON once more.$"

