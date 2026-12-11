DewfordTown_House1_MapScripts::
	.byte 0

DewfordTown_House1_EventScript_Man::
	lock
	faceplayer
	msgbox DewfordTown_House1_Text_LotToBeSaidForLivingOnIsland, MSGBOX_DEFAULT
DewfordTown_House1_EventScript_OfferJuice:
	msgbox DewfordTown_House1_Text_SellJuice, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, DewfordTown_House1_EventScript_DeclineJuice
DewfordTown_House1_EventScript_ConfirmJuice:
	msgbox DewfordTown_House1_Text_JuicePrice, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, DewfordTown_House1_EventScript_DeclineJuice
	checkmoney 300
	goto_if_eq VAR_RESULT, FALSE, DewfordTown_House1_EventScript_NotEnoughMoney
	checkitemspace ITEM_BERRY_JUICE, 1
	goto_if_eq VAR_RESULT, FALSE, DewfordTown_House1_EventScript_BagFull
	removemoney 300
	additem ITEM_BERRY_JUICE, 1
	msgbox DewfordTown_House1_Text_JuiceThankYou, MSGBOX_DEFAULT
	msgbox DewfordTown_House1_Text_JuiceAnythingElse, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, DewfordTown_House1_EventScript_ConfirmJuice
DewfordTown_House1_EventScript_DeclineJuice::
	msgbox DewfordTown_House1_Text_JuiceNotToWorry, MSGBOX_DEFAULT
	release
	end

DewfordTown_House1_EventScript_NotEnoughMoney::
	msgbox DewfordTown_House1_Text_JuiceNotEnoughMoney, MSGBOX_DEFAULT
	release
	end

DewfordTown_House1_EventScript_BagFull::
	msgbox gText_TheBagIsFull, MSGBOX_DEFAULT
	release
	end

DewfordTown_House1_EventScript_Woman::
	msgbox DewfordTown_House1_Text_LifeGoesSlowlyOnIsland, MSGBOX_NPC
	end

DewfordTown_House1_EventScript_Zigzagoon::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_ZIGZAGOON, CRY_MODE_NORMAL
	msgbox DewfordTown_House1_Text_Zigzagoon, MSGBOX_DEFAULT
	waitmoncry
	release
	end

DewfordTown_House1_Text_LotToBeSaidForLivingOnIsland:
	.string "There's a lot to be said for living on\n"
	.string "a small island like this in harmony with\l"
	.string "POKéMON and the family.$"

DewfordTown_House1_Text_SellJuice:
	.string "For example, I sell the extra\n"
	.string "BERRY JUICE the local SHUCKLE make.\p"
	.string "Would you like to buy some?$"	

DewfordTown_House1_Text_JuicePrice:
	.string "I can sell you one for ¥300.\n"
	.string "How about it?$"

DewfordTown_House1_Text_JuiceThankYou:
	.string "Thank you! Here you go.$"

DewfordTown_House1_Text_JuiceAnythingElse:
	.string "Would you like another?$"

DewfordTown_House1_Text_JuiceNotToWorry:
	.string "Not to worry, it'll be here.$"

DewfordTown_House1_Text_JuiceNotEnoughMoney:
	.string "Oh, you don't have enough money.\p"
	.string "Not to worry, it'll be here.$"

DewfordTown_House1_Text_LifeGoesSlowlyOnIsland:
	.string "I left the major port of SLATEPORT\n"
	.string "CITY when I married my husband here.\p"
	.string "Life goes by slowly on this little\n"
	.string "island. But being surrounded by the\l"
	.string "beautiful sea--that's happiness, too.$"

DewfordTown_House1_Text_Zigzagoon:
	.string "ZIGZAGOON: Guguuh!$"

