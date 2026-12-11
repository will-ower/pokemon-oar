SecretBase_MapScripts::
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, SecretBase_OnWarp
	map_script MAP_SCRIPT_ON_TRANSITION, SecretBase_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, SecretBase_OnFrame
	map_script MAP_SCRIPT_ON_RESUME, SecretBase_OnResume
	map_script MAP_SCRIPT_ON_LOAD, SecretBase_OnLoad
	.byte 0

SecretBase_OnWarp:
	map_script_2 VAR_SECRET_BASE_INITIALIZED, 0, SecretBase_EventScript_InitDecorations
	.2byte 0

SecretBase_OnTransition:
	call SecretBase_EventScript_SetDecorationFlags
	special SetSecretBaseOwnerGfxId
	special InitSecretBaseVars
	special PlaySecretBaseMusic
	goto_if_set FLAG_SECRET_BASE_BERRY_FIELD_RESTORED, SecretBase_OnTransitionShowBerryTrees
	setflag FLAG_HIDE_SECRET_BASE_BERRY_TREES
	end

SecretBase_OnTransitionShowBerryTrees:
	clearflag FLAG_HIDE_SECRET_BASE_BERRY_TREES
	end

@ Every entrance is another door into the one room, so there is no "first
@ entrance" sequence to run. SecretBase_EventScript_InitSecretBase leaves
@ VAR_INIT_SECRET_BASE at 1 and the old trigger is gone: the walk-up, the second
@ warp to the PC and the CB2_LoadMap it started (music restart, party lounge
@ reset) are all unreachable now.
SecretBase_OnFrame:
	.2byte 0

SecretBase_OnResume:
	setstepcallback STEP_CB_SECRET_BASE
	end

@ The berry field lives in the shared SecretBase_TreeCustom room, but this
@ table is compiled into every secret base map. setmetatile bounds-checks the
@ coordinates, so the legacy layouts that no entrance reaches are untouched.
SecretBase_OnLoad:
	call_if_set FLAG_SECRET_BASE_BERRY_FIELD_TILLED, SecretBase_EventScript_TillBerryFieldTiles
	call_if_set FLAG_SECRET_BASE_BERRY_FIELD_RESTORED, SecretBase_EventScript_RestoreBerryFieldTiles
	end

SecretBase_EventScript_PC::
	lockall
	playse SE_PC_LOGIN
	message SecretBase_Text_BootUpPC
	dofieldeffect FLDEFF_PCTURN_ON
	waitstate
	waitmessage
	waitbuttonpress
	playse SE_SELECT
	goto SecretBase_EventScript_PCShowMainMenu
	end

SecretBase_EventScript_PCShowMainMenu::
	message SecretBase_Text_WhatWouldYouLikeToDo
	waitmessage
	goto_if_set FLAG_SECRET_BASE_REGISTRY_ENABLED, SecretBase_EventScript_PCMainMenuWithRegister
	goto SecretBase_EventScript_PCMainMenuWithoutRegister
	end

SecretBase_EventScript_PCCancel::
	lockall
	goto SecretBase_EventScript_PCShowMainMenu
	end

SecretBase_EventScript_PCMainMenuWithRegister::
	multichoice 0, 0, MULTI_BASE_PC_WITH_REGISTRY, FALSE
	switch VAR_RESULT
	case 0, SecretBase_EventScript_PCDecorationMenu
	case 1, SecretBase_EventScript_PCBallSwap
	case 2, SecretBase_EventScript_PCMusic
	case 3, SecretBase_EventScript_PCPartyLounge
	case 4, SecretBase_EventScript_PCRegistryMenu
	case 5, SecretBase_EventScript_PCTurnOff
	case MULTI_B_PRESSED, SecretBase_EventScript_PCTurnOff
	end

