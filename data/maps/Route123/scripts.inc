Route123_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, Route123_OnLoad
	map_script MAP_SCRIPT_ON_TRANSITION, Route123_OnTransition
	.byte 0

Route123_OnLoad:
	@ ERIKA is one of the visiting leaders: she only stands here once Norman's
	@ call about the visiting GYM LEADERS has played.
	goto_if_set FLAG_HEARD_ABOUT_VISITING_LEADERS, Route123_OnLoad_ShowErika
	setflag FLAG_HIDE_ROUTE123_ERIKA
	end

Route123_OnLoad_ShowErika:
	clearflag FLAG_HIDE_ROUTE123_ERIKA
	end

Route123_OnTransition:
	special SetRoute123Weather
	end

Route123_EventScript_GigaDrainGirl::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_TM_GIGA_DRAIN, Route123_EventScript_ReceivedGigaDrain
	msgbox Route123_Text_LoveGrassMonsHaveAny, MSGBOX_DEFAULT
	special IsGrassTypeInParty
	goto_if_eq VAR_RESULT, FALSE, Route123_EventScript_NoGrassMons
	msgbox Route123_Text_YouLikeGrassMonsTooHaveThis, MSGBOX_DEFAULT
	giveitem ITEM_TM_GIGA_DRAIN
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_TM_GIGA_DRAIN
	msgbox Route123_Text_CheckTreesWithMyGrassMon, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_NoGrassMons::
	release
	end

Route123_EventScript_ReceivedGigaDrain::
	msgbox Route123_Text_CheckTreesWithMyGrassMon, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_RouteSign::
	msgbox Route123_Text_RouteSign, MSGBOX_SIGN
	end

Route123_EventScript_RouteSignMtPyre::
	msgbox Route123_Text_RouteSignMtPyre, MSGBOX_SIGN
	end

Route123_EventScript_BerryMastersHouseSign::
	msgbox Route123_Text_BerryMastersHouse, MSGBOX_SIGN
	end

Route123_EventScript_Wendy::
	trainerbattle_single TRAINER_WENDY, Route123_Text_WendyIntro, Route123_Text_WendyDefeat
	msgbox Route123_Text_WendyPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Braxton::
	trainerbattle_single TRAINER_BRAXTON, Route123_Text_BraxtonIntro, Route123_Text_BraxtonDefeat
	msgbox Route123_Text_BraxtonPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Violet::
	trainerbattle_single TRAINER_VIOLET, Route123_Text_VioletIntro, Route123_Text_VioletDefeat
	msgbox Route123_Text_VioletPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Cameron::
	trainerbattle_single TRAINER_CAMERON_1, Route123_Text_CameronIntro, Route123_Text_CameronDefeat, Route123_EventScript_RegisterCameron
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route123_EventScript_RematchCameron
	msgbox Route123_Text_CameronPostBattle, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_RegisterCameron::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route123_Text_CameronRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_CAMERON_1
	release
	end

Route123_EventScript_RematchCameron::
	trainerbattle_rematch TRAINER_CAMERON_1, Route123_Text_CameronRematchIntro, Route123_Text_CameronRematchDefeat
	msgbox Route123_Text_CameronPostRematch, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Jacki::
	trainerbattle_single TRAINER_JACKI_1, Route123_Text_JackiIntro, Route123_Text_JackiDefeat, Route123_EventScript_RegisterJacki
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route123_EventScript_RematchJacki
	msgbox Route123_Text_JackiPostBattle, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_RegisterJacki::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route123_Text_JackiRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_JACKI_1
	release
	end

Route123_EventScript_RematchJacki::
	trainerbattle_rematch TRAINER_JACKI_1, Route123_Text_JackiRematchIntro, Route123_Text_JackiRematchDefeat
	msgbox Route123_Text_JackiPostRematch, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Miu::
	trainerbattle_double TRAINER_MIU_AND_YUKI, Route123_Text_MiuIntro, Route123_Text_MiuDefeat, Route123_Text_MiuNotEnoughMons
	msgbox Route123_Text_MiuPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Yuki::
	trainerbattle_double TRAINER_MIU_AND_YUKI, Route123_Text_YukiIntro, Route123_Text_YukiDefeat, Route123_Text_YukiNotEnoughMons
	msgbox Route123_Text_YukiPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Kindra::
	trainerbattle_single TRAINER_KINDRA, Route123_Text_KindraIntro, Route123_Text_KindraDefeat
	msgbox Route123_Text_KindraPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Frederick::
	trainerbattle_single TRAINER_FREDRICK, Route123_Text_FrederickIntro, Route123_Text_FrederickDefeat
	msgbox Route123_Text_FrederickPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Alberto::
	trainerbattle_single TRAINER_ALBERTO, Route123_Text_AlbertoIntro, Route123_Text_AlbertoDefeat
	msgbox Route123_Text_AlbertoPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Ed::
	trainerbattle_single TRAINER_ED, Route123_Text_EdIntro, Route123_Text_EdDefeat
	msgbox Route123_Text_EdPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Kayley::
	trainerbattle_single TRAINER_KAYLEY, Route123_Text_KayleyIntro, Route123_Text_KayleyDefeat
	msgbox Route123_Text_KayleyPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Jonas::
	trainerbattle_single TRAINER_JONAS, Route123_Text_JonasIntro, Route123_Text_JonasDefeat
	msgbox Route123_Text_JonasPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Jazmyn::
	trainerbattle_single TRAINER_JAZMYN, Route123_Text_JazmynIntro, Route123_Text_JazmynDefeat
	msgbox Route123_Text_JazmynPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Davis::
	trainerbattle_single TRAINER_DAVIS, Route123_Text_DavisIntro, Route123_Text_DavisDefeat
	msgbox Route123_Text_DavisPostBattle, MSGBOX_AUTOCLOSE
	end

