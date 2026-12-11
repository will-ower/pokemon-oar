FallarborTown_MoveRelearnersHouse_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, FallarborTown_MoveRelearnersHouse_OnTransition
	.byte 0

@ The LUVDISC stays with the tutors, so its hide flag follows
@ FLAG_FALLARBOR_TUTOR_FREE rather than a separate one-off write.
FallarborTown_MoveRelearnersHouse_OnTransition:
	goto_if_set FLAG_FALLARBOR_TUTOR_FREE, FallarborTown_MoveRelearnersHouse_EventScript_LuvdiscStays
	setflag FLAG_HIDE_FALLARBOR_LUVDISC
	end

FallarborTown_MoveRelearnersHouse_EventScript_LuvdiscStays:
	clearflag FLAG_HIDE_FALLARBOR_LUVDISC
	end

FallarborTown_MoveRelearnersHouse_EventScript_MoveRelearner::
	lockall
	applymovement LOCALID_MOVE_RELEARNER, Common_Movement_FacePlayer
	waitmovement 0
	goto_if_set FLAG_FALLARBOR_TUTOR_FREE, FallarborTown_MoveRelearnersHouse_EventScript_AskTeachMove
	goto_if_set FLAG_TEMP_1, FallarborTown_MoveRelearnersHouse_EventScript_AskTeachMove
	msgbox FallarborTown_MoveRelearnersHouse_Text_ImTheMoveTutor, MSGBOX_DEFAULT
	setflag FLAG_TEMP_1
	goto FallarborTown_MoveRelearnersHouse_EventScript_AskTeachMove
	end

FallarborTown_MoveRelearnersHouse_EventScript_AskTeachMove::
	goto_if_set FLAG_FALLARBOR_TUTOR_FREE, FallarborTown_MoveRelearnersHouse_EventScript_ChooseMon
	specialvar VAR_RESULT, ScriptPartyHasShinyLuvdisc
	goto_if_eq VAR_RESULT, TRUE, FallarborTown_MoveRelearnersHouse_EventScript_OfferShinyLuvdisc
FallarborTown_MoveRelearnersHouse_EventScript_CheckHeartScale::
	checkitem ITEM_HEART_SCALE
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	msgbox FallarborTown_MoveRelearnersHouse_Text_ThatsAHeartScaleWantMeToTeachMove, MSGBOX_YESNO
	switch VAR_RESULT
	case NO, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	goto FallarborTown_MoveRelearnersHouse_EventScript_TeachTutorMoves
	end

@ Level-up moves, egg moves and TM moves are all free from the summary screen's
@ relearner, so this NPC only has to cover the one pool the player cannot reach
@ any other way.
FallarborTown_MoveRelearnersHouse_EventScript_TeachTutorMoves::
	setmoverelearnerstate MOVE_RELEARNER_TUTOR_MOVES
	goto FallarborTown_MoveRelearnersHouse_EventScript_ChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_OfferShinyLuvdisc::
	msgbox FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, FallarborTown_MoveRelearnersHouse_EventScript_CheckHeartScale
	specialvar VAR_RESULT, ScriptTakeShinyLuvdisc
	goto_if_eq VAR_RESULT, 2, FallarborTown_MoveRelearnersHouse_EventScript_ShinyLuvdiscIsLastMon
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_CheckHeartScale
	setflag FLAG_FALLARBOR_TUTOR_FREE
	msgbox FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscAccepted, MSGBOX_DEFAULT
	call FallarborTown_MoveRelearnersHouse_EventScript_ShowLuvdisc
	goto FallarborTown_MoveRelearnersHouse_EventScript_ChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_ShinyLuvdiscIsLastMon::
	msgbox FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscLastMon, MSGBOX_DEFAULT
	goto FallarborTown_MoveRelearnersHouse_EventScript_CheckHeartScale
	end

FallarborTown_MoveRelearnersHouse_EventScript_ChooseMon::
	msgbox FallarborTown_MoveRelearnersHouse_Text_TutorWhichMon, MSGBOX_DEFAULT
	chooseboxmon SELECT_PC_MON_MOVE_RELEARNER
	waitstate
	goto_if_eq VAR_0x8004, PARTY_NOTHING_CHOSEN, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	special IsSelectedMonEgg
	goto_if_eq VAR_RESULT, TRUE, FallarborTown_MoveRelearnersHouse_EventScript_CantTeachEgg
	special Special_HasMoveToRelearn
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_NoMoveToTeachMon
	goto FallarborTown_MoveRelearnersHouse_EventScript_ChooseMove
	end

