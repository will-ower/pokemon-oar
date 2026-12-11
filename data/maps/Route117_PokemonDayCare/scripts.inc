Route117_PokemonDayCare_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route117_PokemonDayCare_OnTransition
	.byte 0

Route117_PokemonDayCare_OnTransition:
	setflag FLAG_LANDMARK_POKEMON_DAYCARE
	end

Route117_PokemonDayCare_EventScript_GroomMon::
	lock
	faceplayer
	goto_if_set FLAG_DAILY_DAYCARE_GROOMING, Route117_PokemonDayCare_EventScript_AlreadyGroomed
	msgbox Route117_PokemonDayCare_Text_LikeMeToGroomMon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route117_PokemonDayCare_EventScript_DeclineGrooming
	msgbox Route117_PokemonDayCare_Text_GroomWhichOne
	special ChoosePartyMon
	lock
	faceplayer
	goto_if_ge VAR_0x8004, PARTY_SIZE, Route117_PokemonDayCare_EventScript_DeclineGrooming
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, Route117_PokemonDayCare_EventScript_CantGroomEgg
	msgbox Route117_PokemonDayCare_Text_LookingNiceInNoTime
	closemessage
	fadescreen FADE_TO_BLACK
	playfanfare MUS_HEAL
	waitfanfare
	special DaisyMassageServices
	fadescreen FADE_FROM_BLACK
	special BufferMonNickname
	msgbox Route117_PokemonDayCare_Text_ThereYouGoAllDone
	release
	end

Route117_PokemonDayCare_EventScript_CantGroomEgg::
	msgbox Route117_PokemonDayCare_Text_CantGroomAnEgg
	release
	end

Route117_PokemonDayCare_EventScript_DeclineGrooming::
	msgbox Route117_PokemonDayCare_Text_DontNeedAnyGrooming
	release
	end

Route117_PokemonDayCare_EventScript_AlreadyGroomed::
	msgbox Route117_PokemonDayCare_Text_AlreadyGroomedToday
	release
	end

Route117_PokemonDayCare_EventScript_RateMonFriendship::
	msgbox Route117_PokemonDayCare_Text_MayISeeFirstMon
	specialvar VAR_RESULT, GetLeadMonFriendship
	switch VAR_RESULT
	case 0, Route117_PokemonDayCare_EventScript_MonFriendshipLowest
	case 1, Route117_PokemonDayCare_EventScript_MonFriendshipLower
	case 2, Route117_PokemonDayCare_EventScript_MonFriendshipLow
	case 3, Route117_PokemonDayCare_EventScript_MonFriendshipMid
	case 4, Route117_PokemonDayCare_EventScript_MonFriendshipHigh
	case 5, Route117_PokemonDayCare_EventScript_MonFriendshipHigher
	case 6, Route117_PokemonDayCare_EventScript_MonFriendshipHighest
	end

Route117_PokemonDayCare_EventScript_MonFriendshipLowest::
	msgbox Route117_PokemonDayCare_Text_WhyWouldMonHateYouSoMuch
	release
	end

Route117_PokemonDayCare_EventScript_MonFriendshipLower::
	msgbox Route117_PokemonDayCare_Text_DontLikeWayItGlaresAtYou
	release
	end

Route117_PokemonDayCare_EventScript_MonFriendshipLow::
	msgbox Route117_PokemonDayCare_Text_NotFamiliarWithYouYet
	release
	end

Route117_PokemonDayCare_EventScript_MonFriendshipMid::
	msgbox Route117_PokemonDayCare_Text_ItsWarmingUpToYou
	release
	end

Route117_PokemonDayCare_EventScript_MonFriendshipHigh::
	msgbox Route117_PokemonDayCare_Text_ItsQuiteFriendly
	release
	end

Route117_PokemonDayCare_EventScript_MonFriendshipHigher::
	msgbox Route117_PokemonDayCare_Text_ItLooksVeryHappy
	release
	end

Route117_PokemonDayCare_EventScript_MonFriendshipHighest::
	msgbox Route117_PokemonDayCare_Text_CouldntLoveYouMore
	release
	end

Route117_PokemonDayCare_Text_LikeMeToGroomMon::
	.string "Oh, your POKéMON are a little dirty.\p"
	.string "Would you like me to groom one?$"

Route117_PokemonDayCare_Text_DontNeedAnyGrooming::
	.string "You don't need any grooming done?\n"
	.string "If you change your mind, I'll be here.$"

Route117_PokemonDayCare_Text_GroomWhichOne::
	.string "Which one should I groom?$"

Route117_PokemonDayCare_Text_LookingNiceInNoTime::
	.string "Okay, I'll get it looking\n"
	.string "nice in no time!$"

Route117_PokemonDayCare_Text_ThereYouGoAllDone::
#ifdef BUGFIX @ The localizers missed what should be a textcolor change in the localizations.
	.string "{COLOR DARK_GRAY}{STR_VAR_1} looks dreamily content…\p"
	.string "There you go! All done.\n"
#else @ In the JP games, gender-based text used a different font instead of different colors.
	.string "{FONT_NORMAL}{STR_VAR_1} looks dreamily content…\p"
	.string "{FONT_FEMALE}DAISY: There you go! All done.\n"
#endif
	.string "See? Doesn't it look nice?\p"
	.string "Giggle…\n"
	.string "It's such a cute POKéMON.$"

Route117_PokemonDayCare_Text_AlreadyGroomedToday::
	.string "I've already groomed one of your\n"
	.string "POKéMON today.\p"
	.string "Come back tomorrow and I'll be\n"
	.string "happy to do another.$"

Route117_PokemonDayCare_Text_CantGroomAnEgg::
	.string "Oh, sorry. I honestly can't\n"
	.string "groom an EGG.$"

Route117_PokemonDayCare_Text_MayISeeFirstMon::
	.string "Your POKéMON grow to love\n"
	.string "you if you raise them with love.\p"
	.string "For example, {PLAYER}, may I see\n"
	.string "your first POKéMON?$"

Route117_PokemonDayCare_Text_CouldntLoveYouMore::
	.string "It couldn't possibly love you\n"
	.string "any more than it does now.\p"
	.string "Your POKéMON is happy beyond\n"
	.string "words.$"

Route117_PokemonDayCare_Text_ItLooksVeryHappy::
	.string "It looks very happy.\p"
	.string "I wish everyone could see this and\n"
	.string "learn something from it.$"

Route117_PokemonDayCare_Text_ItsQuiteFriendly::
	.string "It's quite friendly with you.\n"
	.string "Keep being good to it!$"

Route117_PokemonDayCare_Text_ItsWarmingUpToYou::
	.string "It's warming up to you.\n"
	.string "Trust must be growing between you.$"

Route117_PokemonDayCare_Text_NotFamiliarWithYouYet::
	.string "It's not quite familiar with you\n"
	.string "yet.\p"
	.string "POKéMON are all quite wary when\n"
	.string "you first get them.$"

Route117_PokemonDayCare_Text_DontLikeWayItGlaresAtYou::
	.string "{PLAYER}, I don't like the way it\n"
	.string "glares at you.\p"
	.string "Could you try being a little nicer\n"
	.string "to it?$"

Route117_PokemonDayCare_Text_WhyWouldMonHateYouSoMuch::
	.string "…Um, it's not easy for me to say\n"
	.string "this, but…\p"
	.string "Is there some reason why your\n"
	.string "POKéMON would hate you so much?$"
