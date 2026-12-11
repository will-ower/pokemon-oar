VerdanturfTown_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, VerdanturfTown_OnLoad
	map_script MAP_SCRIPT_ON_TRANSITION, VerdanturfTown_OnTransition
	.byte 0

@ WHITNEY is one of the visiting JOHTO leaders: she only stands in town once
@ Norman's call about the visiting GYM LEADERS has played.
VerdanturfTown_OnLoad:
	goto_if_set FLAG_HEARD_ABOUT_VISITING_LEADERS, VerdanturfTown_OnLoad_ShowWhitney
	setflag FLAG_HIDE_VERDANTURF_WHITNEY
	end

VerdanturfTown_OnLoad_ShowWhitney:
	clearflag FLAG_HIDE_VERDANTURF_WHITNEY
	end

VerdanturfTown_OnTransition:
	setflag FLAG_VISITED_VERDANTURF_TOWN
	setvar VAR_CONTEST_HALL_STATE, 0
	end

VerdanturfTown_EventScript_Twin::
	lock
	faceplayer
	goto_if_set FLAG_RUSTURF_TUNNEL_OPENED, VerdanturfTown_EventScript_TwinTunnelOpen
	msgbox VerdanturfTown_Text_ManTryingToDigTunnel, MSGBOX_DEFAULT
	applymovement LOCALID_VERDANTURF_TWIN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	release
	end

VerdanturfTown_EventScript_TwinTunnelOpen::
	msgbox VerdanturfTown_Text_ManDugTunnelForLove, MSGBOX_DEFAULT
	applymovement LOCALID_VERDANTURF_TWIN, Common_Movement_FaceOriginalDirection
	waitmovement 0
	release
	end

VerdanturfTown_EventScript_Man::
	msgbox VerdanturfTown_Text_AirCleanHere, MSGBOX_NPC
	end

VerdanturfTown_EventScript_Camper::
	msgbox VerdanturfTown_Text_MakeBattleTentDebut, MSGBOX_NPC
	end

VerdanturfTown_EventScript_Boy::
	lock
	faceplayer
	goto_if_set FLAG_RUSTURF_TUNNEL_OPENED, VerdanturfTown_EventScript_BoyTunnelOpen
	msgbox VerdanturfTown_Text_GuyTryingToBustThroughCave, MSGBOX_DEFAULT
	release
	end

VerdanturfTown_EventScript_BoyTunnelOpen::
	msgbox VerdanturfTown_Text_EasyToGetToRustboroNow, MSGBOX_DEFAULT
	release
	end

VerdanturfTown_EventScript_TownSign::
	msgbox VerdanturfTown_Text_TownSign, MSGBOX_SIGN
	end

VerdanturfTown_EventScript_WandasHouseSign::
	msgbox VerdanturfTown_Text_WandasHouse, MSGBOX_SIGN
	end

VerdanturfTown_EventScript_BattleTentSign::
	msgbox VerdanturfTown_Text_BattleTentSign, MSGBOX_SIGN
	end

VerdanturfTown_EventScript_RusturfTunnelSign::
	msgbox VerdanturfTown_Text_RusturfTunnelSign, MSGBOX_SIGN
	end

VerdanturfTown_Text_ManTryingToDigTunnel:
	.string "My papa told me.\p"
	.string "He says this tunnel is full of\n"
	.string "timid POKéMON.\p"
	.string "They get all scared of loud noise and\n"
	.string "make a big uproar.\p"
	.string "So they had to stop the big tunnel\n"
	.string "project.\p"
	.string "But there's one man. He's trying to dig\n"
	.string "the tunnel by himself!$"

VerdanturfTown_Text_ManDugTunnelForLove:
	.string "There was a man who dug a tunnel for\n"
	.string "a lady he loved.\p"
	.string "I don't really get it, but hey!$"

VerdanturfTown_Text_AirCleanHere:
	.string "The way the winds blow, volcanic ash\n"
	.string "is never blown in this direction.\p"
	.string "The air is clean and delicious here.\n"
	.string "Living here should do wonders for even\l"
	.string "frail and sickly people.$"

VerdanturfTown_Text_MakeBattleTentDebut:
	.string "My POKéMON and I, we've been riding\n"
	.string "a hot winning streak.\p"
	.string "So I decided to make my BATTLE TENT\n"
	.string "debut in this town.$"

