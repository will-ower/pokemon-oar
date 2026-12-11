SeafloorCavern_Room5_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, SeafloorCavern_Room5_OnLoad
	.byte 0

SeafloorCavern_Room5_OnLoad:
	@ The pair opens behind the first LEAGUE and only once every visiting GYM
	@ LEADER has been beaten.
	goto_if_unset FLAG_SYS_GAME_CLEAR, SeafloorCavern_Room5_OnLoad_Hide
	call Common_EventScript_AreAllVisitingLeadersBeaten
	goto_if_eq VAR_RESULT, FALSE, SeafloorCavern_Room5_OnLoad_Hide
	clearflag FLAG_HIDE_SEAFLOOR_ARCHIE_SUPERBOSS
	clearflag FLAG_HIDE_SEAFLOOR_MAXIE_SUPERBOSS
	end
SeafloorCavern_Room5_OnLoad_Hide:
	@ Set the hides here too, not only at new game, so an existing save is fixed
	@ without a new run.
	setflag FLAG_HIDE_SEAFLOOR_ARCHIE_SUPERBOSS
	setflag FLAG_HIDE_SEAFLOOR_MAXIE_SUPERBOSS
	end
SeafloorCavern_Room5_OnLoad_Reveal:
	clearflag FLAG_HIDE_SEAFLOOR_ARCHIE_SUPERBOSS
	clearflag FLAG_HIDE_SEAFLOOR_MAXIE_SUPERBOSS
	end

@ Both objects point here: either one starts the two-on-one double battle.
SeafloorCavern_Room5_EventScript_ArchieAndMaxie::
	lock
	faceplayer
	checktrainerflag TRAINER_ARCHIE_SUPERBOSS
	goto_if_eq VAR_RESULT, TRUE, SeafloorCavern_Room5_EventScript_ArchieAndMaxiePostBattle
	checktrainerflag TRAINER_MAXIE_SUPERBOSS
	goto_if_eq VAR_RESULT, TRUE, SeafloorCavern_Room5_EventScript_ArchieAndMaxiePostBattle
	specialvar VAR_RESULT, HasEnoughMonsForDoubleBattle
	goto_if_ne VAR_RESULT, PLAYER_HAS_TWO_USABLE_MONS, SeafloorCavern_Room5_EventScript_ArchieAndMaxieNeedTwoMons
	msgbox SeafloorCavern_Room5_Text_ArchieMaxieIntro, MSGBOX_DEFAULT
	trainerbattle_two_trainers TRAINER_ARCHIE_SUPERBOSS, SeafloorCavern_Room5_Text_ArchieDefeat, TRAINER_MAXIE_SUPERBOSS, SeafloorCavern_Room5_Text_MaxieDefeat
SeafloorCavern_Room5_EventScript_ArchieAndMaxiePostBattle::
	msgbox SeafloorCavern_Room5_Text_ArchieMaxiePostRematch, MSGBOX_AUTOCLOSE
	end

SeafloorCavern_Room5_EventScript_ArchieAndMaxieNeedTwoMons::
	msgbox SeafloorCavern_Room5_Text_ArchieMaxieNeedTwoMons, MSGBOX_DEFAULT
	release
	end

SeafloorCavern_Room5_Text_ArchieMaxieIntro:
	.string "ARCHIE: Well, {PLAYER}… I didn't\n"
	.string "expect to see you again so soon.\p"
	.string "MAXIE: And I suspect you did not\n"
	.string "anticipate seeing the two of us\l"
	.string "either.\p"
	.string "ARCHIE: We've been training since\n"
	.string "last time!\p"
	.string "MAXIE: And now here you are.\n"
	.string "Precisely on cue.$"

SeafloorCavern_Room5_Text_ArchieDefeat:
	.string "ARCHIE: HA! Still as strong as always.$"

SeafloorCavern_Room5_Text_MaxieDefeat:
	.string "MAXIE: The probable outcome.$"

SeafloorCavern_Room5_Text_ArchieMaxiePostRematch:
	.string "ARCHIE: Tossed us overboard again!\p"
	.string "You're one fine trainer {PLAYER}!\p"
	.string "MAXIE: Indeed. It appears we still\n"
	.string "have much to learn from you.$"

SeafloorCavern_Room5_Text_ArchieMaxieNeedTwoMons:
	.string "ARCHIE: Bring two POKéMON next time.\n"
	.string "MAXIE: And do come prepared.$"

