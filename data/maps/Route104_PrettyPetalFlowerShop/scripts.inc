Route104_PrettyPetalFlowerShop_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route104_PrettyPetalFlowerShop_OnTransition
	.byte 0

Route104_PrettyPetalFlowerShop_OnTransition:
	setflag FLAG_LANDMARK_FLOWER_SHOP
	goto_if_unset FLAG_MET_PRETTY_PETAL_SHOP_OWNER, Route104_PrettyPetalFlowerShop_EventScript_MoveShopOwner
	goto_if_unset FLAG_BADGE03_GET, Route104_PrettyPetalFlowerShop_EventScript_MoveShopOwner
	setflag FLAG_TEMP_1
	end

Route104_PrettyPetalFlowerShop_EventScript_MoveShopOwner::
	setobjectxyperm LOCALID_FLOWER_SHOP_OWNER, 4, 6
	end

Route104_PrettyPetalFlowerShop_EventScript_ShopOwner::
	lock
	faceplayer
	goto_if_set FLAG_TEMP_1, Route104_PrettyPetalFlowerShop_EventScript_SellDecorations
	msgbox Route104_PrettyPetalFlowerShop_Text_ThisIsPrettyPetalFlowerShop, MSGBOX_DEFAULT
	goto_if_set FLAG_MET_PRETTY_PETAL_SHOP_OWNER, Route104_PrettyPetalFlowerShop_EventScript_AlreadyMet
	setflag FLAG_MET_PRETTY_PETAL_SHOP_OWNER
	msgbox Route104_PrettyPetalFlowerShop_Text_IntroLearnAboutBerries, MSGBOX_YESNO
	call_if_eq VAR_RESULT, YES, Route104_PrettyPetalFlowerShop_EventScript_ExplainBerries
	call_if_eq VAR_RESULT, NO, Route104_PrettyPetalFlowerShop_EventScript_DontExplainBerries
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_AlreadyMet::
	msgbox Route104_PrettyPetalFlowerShop_Text_LearnAboutBerries, MSGBOX_YESNO
	call_if_eq VAR_RESULT, YES, Route104_PrettyPetalFlowerShop_EventScript_ExplainBerries
	call_if_eq VAR_RESULT, NO, Route104_PrettyPetalFlowerShop_EventScript_DontExplainBerries
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_ExplainBerries::
	msgbox Route104_PrettyPetalFlowerShop_Text_BerriesExplanation, MSGBOX_DEFAULT
	return

Route104_PrettyPetalFlowerShop_EventScript_DontExplainBerries::
	msgbox Route104_PrettyPetalFlowerShop_Text_FlowersBringHappiness, MSGBOX_DEFAULT
	return

Route104_PrettyPetalFlowerShop_EventScript_SellDecorations::
	message gText_PlayerWhatCanIDoForYou
	waitmessage
	pokemartdecoration2 Route104_PrettyPetalFlowerShop_Pokemart_Plants
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Route104_PrettyPetalFlowerShop_Pokemart_Plants:
	.2byte DECOR_RED_PLANT
	.2byte DECOR_TROPICAL_PLANT
	.2byte DECOR_PRETTY_FLOWERS
	.2byte DECOR_COLORFUL_PLANT
	.2byte DECOR_BIG_PLANT
	.2byte DECOR_GORGEOUS_PLANT
	pokemartlistend

