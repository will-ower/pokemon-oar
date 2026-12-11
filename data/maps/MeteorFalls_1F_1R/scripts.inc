MeteorFalls_1F_1R_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, MeteorFalls_1F_1R_OnTransition
	map_script MAP_SCRIPT_ON_LOAD, MeteorFalls_1F_1R_OnLoad
	.byte 0

@ GIOVANNI drops the RAINBOW KEY when he is beaten; the ball only exists
@ while the battle is won and the key has not been picked up yet.
MeteorFalls_1F_1R_OnTransition:
	goto_if_set FLAG_ITEM_METEOR_FALLS_1F_1R_RAINBOW_KEY, MeteorFalls_1F_1R_EventScript_HideRainbowKey
	checktrainerflag TRAINER_GIOVANNI_OVERWORLD
	goto_if_eq VAR_RESULT, TRUE, MeteorFalls_1F_1R_EventScript_ShowRainbowKey
MeteorFalls_1F_1R_EventScript_HideRainbowKey:
	setflag FLAG_HIDE_METEOR_FALLS_RAINBOW_KEY
	end

MeteorFalls_1F_1R_EventScript_ShowRainbowKey:
	clearflag FLAG_HIDE_METEOR_FALLS_RAINBOW_KEY
	end

MeteorFalls_1F_1R_OnLoad:
	call_if_unset FLAG_REGI_DOORS_OPENED, MeteorFalls_1F_1R_EventScript_CoverWaterfall
	call_if_set FLAG_SYS_GAME_CLEAR, MeteorFalls_1F_1R_EventScript_OpenStevensCave
	@ GIOVANNI is one of the visiting leaders: he only stands here once Norman's
	@ call about the visiting GYM LEADERS has played.
	goto_if_set FLAG_HEARD_ABOUT_VISITING_LEADERS, MeteorFalls_1F_1R_OnLoad_ShowGiovanni
	setflag FLAG_HIDE_METEOR_FALLS_GIOVANNI
	end

MeteorFalls_1F_1R_OnLoad_ShowGiovanni:
	clearflag FLAG_HIDE_METEOR_FALLS_GIOVANNI
	end

@ The layout holds the open waterfall at (16,0)-(16,3); until the regi chamber
@ unlocks it, the same tiles are painted over with cave rock so the warp at the
@ top cannot be reached. The pool tile under it stays 0x189 water and stays
@ surfable: flagging it impassable carved a one-tile hole in the pond that Surf
@ bounced off.
MeteorFalls_1F_1R_EventScript_CoverWaterfall::
	setmetatile 16, 0, 0x244, TRUE
	setmetatile 16, 1, 0x244, TRUE
	setmetatile 16, 2, 0x244, TRUE
	setmetatile 16, 3, 0x244, TRUE
	setmetatile 16, 4, 0x189, FALSE
	return

@ Same reason as the summit exit: the tile at the top of the falls is deep
@ water, not a warp tile, so climbing onto it warps through this trigger
@ rather than through the warp event that sits on the tile.
MeteorFalls_1F_1R_EventScript_ClimbWaterfall::
	warp MAP_METEOR_FALLS_SUMMIT, 15, 31
	end

MeteorFalls_1F_1R_EventScript_OpenStevensCave::
	setmetatile 4, 1, METATILE_MeteorFalls_CaveEntrance_Top, TRUE
	setmetatile 3, 2, METATILE_MeteorFalls_CaveEntrance_Left, TRUE
	setmetatile 4, 2, METATILE_MeteorFalls_CaveEntrance_Bottom, FALSE
	setmetatile 5, 2, METATILE_MeteorFalls_CaveEntrance_Right, TRUE
	return

