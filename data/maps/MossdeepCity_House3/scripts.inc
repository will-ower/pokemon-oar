MossdeepCity_House3_MapScripts::
	.byte 0

MossdeepCity_House3_EventScript_PPMaxFisherman::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_PP_MAX, MossdeepCity_House3_EventScript_ReceivedPPMax
	msgbox MossdeepCity_House3_Text_TheSeaTookMyCastingArm, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, MossdeepCity_House3_EventScript_DeclinePPMax
	msgbox MossdeepCity_House3_Text_PPMaxIsWastedOnMe, MSGBOX_DEFAULT
	giveitem ITEM_PP_MAX
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_PP_MAX
	msgbox MossdeepCity_House3_Text_ExplainPPMax, MSGBOX_DEFAULT
	release
	end

MossdeepCity_House3_EventScript_ReceivedPPMax::
	msgbox MossdeepCity_House3_Text_HowsThatPPMax, MSGBOX_DEFAULT
	release
	end

MossdeepCity_House3_EventScript_DeclinePPMax::
	msgbox MossdeepCity_House3_Text_DontYouLikeFreeThings, MSGBOX_DEFAULT
	release
	end

MossdeepCity_House3_Text_TheSeaTookMyCastingArm:
	.string "Hey there, TRAINER!\n"
	.string "The sea and I go back a long way.\p"
	.string "Too long, maybe. My arms can't cast\n"
	.string "a line any more.\p"
	.string "You want what's left in my tackle\n"
	.string "box, don't you?$"

MossdeepCity_House3_Text_PPMaxIsWastedOnMe:
	.string "You bet, you bet!\n"
	.string "A PP MAX is worth more than a bite.\p"
	.string "Here, take it off my hands.$"

MossdeepCity_House3_Text_ExplainPPMax:
	.string "A PP MAX restores all the PP of\n"
	.string "one move.\p"
	.string "Save it for the move your POKéMON\n"
	.string "leans on the most.$"

MossdeepCity_House3_Text_DontYouLikeFreeThings:
	.string "Hunh?\n"
	.string "Don't you like free things?$"

MossdeepCity_House3_Text_HowsThatPPMax:
	.string "How's that PP MAX treating you?\p"
	.string "Use it on whichever POKéMON keeps\n"
	.string "running out of moves.$"