SecretBase_EventScript_PCMainMenuWithoutRegister::
	multichoice 0, 0, MULTI_BASE_PC_NO_REGISTRY, FALSE
	switch VAR_RESULT
	case 0, SecretBase_EventScript_PCDecorationMenu
	case 1, SecretBase_EventScript_PCBallSwap
	case 2, SecretBase_EventScript_PCMusic
	case 3, SecretBase_EventScript_PCPartyLounge
	case 4, SecretBase_EventScript_PCTurnOff
	case MULTI_B_PRESSED, SecretBase_EventScript_PCTurnOff
	end

@ The base is permanent, so PACK UP is gone. This swaps the BALL a party mon
@ was caught in for another BALL from the bag; the old BALL goes back into the
@ bag, so it is an even exchange and no BALL is consumed.
SecretBase_EventScript_PCBallSwap::
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, SecretBase_EventScript_PCShowMainMenu
	special SecretBase_CreateBallSwapMenu
	goto_if_eq VAR_RESULT, FALSE, SecretBase_EventScript_PCShowMainMenu
	bufferpartymonnick STR_VAR_1, VAR_0x8004
	bufferitemname STR_VAR_2, VAR_0x8005
	msgbox SecretBase_Text_BallSwapped, MSGBOX_DEFAULT
	goto SecretBase_EventScript_PCShowMainMenu
	end

@ Base music: the choice is saved in VAR_SECRET_BASE_MUSIC, and OnTransition
@ re-applies it on every visit because savedMusic is cleared on each map load.
SecretBase_EventScript_PCMusic::
	message SecretBase_Text_WhatMusic
	waitmessage
	multichoice 0, 0, MULTI_BASE_PC_MUSIC, FALSE
	switch VAR_RESULT
	case 0, SecretBase_EventScript_PCMusicDefault
	case 1, SecretBase_EventScript_PCMusicRoute113
	case 2, SecretBase_EventScript_PCMusicAbandonedShip
	case 3, SecretBase_EventScript_PCMusicPage2
	case 4, SecretBase_EventScript_PCShowMainMenu
	case MULTI_B_PRESSED, SecretBase_EventScript_PCShowMainMenu
	end

SecretBase_EventScript_PCMusicPage2::
	multichoice 0, 0, MULTI_BASE_PC_MUSIC_2, FALSE
	switch VAR_RESULT
	case 0, SecretBase_EventScript_PCMusicMtPyre
	case 1, SecretBase_EventScript_PCMusicCaveOfOrigin
	case 2, SecretBase_EventScript_PCMusicLilycoveMuseum
	case 3, SecretBase_EventScript_PCShowMainMenu
	case MULTI_B_PRESSED, SecretBase_EventScript_PCShowMainMenu
	end

SecretBase_EventScript_PCMusicDefault::
	setvar VAR_0x8004, 0
	goto SecretBase_EventScript_PCMusicApply
	end

SecretBase_EventScript_PCMusicRoute113::
	setvar VAR_0x8004, MUS_ROUTE113
	goto SecretBase_EventScript_PCMusicApply
	end

SecretBase_EventScript_PCMusicAbandonedShip::
	setvar VAR_0x8004, MUS_ABANDONED_SHIP
	goto SecretBase_EventScript_PCMusicApply
	end

SecretBase_EventScript_PCMusicMtPyre::
	setvar VAR_0x8004, MUS_MT_PYRE
	goto SecretBase_EventScript_PCMusicApply2
	end

SecretBase_EventScript_PCMusicCaveOfOrigin::
	setvar VAR_0x8004, MUS_CAVE_OF_ORIGIN
	goto SecretBase_EventScript_PCMusicApply2
	end

SecretBase_EventScript_PCMusicLilycoveMuseum::
	setvar VAR_0x8004, MUS_LILYCOVE_MUSEUM
	goto SecretBase_EventScript_PCMusicApply2
	end

SecretBase_EventScript_PCMusicApply::
	copyvar VAR_SECRET_BASE_MUSIC, VAR_0x8004
	special PlaySecretBaseMusic
	goto SecretBase_EventScript_PCMusic
	end

