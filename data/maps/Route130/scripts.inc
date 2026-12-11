Route130_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route130_OnTransition
	.byte 0

Route130_OnTransition:
	call_if_ge VAR_SOOTOPOLIS_CITY_STATE, 4, Route130_EventScript_CheckSetAbnormalWeather
	@ FLAG_TEMP_12/13 default to SET on map load (auto-hide range 0x11–0x1F).
	@ Clear them every transition so Fuji and Wobbuffet are always visible.
	clearflag FLAG_TEMP_12
	clearflag FLAG_TEMP_13
	@ The Little Cup is open from the start. Nothing else set this flag, so the
	@ event could never pass Special_FujiLCCheckUnlocked before.
	setflag FLAG_FUJI_LC_UNLOCKED
	end

Route130_EventScript_CheckSetAbnormalWeather::
	call_if_set FLAG_SYS_WEATHER_CTRL, Common_EventScript_SetAbnormalWeather
	return

Route130_EventScript_Rodney::
	trainerbattle_single TRAINER_RODNEY, Route130_Text_RodneyIntro, Route130_Text_RodneyDefeat
	msgbox Route130_Text_RodneyPostBattle, MSGBOX_AUTOCLOSE
	end

Route130_EventScript_Katie::
	trainerbattle_single TRAINER_KATIE, Route130_Text_KatieIntro, Route130_Text_KatieDefeat
	msgbox Route130_Text_KatiePostBattle, MSGBOX_AUTOCLOSE
	end

Route130_EventScript_Santiago::
	trainerbattle_single TRAINER_SANTIAGO, Route130_Text_SantiagoIntro, Route130_Text_SantiagoDefeat
	msgbox Route130_Text_SantiagoPostBattle, MSGBOX_AUTOCLOSE
	end


@ ---------------------------------------------------------------------------
@ Mr. Fuji — Little Cup event on Mirage Island
@ ---------------------------------------------------------------------------

Route130_EventScript_FujiLC::
	lock
	faceplayer
	specialvar VAR_RESULT, Special_FujiLCCheckUnlocked
	goto_if_eq VAR_RESULT, FALSE, Route130_EventScript_FujiLCLocked
	goto Route130_EventScript_FujiLCUnlocked

Route130_EventScript_FujiLCLocked::
	msgbox Route130_Text_FujiLCIntroLocked, MSGBOX_DEFAULT
	release
	end

Route130_EventScript_FujiLCUnlocked::
	@ First meeting → full intro; subsequent meetings → short "Fancy another battle?"
	goto_if_set FLAG_FUJI_LC_MET, Route130_EventScript_FujiLCRepeat
	setflag FLAG_FUJI_LC_MET
	msgbox Route130_Text_FujiLCChallenge, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route130_EventScript_FujiLCDecline
	goto Route130_EventScript_FujiLCBattle

Route130_EventScript_FujiLCRepeat::
	buffernumberstring STR_VAR_1, VAR_FUJI_LC_WIN_COUNT
	msgbox Route130_Text_FujiLCRepeatChallenge, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route130_EventScript_FujiLCDecline
	goto Route130_EventScript_FujiLCBattle

Route130_EventScript_FujiLCBattle::
	@ Hide the Pokémon follower before swapping the player's party for the LC team.
	@ This prevents UpdateFollowingPokemon() (called by ReturnToFieldLocal state 0)
	@ from loading LC-team sprites/palettes that conflict with post-battle text rendering.
	@ updatefollowingmon in FujiLCDone will restore it with the real party mon.
	hidefollower
	@ Build both parties, clear trainer flag so the battle can repeat.
	@ Set B_FLAG_NO_WHITEOUT so losing or running returns here instead of
	@ sending the player to a Pokémon Center and taking their money.
	cleartrainerflag TRAINER_FUJI_LC
	special Special_FujiLCBuildBothParties
	setflag B_FLAG_NO_WHITEOUT
	trainerbattle_no_intro TRAINER_FUJI_LC, Route130_Text_FujiLCLose
	@ Always clear the no-whiteout flag immediately after the battle.
	clearflag B_FLAG_NO_WHITEOUT
	@ --- post-battle: check if player won ---
	checktrainerflag TRAINER_FUJI_LC
	goto_if_eq VAR_RESULT, TRUE, Route130_EventScript_FujiLCWin
	@ --- player lost or ran ---
	special Special_FujiLCRestorePlayerParty
	special Special_FujiLCRecordLoss
	msgbox Route130_Text_FujiLCLosePost, MSGBOX_DEFAULT
	goto Route130_EventScript_FujiLCDone