FallarborTown_MoveRelearnersHouse_EventScript_ChooseMove::
	msgbox FallarborTown_MoveRelearnersHouse_Text_TeachWhichMove, MSGBOX_DEFAULT
	special TeachMoveRelearnerMove
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_ChooseMon
	goto_if_set FLAG_FALLARBOR_TUTOR_FREE, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	msgbox FallarborTown_MoveRelearnersHouse_Text_HandedOverHeartScale, MSGBOX_DEFAULT
	removeitem ITEM_HEART_SCALE
	goto FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	end

FallarborTown_MoveRelearnersHouse_EventScript_NoMoveToTeachMon::
	msgbox FallarborTown_MoveRelearnersHouse_Text_DontHaveMoveToTeachPokemon, MSGBOX_DEFAULT
	goto FallarborTown_MoveRelearnersHouse_EventScript_ChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_CantTeachEgg::
	msgbox FallarborTown_MoveRelearnersHouse_Text_CantTeachEgg, MSGBOX_DEFAULT
	goto FallarborTown_MoveRelearnersHouse_EventScript_ChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale::
	goto_if_set FLAG_FALLARBOR_TUTOR_FREE, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackFree
	msgbox FallarborTown_MoveRelearnersHouse_Text_ComeBackWithHeartScale, MSGBOX_DEFAULT
	releaseall
	end

FallarborTown_MoveRelearnersHouse_EventScript_ComeBackFree::
	msgbox FallarborTown_MoveRelearnersHouse_Text_ComeBackFree, MSGBOX_DEFAULT
	releaseall
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggMoveTutor::
	lockall
	faceplayer
	goto_if_unset FLAG_BADGE04_GET, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorNotReady
	goto_if_set FLAG_FALLARBOR_TUTOR_FREE, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorFreeIntro
	specialvar VAR_RESULT, ScriptPartyHasShinyLuvdisc
	goto_if_eq VAR_RESULT, TRUE, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorOfferShinyLuvdisc
FallarborTown_MoveRelearnersHouse_EventScript_EggTutorCheckHeartScale::
	checkitem ITEM_HEART_SCALE
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	msgbox FallarborTown_MoveRelearnersHouse_Text_EggTutorIntro, MSGBOX_YESNO
	switch VAR_RESULT
	case NO, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	goto FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorFreeIntro::
	msgbox FallarborTown_MoveRelearnersHouse_Text_EggTutorFreeIntro, MSGBOX_DEFAULT
	goto FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorOfferShinyLuvdisc::
	msgbox FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorCheckHeartScale
	specialvar VAR_RESULT, ScriptTakeShinyLuvdisc
	goto_if_eq VAR_RESULT, 2, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorShinyLuvdiscIsLastMon
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorCheckHeartScale
	setflag FLAG_FALLARBOR_TUTOR_FREE
	msgbox FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscAccepted, MSGBOX_DEFAULT
	call FallarborTown_MoveRelearnersHouse_EventScript_ShowLuvdisc
	goto FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorShinyLuvdiscIsLastMon::
	msgbox FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscLastMon, MSGBOX_DEFAULT
	goto FallarborTown_MoveRelearnersHouse_EventScript_EggTutorCheckHeartScale
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMon::
	msgbox FallarborTown_MoveRelearnersHouse_Text_TutorWhichMon, MSGBOX_DEFAULT
	setmoverelearnerstate MOVE_RELEARNER_EGG_MOVES
	chooseboxmon SELECT_PC_MON_MOVE_RELEARNER
	waitstate
	goto_if_eq VAR_0x8004, PARTY_NOTHING_CHOSEN, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	special IsSelectedMonEgg
	goto_if_eq VAR_RESULT, TRUE, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorCantTeachEgg
	special Special_HasMoveToRelearn
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorNoMoveToTeachMon
	goto FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMove
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMove::
	msgbox FallarborTown_MoveRelearnersHouse_Text_TeachWhichMove, MSGBOX_DEFAULT
	special TeachMoveRelearnerMove
	goto_if_eq VAR_RESULT, FALSE, FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMon
	goto_if_set FLAG_FALLARBOR_TUTOR_FREE, FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	msgbox FallarborTown_MoveRelearnersHouse_Text_HandedOverHeartScale, MSGBOX_DEFAULT
	removeitem ITEM_HEART_SCALE
	goto FallarborTown_MoveRelearnersHouse_EventScript_ComeBackWithHeartScale
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorNoMoveToTeachMon::
	msgbox FallarborTown_MoveRelearnersHouse_Text_DontHaveMoveToTeachPokemon, MSGBOX_DEFAULT
	goto FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorCantTeachEgg::
	msgbox FallarborTown_MoveRelearnersHouse_Text_CantTeachEgg, MSGBOX_DEFAULT
	goto FallarborTown_MoveRelearnersHouse_EventScript_EggTutorChooseMon
	end