@ Page 2 tracks audition on page 2 and go back there.
SecretBase_EventScript_PCMusicApply2::
	copyvar VAR_SECRET_BASE_MUSIC, VAR_0x8004
	special PlaySecretBaseMusic
	goto SecretBase_EventScript_PCMusicPage2
	end

SecretBase_EventScript_PCDecorationMenu::
	special ShowSecretBaseDecorationMenu
	end

@ POKéMON room: the base keeps up to SECRET_BASE_PARTY_LOUNGE_SLOTS mons that
@ stay there until they are taken back. The room is re-synced when the PC is
@ turned off, so the mons come out where the player can see them.
SecretBase_EventScript_PCPartyLounge::
	special SecretBase_CreatePartyLoungeMenu
	goto_if_eq VAR_RESULT, PARTY_LOUNGE_MENU_EXIT, SecretBase_EventScript_PCShowMainMenu
	goto_if_eq VAR_RESULT, PARTY_LOUNGE_MENU_LEAVE, SecretBase_EventScript_PCPartyLoungeLeave
	copyvar VAR_0x8004, VAR_RESULT
	msgbox SecretBase_Text_TakePokemonBack, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SecretBase_EventScript_PCPartyLounge
	special SecretBase_ClearPartyLoungeMon
	msgbox SecretBase_Text_PokemonTakenBack, MSGBOX_DEFAULT
	goto SecretBase_EventScript_PCPartyLounge
	end

SecretBase_EventScript_PCPartyLoungeLeave::
	msgbox SecretBase_Text_LeavePokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SecretBase_EventScript_PCPartyLounge
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, SecretBase_EventScript_PCPartyLounge
	special SecretBase_RegisterPartyLoungeMon
	goto_if_eq VAR_RESULT, PARTY_LOUNGE_REGISTER_EGG, SecretBase_EventScript_PCPartyLoungeEgg
	goto_if_eq VAR_RESULT, PARTY_LOUNGE_REGISTER_FULL, SecretBase_EventScript_PCPartyLoungeFull
	goto_if_eq VAR_RESULT, PARTY_LOUNGE_REGISTER_CANCELLED, SecretBase_EventScript_PCPartyLounge
	msgbox SecretBase_Text_PokemonWillStay, MSGBOX_DEFAULT
	goto SecretBase_EventScript_PCPartyLounge
	end

SecretBase_EventScript_PCPartyLoungeEgg::
	msgbox SecretBase_Text_EggCantStay, MSGBOX_DEFAULT
	goto SecretBase_EventScript_PCPartyLounge
	end

SecretBase_EventScript_PCPartyLoungeFull::
	msgbox SecretBase_Text_BaseIsFull, MSGBOX_DEFAULT
	goto SecretBase_EventScript_PCPartyLounge
	end

SecretBase_EventScript_PCRegistryMenu::
	special ShowSecretBaseRegistryMenu
	end

SecretBase_EventScript_RecordMixingPC::
	lockall
	message SecretBase_Text_BootUpPC
	playse SE_PC_LOGIN
	dofieldeffect FLDEFF_PCTURN_ON
	waitstate
	waitmessage
	waitbuttonpress
	playse SE_SELECT
	goto SecretBase_EventScript_PCRegisterMenu
	end

SecretBase_EventScript_PCRegisterMenu::
	message SecretBase_Text_WhatWouldYouLikeToDo
	waitmessage
	multichoice 0, 0, MULTI_REGISTER_MENU, FALSE
	switch VAR_RESULT
	case 0, SecretBase_EventScript_PCRegister
	case 1, SecretBase_EventScript_PCRegistryMenu
	case 2, SecretBase_EventScript_PCRegistryInfo
	case 3, SecretBase_EventScript_PCTurnOff
	case MULTI_B_PRESSED, SecretBase_EventScript_PCTurnOff
	end