Route130_EventScript_FujiLCWin::
	@ The special returns the shells the Bag actually took, so a full Bag is
	@ reported instead of claiming an award that never landed.
	specialvar VAR_RESULT, Special_FujiLCRecordWin
	special Special_FujiLCRestorePlayerParty
	goto_if_eq VAR_RESULT, 0, Route130_EventScript_FujiLCWinBagFull
	buffernumberstring STR_VAR_1, VAR_RESULT
	msgbox Route130_Text_FujiLCWinPost, MSGBOX_DEFAULT
	goto Route130_EventScript_FujiLCDone

Route130_EventScript_FujiLCWinBagFull::
	msgbox Route130_Text_FujiLCBagFull, MSGBOX_DEFAULT
	goto Route130_EventScript_FujiLCDone

Route130_EventScript_FujiLCDecline::
	@ Player declined — follower was never hidden, so skip FujiLCDone's updatefollowingmon.
	msgbox Route130_Text_FujiLCDecline, MSGBOX_AUTOCLOSE
	release
	end

Route130_EventScript_FujiLCDone::
	@ Restore the follower now that the real party is back and the msgbox is closed.
	@ hidefollower earlier in FujiLCBattle prevented UpdateFollowingPokemon() during
	@ ReturnToFieldLocal from loading LC-team sprites; updatefollowingmon here re-enables
	@ the follower with the correct (real) lead mon.
	updatefollowingmon
	release
	end

Route130_Text_FujiLCIntroLocked:
	.string "Old Man: This place is known only\n"
	.string "to those who seek it.\p"
	.string "When you are ready, I suspect\n"
	.string "you will find me again.\p"
	.string "... And perhaps bring a team\n"
	.string "of small, young Pokémon.$"

Route130_Text_FujiLCChallenge:
	.string "Mr. Fuji: Oh, ho ho! You found me.\n"
	.string "Even here, at the edge of the world.\p"
	.string "Did you come by sea?\n"
	.string "Or by my little path through the trees?\p"
	.string "Either way, you're here now.\p"
	.string "How about a battle to pass the time?\n"
	.string "But my rules; The Little Cup rules:\n"
	.string "Three young Pokémon, level five.\n"
	.string "Chosen by fate - not by you.\p"
	.string "Win, and I'll give you something\n"
	.string "unusual. Lose, and that's fine too.\p"
	.string "Shall we begin?$"

Route130_Text_FujiLCRepeatChallenge:
	.string "Mr. Fuji: You have won\n"
	.string "{STR_VAR_1} time(s) so far.\p"
	.string "Fancy another battle?$"

Route130_Text_FujiLCDecline:
	.string "Mr. Fuji: Another time, then.\n"
	.string "The island will find you again.$"

Route130_Text_FujiLCLose:
	.string "Mr. Fuji: A spirited fight.\n"
	.string "The little ones did their best.$"

Route130_Text_FujiLCLosePost:
	.string "Mr. Fuji: Do not be discouraged.\n"
	.string "The island will come around again,\l"
	.string "and so will your chance.\p"
	.string "Your real team has been\n"
	.string "returned to you.$"

Route130_Text_FujiLCWinPost:
	.string "Mr. Fuji: Remarkable.\n"
	.string "You have a gift for this.\p"
	.string "Received {STR_VAR_1} Strange Shell(s)!\p"
	.string "Bring them to my friend nearby\n"
	.string "to claim your prize.\p"
	.string "Your real team has been\n"
	.string "returned to you.$"

Route130_Text_FujiLCBagFull:
	.string "Mr. Fuji: Remarkable.\n"
	.string "You have a gift for this.\p"
	.string "But your Bag is too full for\n"
	.string "the shells I owe you.\p"
	.string "Make room and challenge me\n"
	.string "again.\p"
	.string "Your real team has been\n"
	.string "returned to you.$"

@ ---------------------------------------------------------------------------
@ Wobbuffet shopkeeper — trades Strange Shells for prizes
@ ---------------------------------------------------------------------------
@ Uses ShowScrollableMultichoice for a scrollable shop. All prices are in
@ Strange Shells, taken from the Bag; the count shown comes from the Bag too.
@ Items and shell prices:
@   0  Strange Egg       10 shells   (party egg with surprise illegal move)
@   1  Strange Candy      3 shells   (makes a Pokémon permanently shiny)
@   2  Strange Ball      20 shells   (catches anything at full HP)
@   3  Ability Capsule    8 shells   (swaps between two standard abilities)
@   4  Ability Patch     10 shells   (unlocks hidden ability)
@   5  PP Max            20 shells   (maxes PP on one move)
@   6  Rare Candy         5 shells   (raises level by 1)
@   7  Exit