MeteorFalls_1F_1R_EventScript_MagmaStealsMeteoriteScene::
	lockall
	playbgm MUS_ENCOUNTER_MAGMA, FALSE
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	waitmovement 0
	delay 30
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, Common_Movement_WalkInPlaceDown
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_WithThisMeteorite, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, Common_Movement_WalkInPlaceFasterUp
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_2, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	playse SE_PIN
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, Common_Movement_Delay48
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_DontExpectMercyFromMagma, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, MeteorFalls_1F_1R_Movement_MagmaGruntApproachPlayer
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_HoldItRightThereMagma, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, Common_Movement_WalkInPlaceFasterLeft
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_2, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	addobject LOCALID_METEOR_FALLS_ARCHIE
	addobject LOCALID_METEOR_FALLS_AQUA_GRUNT_1
	addobject LOCALID_METEOR_FALLS_AQUA_GRUNT_2
	playbgm MUS_ENCOUNTER_AQUA, FALSE
	applymovement LOCALID_METEOR_FALLS_ARCHIE, MeteorFalls_1F_1R_Movement_ArchieArrive
	applymovement LOCALID_METEOR_FALLS_AQUA_GRUNT_1, MeteorFalls_1F_1R_Movement_AquaGrunt1Arrive
	applymovement LOCALID_METEOR_FALLS_AQUA_GRUNT_2, MeteorFalls_1F_1R_Movement_AquaGrunt2Arrive
	waitmovement 0
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, Common_Movement_WalkInPlaceFasterLeft
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_2, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_BeSeeingYouTeamAqua, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, MeteorFalls_1F_1R_Movement_PushPlayerOutOfWay
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_1, MeteorFalls_1F_1R_Movement_MagmaGrunt1Exit
	applymovement LOCALID_METEOR_FALLS_MAGMA_GRUNT_2, MeteorFalls_1F_1R_Movement_MagmaGrunt2Exit
	waitmovement 0
	removeobject LOCALID_METEOR_FALLS_MAGMA_GRUNT_1
	removeobject LOCALID_METEOR_FALLS_MAGMA_GRUNT_2
	applymovement LOCALID_METEOR_FALLS_ARCHIE, MeteorFalls_1F_1R_Movement_ArchieApproachPlayer
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_ArchieSeenYouBefore, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_METEOR_FALLS_AQUA_GRUNT_1, MeteorFalls_1F_1R_Movement_AquaGrunt1ApproachArchie
	applymovement LOCALID_METEOR_FALLS_AQUA_GRUNT_2, MeteorFalls_1F_1R_Movement_AquaGrunt2ApproachArchie
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_BossWeShouldChaseMagma, MSGBOX_DEFAULT
	applymovement LOCALID_METEOR_FALLS_ARCHIE, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_ArchieYesNoTellingWhatMagmaWillDo, MSGBOX_DEFAULT
	applymovement LOCALID_METEOR_FALLS_ARCHIE, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	msgbox MeteorFalls_1F_1R_Text_ArchieFarewell, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_METEOR_FALLS_ARCHIE, MeteorFalls_1F_1R_Movement_ArchieExit
	applymovement LOCALID_METEOR_FALLS_AQUA_GRUNT_1, MeteorFalls_1F_1R_Movement_AquaGrunt1Exit
	applymovement LOCALID_METEOR_FALLS_AQUA_GRUNT_2, MeteorFalls_1F_1R_Movement_AquaGrunt2Exit
	waitmovement 0
	fadedefaultbgm
	removeobject LOCALID_METEOR_FALLS_ARCHIE
	removeobject LOCALID_METEOR_FALLS_AQUA_GRUNT_1
	removeobject LOCALID_METEOR_FALLS_AQUA_GRUNT_2
	setflag FLAG_HIDE_ROUTE_112_TEAM_MAGMA
	setflag FLAG_MET_ARCHIE_METEOR_FALLS
	setvar VAR_METEOR_FALLS_STATE, 1
	releaseall
	end

MeteorFalls_1F_1R_Movement_MagmaGruntApproachPlayer:
	walk_right
	walk_right
	walk_in_place_faster_up
	step_end

MeteorFalls_1F_1R_Movement_MagmaGrunt1Exit:
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

MeteorFalls_1F_1R_Movement_MagmaGrunt2Exit:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

MeteorFalls_1F_1R_Movement_ArchieArrive:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

MeteorFalls_1F_1R_Movement_AquaGrunt1Arrive:
	delay_16
	delay_16
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

MeteorFalls_1F_1R_Movement_AquaGrunt2Arrive:
	delay_16
	delay_16
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

MeteorFalls_1F_1R_Movement_ArchieExit:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

MeteorFalls_1F_1R_Movement_ArchieApproachPlayer:
	walk_right
	walk_right
	walk_up
	walk_up
	walk_in_place_faster_left
	step_end

MeteorFalls_1F_1R_Movement_AquaGrunt1Exit:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

MeteorFalls_1F_1R_Movement_AquaGrunt1ApproachArchie:
	walk_right
	walk_right
	walk_right
	walk_in_place_faster_up
	step_end

MeteorFalls_1F_1R_Movement_AquaGrunt2Exit:
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

MeteorFalls_1F_1R_Movement_AquaGrunt2ApproachArchie:
	walk_right
	walk_right
	walk_right
	walk_in_place_faster_up
	step_end

MeteorFalls_1F_1R_Movement_PushPlayerOutOfWay:
	walk_in_place_faster_down
	delay_4
	walk_in_place_faster_right
	lock_facing_direction
	walk_left
	unlock_facing_direction
	face_right
	step_end

MeteorFalls_1F_1R_EventScript_ProfCozmo::
	lock
	faceplayer
	goto_if_set FLAG_MET_PROF_COZMO, MeteorFalls_1F_1R_EventScript_MetCozmo
	setflag FLAG_MET_PROF_COZMO
	msgbox MeteorFalls_1F_1R_Text_MeetProfCozmo, MSGBOX_DEFAULT
	release
	end