Route104_PrettyPetalFlowerShop_EventScript_WailmerPailGirl::
	lock
	faceplayer
	goto_if_unset FLAG_RECEIVED_WAILMER_PAIL, Route104_PrettyPetalFlowerShop_EventScript_GiveWailmerPail
	msgbox Route104_PrettyPetalFlowerShop_Text_WailmerPailExplanation, MSGBOX_DEFAULT
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_GiveWailmerPail::
	msgbox Route104_PrettyPetalFlowerShop_Text_YouCanHaveThis, MSGBOX_DEFAULT
	giveitem ITEM_WAILMER_PAIL
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	msgbox Route104_PrettyPetalFlowerShop_Text_WailmerPailExplanation, MSGBOX_DEFAULT
	setflag FLAG_RECEIVED_WAILMER_PAIL
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_RandomBerryGirl::
	lock
	faceplayer
	dotimebasedevents
	goto_if_set FLAG_DAILY_FLOWER_SHOP_RECEIVED_BERRY, Route104_PrettyPetalFlowerShop_EventScript_AlreadyReceivedBerry
	msgbox Route104_PrettyPetalFlowerShop_Text_ImGrowingFlowers, MSGBOX_DEFAULT
	giverandomberry BERRY_ID_CHERI, BERRY_ID_PERSIM
	goto_if_eq VAR_RESULT, 0, Common_EventScript_ShowBagIsFull
	setflag FLAG_DAILY_FLOWER_SHOP_RECEIVED_BERRY
	msgbox Route104_PrettyPetalFlowerShop_Text_MachineMixesBerries, MSGBOX_DEFAULT
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_AlreadyReceivedBerry::
	msgbox Route104_PrettyPetalFlowerShop_Text_MachineMixesBerries, MSGBOX_DEFAULT
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_MintSeller::
	lock
	faceplayer
	goto_if_set FLAG_BADGE04_GET, Route104_PrettyPetalFlowerShop_EventScript_MintSellerOpen
	msgbox Route104_PrettyPetalFlowerShop_Text_MintSellerOutOfStock, MSGBOX_DEFAULT
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_MintSellerOpen::
	message Route104_PrettyPetalFlowerShop_Text_MintSellerWelcome
	waitmessage
	pokemart Route104_PrettyPetalFlowerShop_Pokemart_Mints
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
Route104_PrettyPetalFlowerShop_Pokemart_Mints:
	.2byte ITEM_LONELY_MINT
	.2byte ITEM_ADAMANT_MINT
	.2byte ITEM_NAUGHTY_MINT
	.2byte ITEM_BRAVE_MINT
	.2byte ITEM_BOLD_MINT
	.2byte ITEM_IMPISH_MINT
	.2byte ITEM_LAX_MINT
	.2byte ITEM_RELAXED_MINT
	.2byte ITEM_MODEST_MINT
	.2byte ITEM_MILD_MINT
	.2byte ITEM_RASH_MINT
	.2byte ITEM_QUIET_MINT
	.2byte ITEM_CALM_MINT
	.2byte ITEM_GENTLE_MINT
	.2byte ITEM_CAREFUL_MINT
	.2byte ITEM_SASSY_MINT
	.2byte ITEM_TIMID_MINT
	.2byte ITEM_HASTY_MINT
	.2byte ITEM_JOLLY_MINT
	.2byte ITEM_NAIVE_MINT
	.2byte ITEM_SERIOUS_MINT
	pokemartlistend

@ One-off gift. FLAG_UNUSED_0x027 guards it: the boy only has the one SUNKERN.
Route104_PrettyPetalFlowerShop_EventScript_BreederBoy::
	lock
	faceplayer
	goto_if_set FLAG_UNUSED_0x027, Route104_PrettyPetalFlowerShop_EventScript_BreederBoyAgain
	msgbox Route104_PrettyPetalFlowerShop_Text_BreederBoyOfferSunkern, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route104_PrettyPetalFlowerShop_EventScript_BreederBoyRefused
	setvar VAR_TEMP_TRANSFERRED_SPECIES, SPECIES_SUNKERN
	givemon SPECIES_SUNKERN, 5
	goto_if_eq VAR_RESULT, MON_GIVEN_TO_PARTY, Route104_PrettyPetalFlowerShop_EventScript_BreederBoyParty
	goto_if_eq VAR_RESULT, MON_GIVEN_TO_PC, Route104_PrettyPetalFlowerShop_EventScript_BreederBoyPC
	goto Common_EventScript_NoMoreRoomForPokemon
	end