@ Every ware runs the same transaction in the same order: check the shell count,
@ check bag space, then pay. Only price, item and line differ, so the order lives
@ here once instead of in six copied blocks.
.macro wobbuffet_buy price:req, item:req
	checkitem ITEM_STRANGE_SHELL, \price
	goto_if_eq VAR_RESULT, FALSE, Route130_EventScript_WobbuffetNotEnough
	checkitemspace \item
	goto_if_eq VAR_RESULT, FALSE, Route130_EventScript_WobbuffetBagFull
	removeitem ITEM_STRANGE_SHELL, \price
	additem \item, 1
	playse SE_SHOP
.endm

Route130_EventScript_WobbuffetShop::
	lock
	faceplayer
	msgbox Route130_Text_WobbuffetGreet, MSGBOX_DEFAULT
	@ Spawn the shell icon once for the whole shop session.
	special Special_ShowWobbuffetShopShellIcon

Route130_EventScript_WobbuffetShopMenu::
	@ Refresh shell count and show it; icon stays alive across loops.
	@ Read the count from the Bag so the number shown is always spendable.
	specialvar VAR_RESULT, Special_FujiLCGetShellCount
	buffernumberstring STR_VAR_1, VAR_RESULT
	msgbox Route130_Text_WobbuffetShellCount, MSGBOX_DEFAULT
	setvar VAR_0x8004, SCROLL_MULTI_WOBBUFFET_SHOP
	special ShowScrollableMultichoice
	switch VAR_RESULT
	case 0, Route130_EventScript_WobbuffetBuyEgg
	case 1, Route130_EventScript_WobbuffetBuyCandy
	case 2, Route130_EventScript_WobbuffetBuyBall
	case 3, Route130_EventScript_WobbuffetBuyCapsule
	case 4, Route130_EventScript_WobbuffetBuyPatch
	case 5, Route130_EventScript_WobbuffetBuyPPMax
	case 6, Route130_EventScript_WobbuffetBuyRareCandy
	case 7, Route130_EventScript_WobbuffetDone
	case MULTI_B_PRESSED, Route130_EventScript_WobbuffetDone
	end

@ ---- Strange Egg (10 shells) -----------------------------------------------
Route130_EventScript_WobbuffetBuyEgg::
	checkitem ITEM_STRANGE_SHELL, 10
	goto_if_eq VAR_RESULT, FALSE, Route130_EventScript_WobbuffetNotEnough
	@ Give the egg before charging: the special answers with MON_GIVEN_TO_*, so
	@ an egg that went to the PC is still paid for and a full PC costs nothing.
	specialvar VAR_RESULT, Special_FujiLCGiveStrangeEgg
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, Route130_EventScript_WobbuffetPartyFull
	@ removeitem writes VAR_RESULT, so park the give result where charging cannot
	@ overwrite it: TRUE (1) matches MON_GIVEN_TO_PC and would print the PC line.
	copyvar VAR_0x8004, VAR_RESULT
	removeitem ITEM_STRANGE_SHELL, 10
	goto_if_eq VAR_0x8004, MON_GIVEN_TO_PC, Route130_EventScript_WobbuffetEggToPC
	msgbox Route130_Text_WobbuffetEggGiven, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

Route130_EventScript_WobbuffetEggToPC::
	msgbox Route130_Text_WobbuffetEggToPC, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

@ ---- Strange Candy (3 shells) --------------------------------------------------
Route130_EventScript_WobbuffetBuyCandy::
	wobbuffet_buy 3, ITEM_STRANGE_CANDY
	msgbox Route130_Text_WobbuffetCandyGiven, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

@ ---- Strange Ball (20 shells) --------------------------------------------------
Route130_EventScript_WobbuffetBuyBall::
	wobbuffet_buy 20, ITEM_STRANGE_BALL
	msgbox Route130_Text_WobbuffetBallGiven, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

@ ---- Ability Capsule (8 shells) ------------------------------------------------
Route130_EventScript_WobbuffetBuyCapsule::
	wobbuffet_buy 8, ITEM_ABILITY_CAPSULE
	msgbox Route130_Text_WobbuffetCapsuleGiven, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

@ ---- Ability Patch (10 shells) -------------------------------------------------
Route130_EventScript_WobbuffetBuyPatch::
	wobbuffet_buy 10, ITEM_ABILITY_PATCH
	msgbox Route130_Text_WobbuffetPatchGiven, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

@ ---- PP Max (20 shells) --------------------------------------------------------
Route130_EventScript_WobbuffetBuyPPMax::
	wobbuffet_buy 20, ITEM_PP_MAX
	msgbox Route130_Text_WobbuffetPPMaxGiven, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

