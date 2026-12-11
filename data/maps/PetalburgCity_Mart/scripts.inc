PetalburgCity_Mart_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, PetalburgCity_Mart_OnTransition
	.byte 0

@ The man starts on the TM machine's access tile (9,3) and object positions reset
@ on every map load. Once his first talk has moved him aside, keep him on the
@ tile he was moved to instead of putting him back in front of the machine.
PetalburgCity_Mart_OnTransition:
	call_if_set FLAG_PETALBURG_MART_MAN_CHECKLIST, PetalburgCity_Mart_EventScript_ManStayAside
	end

PetalburgCity_Mart_EventScript_ManStayAside::
	setobjectxyperm LOCALID_PETALBURG_MART_MAN, 9, 5
	setobjectmovementtype LOCALID_PETALBURG_MART_MAN, MOVEMENT_TYPE_FACE_RIGHT
	return

PetalburgCity_Mart_EventScript_Clerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart PetalburgCity_Mart_Pokemart
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
PetalburgCity_Mart_Pokemart:
	.2byte ITEM_POKE_BALL
	.2byte ITEM_GREAT_BALL
	.2byte ITEM_POTION
	.2byte ITEM_SUPER_POTION
	.2byte ITEM_ANTIDOTE
	.2byte ITEM_PARALYZE_HEAL
	.2byte ITEM_AWAKENING
	.2byte ITEM_ESCAPE_ROPE
	.2byte ITEM_REPEL
	.2byte ITEM_X_SPEED
	.2byte ITEM_X_ATTACK
	.2byte ITEM_X_DEFENSE
	.2byte ITEM_ORANGE_MAIL
	pokemartlistend

PetalburgCity_Mart_EventScript_BattleItemClerk::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart PetalburgCity_Mart_Pokemart_BattleItems
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
PetalburgCity_Mart_Pokemart_BattleItems:
	.2byte ITEM_FOCUS_SASH
	.2byte ITEM_AIR_BALLOON
	pokemartlistend

PetalburgCity_Mart_EventScript_Woman::
	msgbox PetalburgCity_Mart_Text_WeakWillGrowStronger, MSGBOX_NPC
	end

PetalburgCity_Mart_EventScript_Boy::
	msgbox PetalburgCity_Mart_Text_RepelIsUseful, MSGBOX_NPC
	end

PetalburgCity_Mart_EventScript_Man::
	lock
	faceplayer
	goto_if_set FLAG_PETALBURG_MART_MAN_CHECKLIST, PetalburgCity_Mart_EventScript_ManCheckList
	msgbox PetalburgCity_Mart_Text_TakeSomeAntidotesWithYou, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_MART_MAN, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	delay 16
	applymovement LOCALID_PETALBURG_MART_MAN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PetalburgCity_Mart_Text_ExcuseMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_MART_MAN, PetalburgCity_Mart_Movement_ManStepAside
	waitmovement 0
	@ Clamp his post: the walk is blocked when the player stands on (9,4).
	setobjectxy LOCALID_PETALBURG_MART_MAN, 9, 5
	setobjectmovementtype LOCALID_PETALBURG_MART_MAN, MOVEMENT_TYPE_FACE_RIGHT
	setflag FLAG_PETALBURG_MART_MAN_CHECKLIST
	release
	end

@ The flag also resets his position on every later map load, so this branch
@ never has to move him again.
PetalburgCity_Mart_EventScript_ManCheckList::
	msgbox PetalburgCity_Mart_Text_CheckList, MSGBOX_DEFAULT
	release
	end

PetalburgCity_Mart_Movement_ManStepAside:
	walk_down
	walk_down
	face_right
	step_end

PetalburgCity_Mart_Text_WeakWillGrowStronger:
	.string "Even if a POKéMON is weak now,\n"
	.string "it will grow stronger.\p"
	.string "The most important thing is love!\n"
	.string "Love for your POKéMON!$"

PetalburgCity_Mart_Text_RepelIsUseful:
	.string "The LEAGUE just had these\n"
	.string "TM vending machines installed\p"
	.string "in every MART! It updates with\n"
	.string "your badge count, how cool!$"

PetalburgCity_Mart_Text_TakeSomeAntidotesWithYou:
	.string "These new machines are a great\n"
	.string "help for all trainers.\p"
	.string "Make sure to check back\n"
	.string "occasionally for new TMs.$"

PetalburgCity_Mart_Text_ExcuseMe:
	.string "Excuse me.$"

PetalburgCity_Mart_Text_CheckList:
	.string "Hm...Let's see. REPEL, ANTIDOTE...\p"
	.string "What else?$"