MeteorFalls_1F_1R_EventScript_MetCozmo::
	msgbox MeteorFalls_1F_1R_Text_WhatsTeamMagmaDoingAtMtChimney, MSGBOX_DEFAULT
	release
	end

MeteorFalls_1F_1R_Text_WithThisMeteorite:
	.string "Hehehe!\p"
	.string "With this METEORITE, that thing in\n"
	.string "MT. CHIMNEY will…$"

MeteorFalls_1F_1R_Text_DontExpectMercyFromMagma:
	.string "Heh?\p"
	.string "I don't know who you are, but if you get\n"
	.string "in the way of TEAM MAGMA, don't\l"
	.string "expect any mercy!$"

MeteorFalls_1F_1R_Text_HoldItRightThereMagma:
	.string "Hold it right there, TEAM MAGMA!\p"
	.string "You're badly mistaken if you think you\n"
	.string "can have your way with the world!$"

MeteorFalls_1F_1R_Text_BeSeeingYouTeamAqua:
	.string "Hehehe!\n"
	.string "Even TEAM AQUA joins us!\p"
	.string "But it's too much trouble to deal with\n"
	.string "you all…\p"
	.string "Heh, it doesn't matter!\p"
	.string "We've got the METEORITE, so off to\n"
	.string "MT. CHIMNEY we go!\p"
	.string "Hehehe! Be seeing you, you TEAM\n"
	.string "AQUA dingbats!$"

MeteorFalls_1F_1R_Text_ArchieSeenYouBefore:
	.string "ARCHIE: Didn't I see you before?\n"
	.string "At SLATEPORT's MUSEUM?\p"
	.string "Ah, so your name is {PLAYER}.\p"
	.string "At the time, I thought you were one\n"
	.string "of TEAM MAGMA's goons.\p"
	.string "Humph…\n"
	.string "You're one odd kid.\p"
	.string "TEAM MAGMA is a dangerous group of\n"
	.string "total fanatics.\p"
	.string "They engage in destruction, claiming\n"
	.string "to expand the land mass.\p"
	.string "They are the rivals to us,\n"
	.string "the sea-loving TEAM AQUA!$"

MeteorFalls_1F_1R_Text_BossWeShouldChaseMagma:
	.string "BOSS, we should give chase to\n"
	.string "TEAM MAGMA…$"

MeteorFalls_1F_1R_Text_ArchieYesNoTellingWhatMagmaWillDo:
	.string "ARCHIE: Yes, yes, we must!\n"
	.string "We've got to hurry.\p"
	.string "There's no telling what TEAM MAGMA\n"
	.string "will do at MT. CHIMNEY!$"

MeteorFalls_1F_1R_Text_ArchieFarewell:
	.string "ARCHIE: {PLAYER}, you should keep\n"
	.string "an eye out for TEAM MAGMA, too.\p"
	.string "Farewell!$"

MeteorFalls_1F_1R_Text_MeetProfCozmo:
	.string "I… I'm COZMO…\n"
	.string "I'm a PROFESSOR…\p"
	.string "TEAM MAGMA asked me to guide them\n"
	.string "to METEOR FALLS…\p"
	.string "But they tricked me.\n"
	.string "They even took my METEORITE away…\p"
	.string "And then another similar bunch,\n"
	.string "TEAM AQUA showed up.\p"
	.string "After that…\n"
	.string "I don't understand any of it.\p"
	.string "But that TEAM MAGMA…\p"
	.string "What are they going to do with that\n"
	.string "METEORITE at MT. CHIMNEY?$"

MeteorFalls_1F_1R_Text_WhatsTeamMagmaDoingAtMtChimney:
	.string "PROF. COZMO: But that TEAM MAGMA…\p"
	.string "What are they going to do with that\n"
	.string "METEORITE at MT. CHIMNEY?$"

MeteorFalls_1F_1R_EventScript_GiovanniOverworld::
	lock
	checktrainerflag TRAINER_GIOVANNI_OVERWORLD
	goto_if_eq VAR_RESULT, TRUE, MeteorFalls_1F_1R_EventScript_GiovanniPostBattle
	msgbox MeteorFalls_1F_1R_Text_GiovanniOverworldIntro, MSGBOX_DEFAULT
	faceplayer
	trainerbattle_single TRAINER_GIOVANNI_OVERWORLD, MeteorFalls_1F_1R_Text_GiovanniOverworldDefeat, MeteorFalls_1F_1R_Text_GiovanniOverworldVictory, MeteorFalls_1F_1R_EventScript_GiovanniDefeated
	release
	end