Route123_EventScript_Fernando::
	trainerbattle_single TRAINER_FERNANDO_1, Route123_Text_FernandoIntro, Route123_Text_FernandoDefeat, Route123_EventScript_RegisterFernando
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route123_EventScript_RematchFernando
	msgbox Route123_Text_FernandoPostBattle, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_RegisterFernando::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route123_Text_FernandoRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_FERNANDO_1
	release
	end

Route123_EventScript_RematchFernando::
	trainerbattle_rematch TRAINER_FERNANDO_1, Route123_Text_FernandoRematchIntro, Route123_Text_FernandoRematchDefeat
	msgbox Route123_Text_FernandoPostRematch, MSGBOX_AUTOCLOSE
	end

Route123_Text_LoveGrassMonsHaveAny:
	.string "I love GRASS-type POKéMON!\p"
	.string "Do you have any GRASS-type POKéMON?$"

Route123_Text_YouLikeGrassMonsTooHaveThis:
	.string "Oh?\p"
	.string "You like GRASS-type POKéMON, too,\n"
	.string "don't you?\p"
	.string "I'm so happy, you can have this!\n"
	.string "It's a token of our friendship.$"

Route123_Text_CheckTreesWithMyGrassMon:
	.string "I check trees with my GRASS-type\n"
	.string "POKéMON. I'm like a tree doctor.$"

Route123_Text_RouteSign:
	.string "{RIGHT_ARROW} ROUTE 123\n"
	.string "{LEFT_ARROW} ROUTE 118$"

Route123_Text_RouteSignMtPyre:
	.string "{UP_ARROW} MT. PYRE\n"
	.string "“Forbidden to the faint of heart.”$"

Route123_Text_BerryMastersHouse:
	.string "BERRY MASTER'S HOUSE$"


Route123_EventScript_Munchlax::
	lock
	faceplayer
	compare VAR_MUNCHLAX_BERRIES_FED, 5
	goto_if_ge Route123_EventScript_MunchlaxWantsToJoin
	msgbox Route123_Text_MunchlaxHungry, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route123_EventScript_MunchlaxIgnored
	special OpenBagForMunchlaxBerry
	specialvar VAR_RESULT, TakeMunchlaxSelectedBerry
	goto_if_eq VAR_RESULT, FALSE, Route123_EventScript_MunchlaxNoBerries
	addvar VAR_MUNCHLAX_BERRIES_FED, 1
	compare VAR_MUNCHLAX_BERRIES_FED, 5
	goto_if_ge Route123_EventScript_MunchlaxWantsToJoin
	msgbox Route123_Text_MunchlaxAteberry, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_MunchlaxNoBerries::
	msgbox Route123_Text_NoBerriesForMunchlax, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_MunchlaxIgnored::
	msgbox Route123_Text_MunchlaxLooksAway, MSGBOX_DEFAULT
	release
	end

Route123_EventScript_MunchlaxWantsToJoin::
	msgbox Route123_Text_MunchlaxWantsToJoin, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route123_EventScript_MunchlaxDeclined
	setvar VAR_TEMP_TRANSFERRED_SPECIES, SPECIES_MUNCHLAX
	givemon SPECIES_MUNCHLAX, 15, 0
	goto_if_eq VAR_RESULT, MON_GIVEN_TO_PARTY, Route123_EventScript_MunchlaxToParty
	goto_if_eq VAR_RESULT, MON_GIVEN_TO_PC, Route123_EventScript_MunchlaxToPC
	goto Common_EventScript_NoMoreRoomForPokemon
	end