VerdanturfTown_Text_GuyTryingToBustThroughCave:
	.string "Did you see the cave next to the\n"
	.string "POKéMON MART?\p"
	.string "There's a guy in there who's trying to\n"
	.string "bust up boulders so he can bust out\l"
	.string "through to the other side.\p"
	.string "It'd be great if we could go through…\n"
	.string "It'll make it easy to visit RUSTBORO.$"

VerdanturfTown_Text_EasyToGetToRustboroNow:
	.string "That cave next to the POKéMON MART\n"
	.string "is now a tunnel to the other side.\p"
	.string "It's great--it's easy to go shop for\n"
	.string "new DEVON products in RUSTBORO now.$"

VerdanturfTown_Text_TownSign:
	.string "VERDANTURF TOWN\p"
	.string "“The windswept highlands with the\n"
	.string "sweet fragrance of grass.”$"

VerdanturfTown_Text_WandasHouse:
	.string "WANDA'S HOUSE$"

VerdanturfTown_Text_BattleTentSign:
	.string "BATTLE TENT VERDANTURF SITE\n"
	.string "“Feast Your Eyes on Battles!”$"

VerdanturfTown_Text_RusturfTunnelSign:
	.string "RUSTURF TUNNEL\n"
	.string "“Linking RUSTBORO and VERDANTURF\p"
	.string "“The tunnel project has been\n"
	.string "canceled.”$"


VerdanturfTown_EventScript_WhitneyHard::
	lock
	faceplayer
	checktrainerflag TRAINER_WHITNEY_OVERWORLD
	goto_if_eq VAR_RESULT, TRUE, VerdanturfTown_EventScript_WhitneyHardPostBattle
	msgbox VerdanturfTown_Text_WhitneyHardGreeting, MSGBOX_DEFAULT
	trainerbattle_single TRAINER_WHITNEY_OVERWORLD, VerdanturfTown_Text_WhitneyHardBattleIntro, VerdanturfTown_Text_WhitneyHardBeaten, VerdanturfTown_EventScript_WhitneyHardDefeated
	release
	end

@ 4) Badge hand-over, straight after the win.
VerdanturfTown_EventScript_WhitneyHardDefeated::
	msgbox VerdanturfTown_Text_WhitneyHardOneTime, MSGBOX_DEFAULT
	message VerdanturfTown_Text_WhitneyHardReceivedBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	closemessage
	release
	end

@ 5) Dialogue repeated on every talk after the badge.
VerdanturfTown_EventScript_WhitneyHardPostBattle::
	msgbox VerdanturfTown_Text_WhitneyHardAfterBattle, MSGBOX_AUTOCLOSE
	end

@ 1) Intro line on the first talk (field text box).
VerdanturfTown_Text_WhitneyHardGreeting:
	.string "WHITNEY: Hi! I'm WHITNEY,\n"
	.string "a GYM LEADER from JOHTO!\p"
	.string "I came to visit because I heard\n"
	.string "there were cute POKéMON here\p"
	.string "in Hoenn!$"

@ 2) Line right before the battle (battle screen).
VerdanturfTown_Text_WhitneyHardBattleIntro:
	.string "Cute can be tough too! You'll see!$"

@ 3) Win line, shown before the battle screen closes.
VerdanturfTown_Text_WhitneyHardBeaten:
	.string "WHITNEY: Waaah! You beat me!...\p"
	.string "... Kidding! That was a great battle!$"

@ No slot prints a line for a beaten player: trainerbattle_single leaves
@ victoryText NULL. Kept here for the dialogue pass.
VerdanturfTown_Text_WhitneyHardLeaderWon:
	.string "WHITNEY: See? Cute can be tough!$"

@ 5) Repeats on every later talk.
VerdanturfTown_Text_WhitneyHardAfterBattle:
	.string "WHITNEY: I'm going to catch some\n"
	.string "cute HOENN POKéMON before I go home!$"

@ 4) Hand-over line said while the badge changes hands.
VerdanturfTown_Text_WhitneyHardOneTime:
	.string "WHITNEY: Well it's not pink,\n"
	.string "but it's still cute! Right?$"

@ 4) Badge box shown with the hand-over line.
VerdanturfTown_Text_WhitneyHardReceivedBadge:
	.string "{PLAYER} received the PLAIN BADGE\n"
	.string "from WHITNEY.$"
