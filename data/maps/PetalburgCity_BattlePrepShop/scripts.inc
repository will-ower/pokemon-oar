PetalburgCity_BattlePrepShop_MapScripts::
	.byte 0

PetalburgCity_BattlePrepShop_EventScript_ShopClerk::
	lock
	faceplayer
	@ Badge check first
	goto_if_unset FLAG_BADGE05_GET, PetalburgCity_BattlePrepShop_EventScript_PreBadge
	@ Player has the Balance Badge - open shop
	goto_if_set FLAG_BATTLE_PREP_OPENED, PetalburgCity_BattlePrepShop_EventScript_ShopOpen
	@ First time with badge: recognition speech
	setflag FLAG_BATTLE_PREP_OPENED
	msgbox PetalburgCity_BattlePrepShop_Text_Recognition, MSGBOX_DEFAULT
	goto PetalburgCity_BattlePrepShop_EventScript_ShopOpen
	end

PetalburgCity_BattlePrepShop_EventScript_ShopOpen::
	message gText_HowMayIServeYou
	waitmessage
	pokemart PetalburgCity_BattlePrepShop_Pokemart
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

PetalburgCity_BattlePrepShop_EventScript_PreBadge::
	@ No Balance Badge yet
	goto_if_set FLAG_MET_BATTLE_PREP_CLERK, PetalburgCity_BattlePrepShop_EventScript_PreBadgeReturn
	setflag FLAG_MET_BATTLE_PREP_CLERK
	msgbox PetalburgCity_BattlePrepShop_Text_Intro, MSGBOX_DEFAULT
	release
	end

PetalburgCity_BattlePrepShop_EventScript_PreBadgeReturn::
	msgbox PetalburgCity_BattlePrepShop_Text_NotYet, MSGBOX_DEFAULT
	release
	end

	.align 2
PetalburgCity_BattlePrepShop_Pokemart:
	.2byte ITEM_ABILITY_CAPSULE
	.2byte ITEM_LEFTOVERS
	.2byte ITEM_SHELL_BELL
	.2byte ITEM_MUSCLE_BAND
	.2byte ITEM_WISE_GLASSES
	.2byte ITEM_BLACK_BELT
	.2byte ITEM_SCOPE_LENS
	.2byte ITEM_ROCKY_HELMET
	.2byte ITEM_EVIOLITE
	@ Held items, cumulative from earlier towns.
	.2byte ITEM_FOCUS_SASH
	.2byte ITEM_AIR_BALLOON
	.2byte ITEM_ADRENALINE_ORB
	.2byte ITEM_WIDE_LENS
	.2byte ITEM_ZOOM_LENS
	.2byte ITEM_METRONOME
	.2byte ITEM_GRIP_CLAW
	.2byte ITEM_BINDING_BAND
	.2byte ITEM_PROTECTIVE_PADS
	.2byte ITEM_SAFETY_GOGGLES
	.2byte ITEM_RED_CARD
	.2byte ITEM_FLAME_ORB
	.2byte ITEM_CHOICE_SCARF
	.2byte ITEM_TOXIC_ORB
	.2byte ITEM_LOADED_DICE
	.2byte ITEM_ASSAULT_VEST
	.2byte ITEM_CLEAR_AMULET
	.2byte ITEM_LIFE_ORB
	.2byte ITEM_EXPERT_BELT
	.2byte ITEM_THROAT_SPRAY
	pokemartlistend

PetalburgCity_BattlePrepShop_Text_Intro:
	.string "Ha - another young TRAINER.\n"
	.string "I used to be one myself, you know.\p"
	.string "Competed on the circuit for years.\n"
	.string "Saw TRAINERS rise and fall based\l"
	.string "on one thing: preparation.\p"
	.string "So I retired and opened this shop.\n"
	.string "High-end gear for serious battlers.\p"
	.string "But I don't sell to just anyone.\n"
	.string "Prove yourself - earn NORMAN's\l"
	.string "BALANCE BADGE - then come back.\p"
	.string "I'll know you've got the foundation\n"
	.string "when I see that badge.$"

PetalburgCity_BattlePrepShop_Text_NotYet:
	.string "Still working on that BALANCE\n"
	.string "BADGE?\p"
	.string "NORMAN doesn't hand those out\n"
	.string "lightly. Keep at it.$"

PetalburgCity_BattlePrepShop_Text_Recognition:
	.string "Hold on - is that NORMAN's badge?\p"
	.string "The BALANCE BADGE. That man hasn't\n"
	.string "given one of those out in years.\l"
	.string "He's the real deal.\p"
	.string "Which means you are too.\n"
	.string "Welcome to the shop.$"