@ ---- Rare Candy (5 shells) -----------------------------------------------------
Route130_EventScript_WobbuffetBuyRareCandy::
	wobbuffet_buy 5, ITEM_RARE_CANDY
	msgbox Route130_Text_WobbuffetRareCandyGiven, MSGBOX_DEFAULT
	goto Route130_EventScript_WobbuffetShopMenu

@ ---- Shared error handlers ------------------------------------------------
Route130_EventScript_WobbuffetNotEnough::
	msgbox Route130_Text_WobbuffetNotEnough, MSGBOX_AUTOCLOSE
	goto Route130_EventScript_WobbuffetShopMenu

Route130_EventScript_WobbuffetBagFull::
	msgbox Route130_Text_WobbuffetBagFull, MSGBOX_AUTOCLOSE
	goto Route130_EventScript_WobbuffetShopMenu

Route130_EventScript_WobbuffetPartyFull::
	@ Nothing was deducted, so there is nothing to refund.
	msgbox Route130_Text_WobbuffetPartyFull, MSGBOX_AUTOCLOSE
	goto Route130_EventScript_WobbuffetShopMenu

Route130_EventScript_WobbuffetDone::
	special Special_HideWobbuffetShopShellIcon
	msgbox Route130_Text_WobbuffetBye, MSGBOX_AUTOCLOSE
	release
	end

@ ---- Strings --------------------------------------------------------------
Route130_Text_WobbuffetGreet:
	.string "Wobb! Wobb!\p"
	.string "(A Wobbuffet in a little apron\n"
	.string "gestures proudly to its wares.)$"

@ Short shell-count reminder shown each time the shop menu reopens (bug #10)
Route130_Text_WobbuffetShellCount:
	.string "You have {STR_VAR_1} Strange Shell(s).$"

Route130_Text_WobbuffetEggGiven:
	.string "(The Wobbuffet placed a Strange Egg\n"
	.string "into your party!)\p"
	.string "(Something unusual is inside...)$"

Route130_Text_WobbuffetEggToPC:
	.string "(The Wobbuffet placed a Strange Egg\n"
	.string "into your PC!)\p"
	.string "(Something unusual is inside...)$"

Route130_Text_WobbuffetCandyGiven:
	.string "(The Wobbuffet handed you\n"
	.string "a Strange Candy!)\p"
	.string "(Makes a Pokémon permanently shiny.)$"

Route130_Text_WobbuffetBallGiven:
	.string "(The Wobbuffet handed you\n"
	.string "a Strange Ball!)\p"
	.string "(Catches any wild Pokémon at full HP.)$"

Route130_Text_WobbuffetCapsuleGiven:
	.string "(The Wobbuffet handed you\n"
	.string "an Ability Capsule!)\p"
	.string "(Swaps between a Pokémon's\n"
	.string "two standard abilities.)$"

Route130_Text_WobbuffetPatchGiven:
	.string "(The Wobbuffet handed you\n"
	.string "an Ability Patch!)\p"
	.string "(Unlocks a Pokémon's hidden ability.)$"

Route130_Text_WobbuffetPPMaxGiven:
	.string "(The Wobbuffet handed you a PP Max!)\p"
	.string "(Maximizes PP for one move.)$"

Route130_Text_WobbuffetRareCandyGiven:
	.string "(The Wobbuffet handed you\n"
	.string "a Rare Candy!)$"

Route130_Text_WobbuffetNotEnough:
	.string "Wobb! ...\p"
	.string "(You don't have enough\n"
	.string "Strange Shells.)$"

Route130_Text_WobbuffetBagFull:
	.string "Wobb! ...\p"
	.string "(Your Bag is full. Make\n"
	.string "some room first.)$"

Route130_Text_WobbuffetPartyFull:
	.string "Wobb! ...\p"
	.string "(Your party and PC are full.)$"

Route130_Text_WobbuffetBye:
	.string "Wobb! (Come back anytime.)$"

@ Return back door to Littleroot Town.  The bg event sits on (48, 15), so the
@ player triggers it by facing west from (49, 15) and pressing A.
Route130_EventScript_MirageIslandReturnWarp::
	lockall
	msgbox Route130_Text_MirageIslandReturnWarp, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route130_EventScript_MirageIslandReturnWarpCancel
	warp MAP_LITTLEROOT_TOWN, 19, 8
	waitstate
	releaseall
	end

Route130_EventScript_MirageIslandReturnWarpCancel::
	releaseall
	end

Route130_Text_MirageIslandReturnWarp:
	.string "A small path through the trees,\n"
	.string "revealing a path back home…\p"
	.string "Would you like to return to\n"
	.string "LITTLEROOT TOWN?$"