SecretBase_EventScript_ShowRegisterMenu::
	lockall
	goto SecretBase_EventScript_PCRegisterMenu
	end

SecretBase_EventScript_PCRegister::
	special GetCurSecretBaseRegistrationValidity
	goto_if_eq VAR_RESULT, 1, SecretBase_EventScript_AlreadyRegistered
	goto_if_eq VAR_RESULT, 2, SecretBase_EventScript_CantRegisterTooManyBases
	special CopyCurSecretBaseOwnerName_StrVar1
	msgbox SecretBase_Text_WantToRegisterSecretBase, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SecretBase_EventScript_PCRegisterMenu
	msgbox SecretBase_Text_RegistrationCompleted, MSGBOX_SIGN
	special ToggleCurSecretBaseRegistry
	special DoSecretBasePCTurnOffEffect
	releaseall
	end

SecretBase_EventScript_AlreadyRegistered::
	msgbox SecretBase_Text_AlreadyRegisteredDelete, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SecretBase_EventScript_PCRegisterMenu
	msgbox SecretBase_Text_DataUnregistered, MSGBOX_SIGN
	special ToggleCurSecretBaseRegistry
	special DoSecretBasePCTurnOffEffect
	releaseall
	end

SecretBase_EventScript_CantRegisterTooManyBases::
	msgbox SecretBase_Text_TooManyBasesDeleteSome, MSGBOX_SIGN
	special DoSecretBasePCTurnOffEffect
	closemessage
	releaseall
	end

SecretBase_EventScript_PCRegistryInfo::
	msgbox SecretBase_Text_RegistryInfo, MSGBOX_DEFAULT
	goto SecretBase_EventScript_PCRegisterMenu
	end

SecretBase_EventScript_PCTurnOff::
	special DoSecretBasePCTurnOffEffect
	closemessage
	releaseall
	end

@ Unused
SecretBase_EventScript_Poster::
	special CheckInteractedWithFriendsPosterDecor
	end

@ Unused
SecretBase_EventScript_FurnitureBottom::
	special CheckInteractedWithFriendsFurnitureBottom
	end

@ Unused
SecretBase_EventScript_FurnitureMiddle::
	special CheckInteractedWithFriendsFurnitureMiddle
	end

@ Unused
SecretBase_EventScript_FurnitureTop::
	special CheckInteractedWithFriendsFurnitureTop
	end

SecretBase_EventScript_SandOrnament::
	special CheckInteractedWithFriendsSandOrnament
	dofieldeffect FLDEFF_SAND_PILLAR
	waitstate
	end

SecretBase_EventScript_ShieldOrToyTV::
	special InteractWithShieldOrTVDecoration
	goto_if_eq VAR_RESULT, 0, SecretBase_EventScript_BattleTowerShield
	goto_if_eq VAR_RESULT, 1, SecretBase_EventScript_ToyTV
	goto_if_eq VAR_RESULT, 2, SecretBase_EventScript_SeedotTV
	goto_if_eq VAR_RESULT, 3, SecretBase_EventScript_SkittyTV
	end

SecretBase_EventScript_BattleTowerShield::
	msgbox SecretBase_Text_BattleTowerShield, MSGBOX_SIGN
	end

SecretBase_EventScript_ToyTV::
	msgbox SecretBase_Text_ToyTV, MSGBOX_SIGN
	end

SecretBase_EventScript_SeedotTV::
	msgbox SecretBase_Text_SeedotTV, MSGBOX_SIGN
	end

SecretBase_EventScript_SkittyTV::
	msgbox SecretBase_Text_SkittyTV, MSGBOX_SIGN
	end