FallarborTown_MoveRelearnersHouse_EventScript_EggTutorNotReady::
	msgbox FallarborTown_MoveRelearnersHouse_Text_EggTutorNotReady, MSGBOX_DEFAULT
	releaseall
	end

@ Both tutors hand the LUVDISC over through this, so it appears in the room
@ immediately instead of only on the next visit.
FallarborTown_MoveRelearnersHouse_EventScript_ShowLuvdisc::
	clearflag FLAG_HIDE_FALLARBOR_LUVDISC
	addobject LOCALID_FALLARBOR_LUVDISC
	return

FallarborTown_MoveRelearnersHouse_EventScript_Luvdisc::
	msgbox FallarborTown_MoveRelearnersHouse_Text_Luvdisc, MSGBOX_NPC
	end

FallarborTown_MoveRelearnersHouse_EventScript_Painting::
	msgbox FallarborTown_MoveRelearnersHouse_Text_Painting, MSGBOX_DEFAULT
	end

FallarborTown_MoveRelearnersHouse_Text_Painting:
	.string "A painting of a sparkling LUVDISC.$"

FallarborTown_MoveRelearnersHouse_Text_Luvdisc:
	.string "LUVDISC is drifting\n"
	.string "happily around the room.$"

FallarborTown_MoveRelearnersHouse_Text_ImTheMoveTutor:
	.string "I'm the MOVE TUTOR.\p"
	.string "I teach the moves a POKéMON can\n"
	.string "only learn from someone who knows\l"
	.string "them - not from leveling up.\p"
	.string "I can teach a move to a POKéMON\n"
	.string "of yours if you'd like.\p"
	.string "I'll do it for a HEART SCALE.\n"
	.string "I'm collecting those now.$"

FallarborTown_MoveRelearnersHouse_Text_ThatsAHeartScaleWantMeToTeachMove:
	.string "Oh! That's it! That's an honest to\n"
	.string "goodness HEART SCALE!\p"
	.string "Let me guess, you want me to teach\n"
	.string "a move?$"

FallarborTown_MoveRelearnersHouse_Text_TutorWhichMon:
	.string "Which POKéMON needs tutoring?$"

FallarborTown_MoveRelearnersHouse_Text_TeachWhichMove:
	.string "Which move should I teach?$"

FallarborTown_MoveRelearnersHouse_Text_DontHaveMoveToTeachPokemon:
	.string "Sorry…\p"
	.string "It doesn't appear as if I have any move\n"
	.string "I can teach that POKéMON.$"

FallarborTown_MoveRelearnersHouse_Text_HandedOverHeartScale:
	.string "{PLAYER} handed over one HEART SCALE\n"
	.string "in exchange.$"

FallarborTown_MoveRelearnersHouse_Text_ComeBackWithHeartScale:
	.string "If your POKéMON need to learn a move,\n"
	.string "come back with a HEART SCALE.$"

FallarborTown_MoveRelearnersHouse_Text_CantTeachEgg:
	.string "Hunh? There isn't a single move that\n"
	.string "I can teach an EGG.$"

FallarborTown_MoveRelearnersHouse_Text_EggTutorIntro:
	.string "I study moves POKéMON inherit\n"
	.string "from their parents.\p"
	.string "For one HEART SCALE, I can teach\n"
	.string "EGG MOVES to your Pokémon.\p"
	.string "Would you like me to teach a move?$"

FallarborTown_MoveRelearnersHouse_Text_EggTutorNotReady:
	.string "EGG MOVES are precious knowledge.\n"
	.string "Come back with more badges,\p"
	.string "then I will teach your Pokémon.$"

@ The field box shows two lines and never scrolls on its own, so the deal is
@ split into two-line pages; the four-line single page pushed the question off
@ the box.
FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscOffer:
	.string "Is that... A golden LUVDISC?!\p"
	.string "It's so striking!\n"
	.string "Maybe we can make a deal?\p"
	.string "If you let us care for the\n"
	.string "LUVDISC here in Fallarbor,\l"
	.string "we could tutor your Pokémon\l"
	.string "for free!\p"
	.string "Give them your shiny LUVDISC?$"

FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscAccepted:
	.string "Wow! It's simply stunning!\p"
	.string "Not to worry, it will live\n"
	.string "a lavish life!\p"
	.string "From now on, our tutoring is free.$"

FallarborTown_MoveRelearnersHouse_Text_ShinyLuvdiscLastMon:
	.string "We can't take your last POKéMON.$"

FallarborTown_MoveRelearnersHouse_Text_ComeBackFree:
	.string "Come back anytime,\n"
	.string "LUVDISC loves when you visit.$"

FallarborTown_MoveRelearnersHouse_Text_EggTutorFreeIntro:
	.string "That shiny LUVDISC is inspiring..\p"
	.string "For your POKeMON, we will tutor\n"
	.string "for free. Always.$"