@ 4) Badge hand-over, straight after the win.
MeteorFalls_1F_1R_EventScript_GiovanniDefeated::
	clearflag FLAG_HIDE_METEOR_FALLS_RAINBOW_KEY
	call MeteorFalls_1F_1R_EventScript_DropRainbowKey
	msgbox MeteorFalls_1F_1R_Text_GiovanniOneTime, MSGBOX_DEFAULT
	message MeteorFalls_1F_1R_Text_GiovanniReceivedBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	closemessage
	release
	end

@ 5) Dialogue repeated on every talk after the badge.
MeteorFalls_1F_1R_EventScript_GiovanniPostBattle::
	msgbox MeteorFalls_1F_1R_Text_GiovanniPostRematch, MSGBOX_AUTOCLOSE
	end

@ GIOVANNI faces right with solid rock at his right side, so the only tile to
@ talk to him from is (3,13) - the tile the key ball sits on. A ball added
@ underneath the player never shows up, so if the player is still standing
@ there after the win, drop it one step further down instead.
MeteorFalls_1F_1R_EventScript_DropRainbowKey::
	getplayerxy VAR_0x8004, VAR_0x8005
	goto_if_ne VAR_0x8004, 3, MeteorFalls_1F_1R_EventScript_AddRainbowKey
	goto_if_ne VAR_0x8005, 13, MeteorFalls_1F_1R_EventScript_AddRainbowKey
	setobjectxyperm LOCALID_METEOR_FALLS_RAINBOW_KEY, 3, 15
MeteorFalls_1F_1R_EventScript_AddRainbowKey::
	addobject LOCALID_METEOR_FALLS_RAINBOW_KEY
	return

@ 1) Intro line on the first talk (field text box).
MeteorFalls_1F_1R_Text_GiovanniOverworldIntro:
	.string "???: What are you searching\n"
	.string "for in these caves?\p"
	.string "Power? Wealth? Infamy?\p"
	.string "... I once had it all.$"


@ 2) Line right before the battle (battle screen; the label is legacy naming).
MeteorFalls_1F_1R_Text_GiovanniOverworldDefeat:
	.string "I, GIOVANNI, Leader of TEAM ROCKET\p"
	.string "will have it all AGAIN!$"

@ 3) Win line, shown before the battle screen closes.
MeteorFalls_1F_1R_Text_GiovanniOverworldVictory:
	.string "GIOVANNI: It seems you have\n"
	.string "already found at least one.\p"
	.string "…\p"
	.string "Hold on to it.\n"
	.string "It is all fleeting.$"

@ 5) Repeats on every later talk.
MeteorFalls_1F_1R_Text_GiovanniPostRematch:
	.string "GIOVANNI: ...$"

@ 4) Hand-over line said while the badge changes hands.
MeteorFalls_1F_1R_Text_GiovanniOneTime:
	.string "GIOVANNI: Well, well. I guess\n"
	.string "you might as well have the last badge\n"
	.string "left from my GYM.$"

@ 4) Badge box shown with the hand-over line.
MeteorFalls_1F_1R_Text_GiovanniReceivedBadge:
	.string "{PLAYER} received the EARTH BADGE\n"
	.string "from GIOVANNI.$"

MeteorFalls_1F_1R_EventScript_RainbowKeyBall::
	lock
	faceplayer
	giveitem ITEM_RAINBOW_KEY
	compare VAR_RESULT, FALSE
	goto_if_eq MeteorFalls_1F_1R_EventScript_RainbowKeyBallNoRoom
	setflag FLAG_ITEM_METEOR_FALLS_1F_1R_RAINBOW_KEY
	setflag FLAG_HIDE_METEOR_FALLS_RAINBOW_KEY
	removeobject VAR_LAST_TALKED
	msgbox MeteorFalls_1F_1R_Text_GiovanniRainbowKeyHm, MSGBOX_DEFAULT
	msgbox MeteorFalls_1F_1R_Text_GiovanniRainbowKeyOdd, MSGBOX_DEFAULT
	msgbox MeteorFalls_1F_1R_Text_GiovanniRainbowKeyLeave, MSGBOX_DEFAULT
	release
	end

MeteorFalls_1F_1R_EventScript_RainbowKeyBallNoRoom::
	msgbox gText_TheBagIsFull, MSGBOX_DEFAULT
	release
	end

MeteorFalls_1F_1R_Text_GiovanniRainbowKeyHm:
	.string "GIOVANNI: What now, child?\p" 
	.string "No, I didn't drop this.\n"
	.string "I don't recognize...$"

MeteorFalls_1F_1R_Text_GiovanniRainbowKeyOdd:
	.string "How odd. It looks familiar,\n"
	.string "but somehow..$"

MeteorFalls_1F_1R_Text_GiovanniRainbowKeyLeave:
	.string "No. it was never mine.\n"
	.string "Take it, and leave.$"