@ The neglected berry field. DIG starts the repair, the WAILMER PAIL finishes
@ it. The two flags live in the save; SecretBase_OnLoad repaints the tiles
@ every time the room is entered, so the field survives a reload.
SecretBase_EventScript_BerryField::
	lockall
	goto_if_set FLAG_SECRET_BASE_BERRY_FIELD_RESTORED, SecretBase_EventScript_BerryFieldDone
	goto_if_set FLAG_SECRET_BASE_BERRY_FIELD_TILLED, SecretBase_EventScript_BerryFieldImproving
	msgbox SecretBase_Text_BerryFieldNeglected, MSGBOX_DEFAULT
	specialvar VAR_RESULT, GetSecretBaseDigUser
	goto_if_eq VAR_RESULT, PARTY_SIZE, SecretBase_EventScript_BerryFieldDone
	copyvar VAR_0x8004, VAR_RESULT
	bufferpartymonnick STR_VAR_1, VAR_RESULT
	buffermovename STR_VAR_2, MOVE_DIG
	msgbox SecretBase_Text_BerryFieldUseDig, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SecretBase_EventScript_BerryFieldDone
	msgbox Text_MonUsedFieldMove, MSGBOX_DEFAULT
	closemessage
	setfieldeffectargument 0, VAR_0x8004
	setfieldeffectargument 3, 0
	dofieldeffect FLDEFF_USE_DIG_SOIL
	waitstate
	dofieldeffectsparkle 10, 1, 0
	dofieldeffectsparkle 12, 3, 0
	dofieldeffectsparkle 11, 5, 0
	waitfieldeffect FLDEFF_SPARKLE
	call SecretBase_EventScript_TillBerryFieldTiles
	special DrawWholeMapView
	setflag FLAG_SECRET_BASE_BERRY_FIELD_TILLED
	releaseall
	end

SecretBase_EventScript_BerryFieldImproving:
	msgbox SecretBase_Text_BerryFieldImproving, MSGBOX_DEFAULT
	checkitem ITEM_WAILMER_PAIL
	goto_if_eq VAR_RESULT, FALSE, SecretBase_EventScript_BerryFieldDone
	msgbox SecretBase_Text_BerryFieldUsePail, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SecretBase_EventScript_BerryFieldDone
	closemessage
	special DoWateringBerryTreeAnim
	dofieldeffectsparkle 10, 2, 0
	dofieldeffectsparkle 11, 4, 0
	waitfieldeffect FLDEFF_SPARKLE
	call SecretBase_EventScript_RestoreBerryFieldTiles
	special DrawWholeMapView
	setflag FLAG_SECRET_BASE_BERRY_FIELD_RESTORED
	clearflag FLAG_HIDE_SECRET_BASE_BERRY_TREES
	addobject 17
	addobject 18
	addobject 19
	addobject 20
	addobject 21
	addobject 22
	msgbox SecretBase_Text_BerryFieldRestored, MSGBOX_DEFAULT
	releaseall
	end

SecretBase_EventScript_BerryFieldDone:
	releaseall
	end

SecretBase_EventScript_TillBerryFieldTiles:
	setmetatile 10, 1, METATILE_SecretBaseCustom_BerryPatch_TopMid, FALSE
	setmetatile 11, 1, METATILE_SecretBaseCustom_BerryPatch_TopMid, FALSE
	setmetatile 12, 1, METATILE_SecretBaseCustom_BerryPatch_TopMid, FALSE
	setmetatile 10, 3, 0x37E, FALSE
	setmetatile 11, 3, 0x37E, FALSE
	setmetatile 12, 3, 0x37E, FALSE
	setmetatile 10, 5, METATILE_SecretBaseCustom_BerryPatch_BottomMid, FALSE
	setmetatile 11, 5, METATILE_SecretBaseCustom_BerryPatch_BottomMid, FALSE
	setmetatile 12, 5, METATILE_SecretBaseCustom_BerryPatch_BottomMid, FALSE
	setmetatile 9, 2, METATILE_SecretBaseCustom_BerryPatch_MidLeft, FALSE
	setmetatile 9, 4, METATILE_SecretBaseCustom_BerryPatch_MidLeft, FALSE
	setmetatile 13, 2, METATILE_SecretBaseCustom_BerryPatch_MidRight, FALSE
	setmetatile 13, 4, METATILE_SecretBaseCustom_BerryPatch_MidRight, FALSE
	return