Route104_PrettyPetalFlowerShop_EventScript_BreederBoyParty::
	call Route104_PrettyPetalFlowerShop_EventScript_ReceivedSunkern
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route104_PrettyPetalFlowerShop_EventScript_BreederBoyFarewell
	call Common_EventScript_GetGiftMonPartySlot
	call Common_EventScript_NameReceivedPartyMon
	goto Route104_PrettyPetalFlowerShop_EventScript_BreederBoyFarewell
	end

Route104_PrettyPetalFlowerShop_EventScript_BreederBoyPC::
	call Route104_PrettyPetalFlowerShop_EventScript_ReceivedSunkern
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route104_PrettyPetalFlowerShop_EventScript_BreederBoySentToPC
	call Common_EventScript_NameReceivedBoxMon
	goto Route104_PrettyPetalFlowerShop_EventScript_BreederBoySentToPC
	end

Route104_PrettyPetalFlowerShop_EventScript_BreederBoySentToPC::
	call Common_EventScript_TransferredToPC
	goto Route104_PrettyPetalFlowerShop_EventScript_BreederBoyFarewell
	end

@ Shared by the party and PC paths so the flag is set before either continues.
Route104_PrettyPetalFlowerShop_EventScript_ReceivedSunkern::
	@ gText_NicknameThisPokemon reads STR_VAR_1 while the received message reads
	@ STR_VAR_2, so both have to be set: without the first, the prompt reuses
	@ whatever the berry vendor left in STR_VAR_1 ("ORAN BERRIES").
	bufferspeciesname STR_VAR_1, SPECIES_SUNKERN
	bufferspeciesname STR_VAR_2, SPECIES_SUNKERN
	playfanfare MUS_OBTAIN_ITEM
	message Route104_PrettyPetalFlowerShop_Text_ObtainedSunkern
	waitmessage
	waitfanfare
	setflag FLAG_UNUSED_0x027
	return

Route104_PrettyPetalFlowerShop_EventScript_BreederBoyFarewell::
	msgbox Route104_PrettyPetalFlowerShop_Text_BreederBoyKeepItSunny, MSGBOX_DEFAULT
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_BreederBoyRefused::
	msgbox Route104_PrettyPetalFlowerShop_Text_BreederBoyOfferStands, MSGBOX_DEFAULT
	release
	end

Route104_PrettyPetalFlowerShop_EventScript_BreederBoyAgain::
	msgbox Route104_PrettyPetalFlowerShop_Text_BreederBoyHowIsSunkern, MSGBOX_DEFAULT
	release
	end

Route104_PrettyPetalFlowerShop_Text_BreederBoyOfferSunkern:
	.string "There was a stray pokemon\n"
	.string "hidden in the seed delivery!\p"
	.string "This SUNKERN is pretty cute.\n"
	.string "Will you give it a good home?$"

Route104_PrettyPetalFlowerShop_Text_ObtainedSunkern:
	.string "{PLAYER} received {STR_VAR_2}\n"
	.string "from the girl!$"

Route104_PrettyPetalFlowerShop_Text_BreederBoyKeepItSunny:
	.string "SUNKERN stores sunlight in its\n"
	.string "leaves, so keep it in the sun.\p"
	.string "It'll brighten up any team!$"

Route104_PrettyPetalFlowerShop_Text_BreederBoyOfferStands:
	.string "That's fine. The offer stands\n"
	.string "if you change your mind.$"

Route104_PrettyPetalFlowerShop_Text_BreederBoyHowIsSunkern:
	.string "How's SUNKERN doing?\p"
	.string "Give it plenty of sun and it'll\n"
	.string "perk right up!$"

Route104_PrettyPetalFlowerShop_Text_MintSellerOutOfStock:
	.string "We normally carry nature mints,\n"
	.string "but we're all out of stock right now.$"

Route104_PrettyPetalFlowerShop_Text_MintSellerWelcome:
	.string "POKéMON just love the smell of\n"
	.string "special mints. It really brings\l"
	.string "out something in them!\p"
	.string "Take a look and see if anything\n"
	.string "catches your eye!$"