Route123_EventScript_MunchlaxToParty::
	bufferspeciesname STR_VAR_1, SPECIES_MUNCHLAX
	playfanfare MUS_OBTAIN_ITEM
	message Route123_Text_MunchlaxJoined
	waitmessage
	waitfanfare
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route123_EventScript_MunchlaxReceived
	call Common_EventScript_GetGiftMonPartySlot
	call Common_EventScript_NameReceivedPartyMon
	goto Route123_EventScript_MunchlaxReceived
	end

Route123_EventScript_MunchlaxToPC::
	bufferspeciesname STR_VAR_1, SPECIES_MUNCHLAX
	playfanfare MUS_OBTAIN_ITEM
	message Route123_Text_MunchlaxJoined
	waitmessage
	waitfanfare
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route123_EventScript_MunchlaxToBox
	call Common_EventScript_NameReceivedBoxMon
	goto Route123_EventScript_MunchlaxToBox
	end

Route123_EventScript_MunchlaxToBox::
	call Common_EventScript_TransferredToPC
	goto Route123_EventScript_MunchlaxReceived
	end

Route123_EventScript_MunchlaxReceived::
	setflag FLAG_RECEIVED_MUNCHLAX
	removeobject LOCALID_ROUTE123_MUNCHLAX
	releaseall
	end

Route123_EventScript_MunchlaxDeclined::
	msgbox Route123_Text_MunchlaxDeclined, MSGBOX_DEFAULT
	release
	end

Route123_Text_MunchlaxHungry:
	.string "The MUNCHLAX appears hungry.\n"
	.string "Give it a berry?$"

Route123_Text_MunchlaxAteberry:
	.string "It happily eats the berry.$"

Route123_Text_NoBerriesForMunchlax:
	.string "The MUNCHLAX looks kind of sad\n"
	.string "you didn't give it a berry...$"

Route123_Text_MunchlaxLooksAway:
	.string "The MUNCHLAX gives you a pouty look\n"
	.string "and wanders off.$"

Route123_Text_MunchlaxWantsToJoin:
	.string "It seems like it wants to come\n"
	.string "with you!\p"
	.string "Let it join your party?$"

Route123_Text_MunchlaxJoined:
	.string "{PLAYER} received {STR_VAR_1}!$"

Route123_Text_MunchlaxDeclined:
	.string "The MUNCHLAX tilts its head and\n"
	.string "goes back to sniffing the berry trees.$"


Route123_EventScript_ErikaHard::
	lock
	faceplayer
	checktrainerflag TRAINER_ERIKA_OVERWORLD
	goto_if_eq VAR_RESULT, TRUE, Route123_EventScript_ErikaHardPostBattle
	msgbox Route123_Text_ErikaHardGreeting, MSGBOX_DEFAULT
	trainerbattle_single TRAINER_ERIKA_OVERWORLD, Route123_Text_ErikaHardBattleIntro, Route123_Text_ErikaHardBeaten, Route123_EventScript_ErikaHardDefeated
	release
	end

@ 4) Badge hand-over, straight after the win.
Route123_EventScript_ErikaHardDefeated::
	msgbox Route123_Text_ErikaHardOneTime, MSGBOX_DEFAULT
	message Route123_Text_ErikaHardReceivedBadge
	waitmessage
	call Common_EventScript_PlayGymBadgeFanfare
	closemessage
	release
	end

@ 5) Dialogue repeated on every talk after the badge.
Route123_EventScript_ErikaHardPostBattle::
	msgbox Route123_Text_ErikaHardAfterBattle, MSGBOX_AUTOCLOSE
	end

@ 1) Intro line on the first talk (field text box).
Route123_Text_ErikaHardGreeting:
	.string "ERIKA: Oh my… you caught\n"
	.string "me by surprise!\p"
	.string "HOENN has some of the most lovely\n"
	.string "plant life, and GRASS Type\p"
	.string "POKéMON doesn't it?$"


@ 2) Line right before the battle (battle screen).
Route123_Text_ErikaHardBattleIntro:
	.string "ERIKA: Could you show me\n"
	.string "what you have found?$"

@ 3) Win line, shown before the battle screen closes.
Route123_Text_ErikaHardBeaten:
	.string "What a wonderful battle!$"


@ 5) Repeats on every later talk.
Route123_Text_ErikaHardAfterBattle:
	.string "ERIKA: These flowers would\n"
	.string "look lovely back in my GYM.\p"
	.string "Don't you think?$"

@ 4) Hand-over line said while the badge changes hands.
Route123_Text_ErikaHardOneTime:
	.string "ERIKA: Why don't I give you one\n"
	.string "of CELADON CITY's best flowers?$"

@ 4) Badge box shown with the hand-over line.
Route123_Text_ErikaHardReceivedBadge:
	.string "{PLAYER} received the RAINBOW BADGE\n"
	.string "from ERIKA.$"