SecretBase_EventScript_RestoreBerryFieldTiles:
	setmetatile 10, 2, METATILE_SecretBaseCustom_BerryPatch_Center, FALSE
	setmetatile 11, 2, METATILE_SecretBaseCustom_BerryPatch_Center, FALSE
	setmetatile 12, 2, METATILE_SecretBaseCustom_BerryPatch_Center, FALSE
	setmetatile 10, 4, METATILE_SecretBaseCustom_BerryPatch_Center, FALSE
	setmetatile 11, 4, METATILE_SecretBaseCustom_BerryPatch_Center, FALSE
	setmetatile 12, 4, METATILE_SecretBaseCustom_BerryPatch_Center, FALSE
	return

SecretBase_Text_SmallIndentInWall::
	.string "There's a small indent in the wall.$"

SecretBase_Text_IndentUseSecretPower::
	.string "There's a small indent in the wall.\p"
	.string "Use the SECRET POWER?$"

SecretBase_Text_DiscoveredSmallCavern::
	.string "Discovered a small cavern!$"

SecretBase_Text_BallSwapped:
	.string "Changed {STR_VAR_1} to a\n"
	.string "{STR_VAR_2}!$"

SecretBase_Text_WhatMusic:
	.string "What music should play in\n"
	.string "your base?$"

SecretBase_Text_LeavePokemon:
	.string "Let a POKéMON out to play?$"

SecretBase_Text_PokemonWillStay:
	.string "{STR_VAR_1} will be let out to play\n"
	.string "every time you visit for now.$"

SecretBase_Text_TakePokemonBack:
	.string "Take {STR_VAR_1} back?$"

SecretBase_Text_PokemonTakenBack:
	.string "{STR_VAR_1} went back into\n"
	.string "its POKé BALL.$"

SecretBase_Text_EggCantStay:
	.string "An EGG can't stay in your base.$"

SecretBase_Text_BaseIsFull:
	.string "Your base is full.\p"
	.string "Take a POKéMON back first.$"

SecretBase_Text_BerryFieldNeglected:
	.string "This looks like it used to be a BERRY\n"
	.string "patch, but it's been neglected.$"

SecretBase_Text_BerryFieldUseDig:
	.string "Use DIG to help till the soil?$"

SecretBase_Text_BerryFieldImproving:
	.string "The BERRY field is improving but\n"
	.string "still needs help.$"

SecretBase_Text_BerryFieldUsePail:
	.string "Use the WAILMER PAIL on the soil?$"

SecretBase_Text_BerryFieldRestored:
	.string "The BERRY field is thriving\n"
	.string "again!$"

@ The three displays in the base's lower hall. The plaque and the ledger are
@ computers, so they boot like the base PC; the plaque then opens a panel with
@ every active clause at once and the ledger opens the encounter map.  Both
@ panels draw over the live field, so the room stays visible behind them.
SecretBase_EventScript_RulesPlaque::
	lockall
	special DoCatchLedgerTurnOnEffect
	playse SE_PC_ON
	waitstate
	special FieldShowClausePanel
	special DoCatchLedgerTurnOffEffect
	releaseall
	end

@ The stone carries its own framed window with the party icons, so it opens a
@ panel rather than a message box.
SecretBase_EventScript_MemorialStone::
	lockall
	special FieldShowMemorialPanel
	releaseall
	end

@ The ledger is a laptop, so it boots like the base PC: the screen flickers
@ between its dark and lit metatiles, then shuts again on the way out.
SecretBase_EventScript_CatchLedger::
	lockall
	special DoCatchLedgerTurnOnEffect
	playse SE_PC_ON
	waitstate
	fadescreen FADE_TO_BLACK
	special FieldShowEncounterLog
	special DoCatchLedgerTurnOffEffect
	releaseall
	end
