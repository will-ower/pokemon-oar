@ Nigel's machine. He describes one of five Pokémon, takes the one the player
@ hands over and scans it into the paradox form that description points at.
@
@ VAR_NIGEL_HOUSE_STATE    0 = never spoken to, 1 = the research pitch is on
@                          offer, 2 = he is waiting for the Pokémon he described.
@ VAR_NIGEL_HOUSE_REQUEST  the description he gave (1-5). Only meaningful while
@                          the state is 2.
@ VAR_TEMP_1               carries that request through the scan. The state is
@                          reset to 1 as soon as the Pokémon is taken, so a save
@                          in the middle of the scene cannot leave the player
@                          with a spent request and no Pokémon to show for it.
@ Each description is asked for exactly once and the machine then stops for
@ good; VAR_NIGEL_HOUSE_STATE 3 is that finished state, and the five ASKED
@ flags are never cleared again.
@
@ TYRANITAR stays out of the pool until FLAG_BADGE08_GET is held. Its source,
@ LARVITAR, sits behind WATERFALL, so asking for it earlier is a request the
@ player cannot complete yet.
@
@ The machine itself stays shut until FLAG_BADGE07_GET: Surf alone puts the
@ player in this house two badges early, so Nigel turns them away when spoken
@ to, before the pitch and before any Pokemon is taken.

Route119_NigelHouse_2_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route119_NigelHouse_2_OnTransition
	.byte 0

@ The pods hold nothing outside a scan, so this also empties the pod after a
@ reload in the middle of the scene.
Route119_NigelHouse_2_OnTransition:
	call Route119_NigelHouse_2_EventScript_HideParadoxMons
	end

Route119_NigelHouse_2_EventScript_HideParadoxMons:
	setflag FLAG_HIDE_NIGEL_HOUSE_IRON_HANDS
	setflag FLAG_HIDE_NIGEL_HOUSE_IRON_THORNS
	setflag FLAG_HIDE_NIGEL_HOUSE_IRON_BUNDLE
	setflag FLAG_HIDE_NIGEL_HOUSE_IRON_TREADS
	setflag FLAG_HIDE_NIGEL_HOUSE_IRON_VALIANT
	return

Route119_NigelHouse_2_EventScript_Nigel::
	lock
	faceplayer
	goto_if_unset FLAG_BADGE07_GET, Route119_NigelHouse_2_EventScript_NotReady
	switch VAR_NIGEL_HOUSE_STATE
	case 0, Route119_NigelHouse_2_EventScript_Intro
	case 1, Route119_NigelHouse_2_EventScript_Pitch
	case 2, Route119_NigelHouse_2_EventScript_CheckForMon
	case 3, Route119_NigelHouse_2_EventScript_ResearchOver
	release
	end

@ Reached by goto, not call, so the whole script ends here and the switch
@ above never runs. The refusal never takes a Pokemon.
Route119_NigelHouse_2_EventScript_NotReady:
	msgbox Route119_NigelHouse_2_Text_NotReady, MSGBOX_DEFAULT
	release
	end

Route119_NigelHouse_2_EventScript_Intro:
	msgbox Route119_NigelHouse_2_Text_Intro, MSGBOX_DEFAULT
	setvar VAR_NIGEL_HOUSE_STATE, 1
	release
	end

Route119_NigelHouse_2_EventScript_Pitch:
	msgbox Route119_NigelHouse_2_Text_ResearchPitch, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, Route119_NigelHouse_2_EventScript_PitchDeclined
	call Route119_NigelHouse_2_EventScript_PickRequest
	goto_if_eq VAR_RESULT, FALSE, Route119_NigelHouse_2_EventScript_NothingReady
	msgbox Route119_NigelHouse_2_Text_BringMeFeatures, MSGBOX_DEFAULT
	closemessage
	switch VAR_NIGEL_HOUSE_REQUEST
	case 1, Route119_NigelHouse_2_EventScript_ShowRequestHariyama
	case 2, Route119_NigelHouse_2_EventScript_ShowRequestTyranitar
	case 3, Route119_NigelHouse_2_EventScript_ShowRequestDelibird
	case 4, Route119_NigelHouse_2_EventScript_ShowRequestDonphan
	case 5, Route119_NigelHouse_2_EventScript_ShowRequestGallade
	release
	end

Route119_NigelHouse_2_EventScript_PitchDeclined:
	msgbox Route119_NigelHouse_2_Text_BusyAnotherTime, MSGBOX_DEFAULT
	release
	end

@ Nothing to draw. Either TYRANITAR is the only one left and still locked, or
@ every description has been used, which can only be reached by saving in the
@ middle of the last scan.
Route119_NigelHouse_2_EventScript_NothingReady:
	call Route119_NigelHouse_2_EventScript_CountRequestsUsed
	goto_if_eq VAR_RESULT, 5, Route119_NigelHouse_2_EventScript_ResearchOver
	msgbox Route119_NigelHouse_2_Text_OneMoreIdea, MSGBOX_DEFAULT
	release
	end

Route119_NigelHouse_2_EventScript_ResearchOver:
	setvar VAR_NIGEL_HOUSE_STATE, 3
	msgbox Route119_NigelHouse_2_Text_ResearchExhausted, MSGBOX_DEFAULT
	release
	end

Route119_NigelHouse_2_EventScript_ShowRequestHariyama:
	msgbox Route119_NigelHouse_2_Text_RequestHariyama, MSGBOX_DEFAULT
	goto Route119_NigelHouse_2_EventScript_RequestGiven

Route119_NigelHouse_2_EventScript_ShowRequestTyranitar:
	msgbox Route119_NigelHouse_2_Text_RequestTyranitar, MSGBOX_DEFAULT
	goto Route119_NigelHouse_2_EventScript_RequestGiven

Route119_NigelHouse_2_EventScript_ShowRequestDelibird:
	msgbox Route119_NigelHouse_2_Text_RequestDelibird, MSGBOX_DEFAULT
	goto Route119_NigelHouse_2_EventScript_RequestGiven

Route119_NigelHouse_2_EventScript_ShowRequestDonphan:
	msgbox Route119_NigelHouse_2_Text_RequestDonphan, MSGBOX_DEFAULT
	goto Route119_NigelHouse_2_EventScript_RequestGiven

Route119_NigelHouse_2_EventScript_ShowRequestGallade:
	msgbox Route119_NigelHouse_2_Text_RequestGallade, MSGBOX_DEFAULT
	goto Route119_NigelHouse_2_EventScript_RequestGiven

Route119_NigelHouse_2_EventScript_RequestGiven:
	setvar VAR_NIGEL_HOUSE_STATE, 2
	release
	end

@ Draws one of the five descriptions and marks it used. Each description is only
@ ever asked for once, so the draw retries while it lands on a spent one. Once
@ all five have been asked the cycle starts over and the machine stays testable.
Route119_NigelHouse_2_EventScript_PickRequest:
	setvar VAR_RESULT, FALSE
	goto_if_unset FLAG_NIGEL_ASKED_HARIYAMA, Route119_NigelHouse_2_EventScript_DrawRequest
	goto_if_unset FLAG_NIGEL_ASKED_DELIBIRD, Route119_NigelHouse_2_EventScript_DrawRequest
	goto_if_unset FLAG_NIGEL_ASKED_DONPHAN, Route119_NigelHouse_2_EventScript_DrawRequest
	goto_if_unset FLAG_NIGEL_ASKED_GALLADE, Route119_NigelHouse_2_EventScript_DrawRequest
	goto_if_unset FLAG_BADGE08_GET, Route119_NigelHouse_2_EventScript_PickRequestEnd
	goto_if_unset FLAG_NIGEL_ASKED_TYRANITAR, Route119_NigelHouse_2_EventScript_DrawRequest

@ Nothing to draw: VAR_RESULT stays FALSE.
Route119_NigelHouse_2_EventScript_PickRequestEnd:
	return

Route119_NigelHouse_2_EventScript_DrawRequest:
	random 5
	addvar VAR_RESULT, 1
	copyvar VAR_NIGEL_HOUSE_REQUEST, VAR_RESULT
	setvar VAR_RESULT, TRUE
	switch VAR_NIGEL_HOUSE_REQUEST
	case 1, Route119_NigelHouse_2_EventScript_TakeHariyamaSlot
	case 2, Route119_NigelHouse_2_EventScript_TakeTyranitarSlot
	case 3, Route119_NigelHouse_2_EventScript_TakeDelibirdSlot
	case 4, Route119_NigelHouse_2_EventScript_TakeDonphanSlot
	case 5, Route119_NigelHouse_2_EventScript_TakeGalladeSlot
	return

Route119_NigelHouse_2_EventScript_TakeHariyamaSlot:
	goto_if_set FLAG_NIGEL_ASKED_HARIYAMA, Route119_NigelHouse_2_EventScript_DrawRequest
	setflag FLAG_NIGEL_ASKED_HARIYAMA
	return

Route119_NigelHouse_2_EventScript_TakeTyranitarSlot:
	goto_if_unset FLAG_BADGE08_GET, Route119_NigelHouse_2_EventScript_DrawRequest
	goto_if_set FLAG_NIGEL_ASKED_TYRANITAR, Route119_NigelHouse_2_EventScript_DrawRequest
	setflag FLAG_NIGEL_ASKED_TYRANITAR
	return

Route119_NigelHouse_2_EventScript_TakeDelibirdSlot:
	goto_if_set FLAG_NIGEL_ASKED_DELIBIRD, Route119_NigelHouse_2_EventScript_DrawRequest
	setflag FLAG_NIGEL_ASKED_DELIBIRD
	return

Route119_NigelHouse_2_EventScript_TakeDonphanSlot:
	goto_if_set FLAG_NIGEL_ASKED_DONPHAN, Route119_NigelHouse_2_EventScript_DrawRequest
	setflag FLAG_NIGEL_ASKED_DONPHAN
	return

Route119_NigelHouse_2_EventScript_TakeGalladeSlot:
	goto_if_set FLAG_NIGEL_ASKED_GALLADE, Route119_NigelHouse_2_EventScript_DrawRequest
	setflag FLAG_NIGEL_ASKED_GALLADE
	return

@ Loads VAR_0x8004 with the species Nigel asked for. Request 5 accepts either
@ GALLADE or GARDEVOIR, so VAR_RESULT says whether the player has one and
@ VAR_0x8004 ends up holding the species that matched.
Route119_NigelHouse_2_EventScript_CheckRequestedSpecies:
	call Route119_NigelHouse_2_EventScript_LoadRequestedSpecies
	specialvar VAR_RESULT, ScriptPartyHasSpecies
	goto_if_eq VAR_RESULT, TRUE, Route119_NigelHouse_2_EventScript_CheckRequestedSpeciesEnd
	goto_if_ne VAR_NIGEL_HOUSE_REQUEST, 5, Route119_NigelHouse_2_EventScript_CheckRequestedSpeciesEnd
	setvar VAR_0x8004, SPECIES_GARDEVOIR
	specialvar VAR_RESULT, ScriptPartyHasSpecies
Route119_NigelHouse_2_EventScript_CheckRequestedSpeciesEnd:
	return

Route119_NigelHouse_2_EventScript_LoadRequestedSpecies:
	switch VAR_NIGEL_HOUSE_REQUEST
	case 1, Route119_NigelHouse_2_EventScript_LoadHariyama
	case 2, Route119_NigelHouse_2_EventScript_LoadTyranitar
	case 3, Route119_NigelHouse_2_EventScript_LoadDelibird
	case 4, Route119_NigelHouse_2_EventScript_LoadDonphan
	case 5, Route119_NigelHouse_2_EventScript_LoadGallade
	return

Route119_NigelHouse_2_EventScript_LoadHariyama:
	setvar VAR_0x8004, SPECIES_HARIYAMA
	return

Route119_NigelHouse_2_EventScript_LoadTyranitar:
	setvar VAR_0x8004, SPECIES_TYRANITAR
	return

Route119_NigelHouse_2_EventScript_LoadDelibird:
	setvar VAR_0x8004, SPECIES_DELIBIRD
	return

Route119_NigelHouse_2_EventScript_LoadDonphan:
	setvar VAR_0x8004, SPECIES_DONPHAN
	return

Route119_NigelHouse_2_EventScript_LoadGallade:
	setvar VAR_0x8004, SPECIES_GALLADE
	return

Route119_NigelHouse_2_EventScript_CheckForMon:
	call Route119_NigelHouse_2_EventScript_CheckRequestedSpecies
	goto_if_eq VAR_RESULT, FALSE, Route119_NigelHouse_2_EventScript_WrongMon
	msgbox Route119_NigelHouse_2_Text_SeeThePokemon, MSGBOX_DEFAULT
	closemessage
	@ The menu hands the chosen slot back in VAR_0x8004. Both checks resolve the
	@ request from VAR_NIGEL_HOUSE_REQUEST, so nothing has to survive the menu.
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Route119_NigelHouse_2_EventScript_ReadyLater
	specialvar VAR_RESULT, ScriptChosenPartyMonMatches
	goto_if_eq VAR_RESULT, FALSE, Route119_NigelHouse_2_EventScript_WrongMon
	msgbox Route119_NigelHouse_2_Text_ThatsTheOne, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, Route119_NigelHouse_2_EventScript_ReadyLater
	@ 0 = not the described POKeMON, 2 = the player's last one.
	specialvar VAR_RESULT, ScriptTakeChosenPartyMon
	goto_if_eq VAR_RESULT, 0, Route119_NigelHouse_2_EventScript_WrongMon
	goto_if_eq VAR_RESULT, 2, Route119_NigelHouse_2_EventScript_NeedAnotherMon
	@ The YES/NO box is still up when the answer is taken, so it has to go before
	@ Nigel walks off to the machine.
	closemessage
	copyvar VAR_TEMP_1, VAR_NIGEL_HOUSE_REQUEST
	setvar VAR_NIGEL_HOUSE_STATE, 1
	setvar VAR_NIGEL_HOUSE_REQUEST, 0
	goto Route119_NigelHouse_2_EventScript_ScanScene

Route119_NigelHouse_2_EventScript_WrongMon:
	msgbox Route119_NigelHouse_2_Text_WrongMon, MSGBOX_DEFAULT
	release
	end

Route119_NigelHouse_2_EventScript_ReadyLater:
	msgbox Route119_NigelHouse_2_Text_ReadyLater, MSGBOX_DEFAULT
	release
	end

Route119_NigelHouse_2_EventScript_NeedAnotherMon:
	msgbox Route119_NigelHouse_2_Text_NeedAnotherMon, MSGBOX_DEFAULT
	release
	end

@ Nigel takes the Pokémon to the machine. Movement actions ignore collision, so
@ his route follows the room's open row rather than the furniture it crosses.
Route119_NigelHouse_2_EventScript_ScanScene:
	lockall
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_NIGEL, Route119_NigelHouse_2_Movement_NigelToMachine
	waitmovement 0
	delay 30
	playse SE_RG_DOOR
	setmetatile 3, 3, 0x0B6, TRUE
	special DrawWholeMapView
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_NIGEL, Route119_NigelHouse_2_Movement_NigelCheckPanels
	waitmovement 0
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_NIGEL, Route119_NigelHouse_2_Movement_NigelBackToDesk
	waitmovement 0
	msgbox Route119_NigelHouse_2_Text_GoStandOverThere, MSGBOX_DEFAULT
	closemessage
	@ Nigel can be spoken to from any of the four tiles around his desk, so the
	@ route to the pad (8,6) is picked from where the player actually stands.
	getplayerxy VAR_TEMP_2, VAR_TEMP_3
	goto_if_eq VAR_TEMP_3, 8, Route119_NigelHouse_2_EventScript_PlayerWalksFromSouth
	goto_if_eq VAR_TEMP_3, 6, Route119_NigelHouse_2_EventScript_PlayerWalksFromNorth
	goto_if_eq VAR_TEMP_2, 4, Route119_NigelHouse_2_EventScript_PlayerWalksFromWest
	goto_if_eq VAR_TEMP_2, 6, Route119_NigelHouse_2_EventScript_PlayerWalksFromEast
	@ Anything else is left standing where it is; the scene does not depend on the
	@ player reaching the pad.
	goto Route119_NigelHouse_2_EventScript_MachineRuns

Route119_NigelHouse_2_EventScript_PlayerWalksFromSouth:
	applymovement LOCALID_PLAYER, Route119_NigelHouse_2_Movement_PlayerToPadFromSouth
	waitmovement 0
	goto Route119_NigelHouse_2_EventScript_MachineRuns

Route119_NigelHouse_2_EventScript_PlayerWalksFromNorth:
	applymovement LOCALID_PLAYER, Route119_NigelHouse_2_Movement_PlayerToPadFromNorth
	waitmovement 0
	goto Route119_NigelHouse_2_EventScript_MachineRuns

Route119_NigelHouse_2_EventScript_PlayerWalksFromWest:
	applymovement LOCALID_PLAYER, Route119_NigelHouse_2_Movement_PlayerToPadFromWest
	waitmovement 0
	goto Route119_NigelHouse_2_EventScript_MachineRuns

Route119_NigelHouse_2_EventScript_PlayerWalksFromEast:
	applymovement LOCALID_PLAYER, Route119_NigelHouse_2_Movement_PlayerToPadFromEast
	waitmovement 0
	goto Route119_NigelHouse_2_EventScript_MachineRuns

Route119_NigelHouse_2_EventScript_MachineRuns:
	playse SE_PC_ON
	delay 24
	playse SE_SWITCH
	delay 16
	playse SE_M_THUNDERBOLT
	delay 20
	playse SE_M_THUNDERBOLT
	delay 16
	fadescreen FADE_TO_WHITE
	delay 16
	fadescreen FADE_FROM_WHITE
	delay 24
	playse SE_RG_DOOR
	setmetatile 8, 3, 0x08B, TRUE
	special DrawWholeMapView
	waitse
	switch VAR_TEMP_1
	case 1, Route119_NigelHouse_2_EventScript_ScanHariyama
	case 2, Route119_NigelHouse_2_EventScript_ScanTyranitar
	case 3, Route119_NigelHouse_2_EventScript_ScanDelibird
	case 4, Route119_NigelHouse_2_EventScript_ScanDonphan
	case 5, Route119_NigelHouse_2_EventScript_ScanGallade
	releaseall
	end

Route119_NigelHouse_2_EventScript_ScanHariyama:
	clearflag FLAG_HIDE_NIGEL_HOUSE_IRON_HANDS
	addobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_HANDS
	setvar VAR_0x8004, SPECIES_IRON_HANDS
	setwildbattle SPECIES_IRON_HANDS, 40
	call Route119_NigelHouse_2_EventScript_ParadoxYell
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_HANDS, Route119_NigelHouse_2_Movement_ParadoxCharge
	waitmovement 0
	call Route119_NigelHouse_2_EventScript_ParadoxBattle
	removeobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_HANDS
	goto Route119_NigelHouse_2_EventScript_ScanSceneEnd

Route119_NigelHouse_2_EventScript_ScanTyranitar:
	clearflag FLAG_HIDE_NIGEL_HOUSE_IRON_THORNS
	addobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_THORNS
	setvar VAR_0x8004, SPECIES_IRON_THORNS
	setwildbattle SPECIES_IRON_THORNS, 40
	call Route119_NigelHouse_2_EventScript_ParadoxYell
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_THORNS, Route119_NigelHouse_2_Movement_ParadoxCharge
	waitmovement 0
	call Route119_NigelHouse_2_EventScript_ParadoxBattle
	removeobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_THORNS
	goto Route119_NigelHouse_2_EventScript_ScanSceneEnd

Route119_NigelHouse_2_EventScript_ScanDelibird:
	clearflag FLAG_HIDE_NIGEL_HOUSE_IRON_BUNDLE
	addobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_BUNDLE
	setvar VAR_0x8004, SPECIES_IRON_BUNDLE
	setwildbattle SPECIES_IRON_BUNDLE, 40
	call Route119_NigelHouse_2_EventScript_ParadoxYell
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_BUNDLE, Route119_NigelHouse_2_Movement_ParadoxCharge
	waitmovement 0
	call Route119_NigelHouse_2_EventScript_ParadoxBattle
	removeobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_BUNDLE
	goto Route119_NigelHouse_2_EventScript_ScanSceneEnd

Route119_NigelHouse_2_EventScript_ScanDonphan:
	clearflag FLAG_HIDE_NIGEL_HOUSE_IRON_TREADS
	addobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_TREADS
	setvar VAR_0x8004, SPECIES_IRON_TREADS
	setwildbattle SPECIES_IRON_TREADS, 40
	call Route119_NigelHouse_2_EventScript_ParadoxYell
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_TREADS, Route119_NigelHouse_2_Movement_ParadoxCharge
	waitmovement 0
	call Route119_NigelHouse_2_EventScript_ParadoxBattle
	removeobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_TREADS
	goto Route119_NigelHouse_2_EventScript_ScanSceneEnd

Route119_NigelHouse_2_EventScript_ScanGallade:
	clearflag FLAG_HIDE_NIGEL_HOUSE_IRON_VALIANT
	addobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_VALIANT
	setvar VAR_0x8004, SPECIES_IRON_VALIANT
	setwildbattle SPECIES_IRON_VALIANT, 40
	call Route119_NigelHouse_2_EventScript_ParadoxYell
	applymovement LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_VALIANT, Route119_NigelHouse_2_Movement_ParadoxCharge
	waitmovement 0
	call Route119_NigelHouse_2_EventScript_ParadoxBattle
	removeobject LOCALID_ROUTE119_NIGEL_HOUSE_2_IRON_VALIANT
	goto Route119_NigelHouse_2_EventScript_ScanSceneEnd

Route119_NigelHouse_2_EventScript_ParadoxYell:
	playmoncry VAR_0x8004, CRY_MODE_ENCOUNTER
	waitmoncry
	msgbox Route119_NigelHouse_2_Text_LookOutItSeemsAngry, MSGBOX_DEFAULT
	closemessage
	return

@ Each scan path removes the sprite afterwards, so nothing has to be guessed
@ about which object the battle belonged to.
Route119_NigelHouse_2_EventScript_ParadoxBattle:
	special BattleSetup_StartLegendaryBattle
	return

@ The scan that just ended is the Nth description taken, so the ASKED flags
@ double as the count: 1 gets the first-battle reaction, 2-4 a short nod, and 5
@ closes the research for good.
Route119_NigelHouse_2_EventScript_ScanSceneEnd:
	call Route119_NigelHouse_2_EventScript_CountRequestsUsed
	goto_if_eq VAR_RESULT, 5, Route119_NigelHouse_2_EventScript_ScanSceneEndComplete
	goto_if_eq VAR_RESULT, 1, Route119_NigelHouse_2_EventScript_ScanSceneEndDone
	msgbox Route119_NigelHouse_2_Text_WellDone, MSGBOX_DEFAULT
	closemessage
	goto Route119_NigelHouse_2_EventScript_ScanSceneEndDone

Route119_NigelHouse_2_EventScript_ScanSceneEndComplete:
	setvar VAR_NIGEL_HOUSE_STATE, 3
	msgbox Route119_NigelHouse_2_Text_ResearchExhausted, MSGBOX_DEFAULT
	closemessage
Route119_NigelHouse_2_EventScript_ScanSceneEndDone:
	releaseall
	end

Route119_NigelHouse_2_EventScript_CountRequestsUsed:
	setvar VAR_RESULT, 0
	call_if_set FLAG_NIGEL_ASKED_HARIYAMA, Route119_NigelHouse_2_EventScript_CountRequestsUsedIncrement
	call_if_set FLAG_NIGEL_ASKED_TYRANITAR, Route119_NigelHouse_2_EventScript_CountRequestsUsedIncrement
	call_if_set FLAG_NIGEL_ASKED_DELIBIRD, Route119_NigelHouse_2_EventScript_CountRequestsUsedIncrement
	call_if_set FLAG_NIGEL_ASKED_DONPHAN, Route119_NigelHouse_2_EventScript_CountRequestsUsedIncrement
	call_if_set FLAG_NIGEL_ASKED_GALLADE, Route119_NigelHouse_2_EventScript_CountRequestsUsedIncrement
	return

Route119_NigelHouse_2_EventScript_CountRequestsUsedIncrement:
	addvar VAR_RESULT, 1
	return

@ Nigel's desk is the tile pair west of him at (4,6)-(4,7), so the route leaves
@ his spot at (5,7) through the open row 5 and turns up at the panel column.
Route119_NigelHouse_2_Movement_NigelToMachine:
	walk_up
	walk_up
	walk_left
	walk_left
	walk_up
	face_up
	delay_16
	delay_16
	step_end

Route119_NigelHouse_2_Movement_NigelCheckPanels:
	walk_down
	walk_right
	walk_right
	face_up
	delay_16
	walk_right
	face_up
	delay_16
	step_end

Route119_NigelHouse_2_Movement_NigelBackToDesk:
	walk_left
	walk_down
	walk_down
	face_left
	step_end

@ Every route ends on (8,6) facing north, the pad the pod above it feeds.
Route119_NigelHouse_2_Movement_PlayerToPadFromSouth:
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	face_up
	step_end

Route119_NigelHouse_2_Movement_PlayerToPadFromNorth:
	walk_right
	walk_right
	walk_right
	face_up
	step_end

Route119_NigelHouse_2_Movement_PlayerToPadFromWest:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	face_up
	step_end

Route119_NigelHouse_2_Movement_PlayerToPadFromEast:
	walk_right
	walk_right
	walk_up
	face_up
	step_end

Route119_NigelHouse_2_Movement_ParadoxCharge:
	walk_faster_down
	step_end

Route119_NigelHouse_2_Text_Intro:
	.string "Oh hey! Welcome in, please\n"
	.string "forgive the mess.\p"
	.string "My name is Nigel.\n"
	.string "I'm a bit of a pokemaniac… heh.$"

Route119_NigelHouse_2_Text_ResearchPitch:
	.string "I've been working on this machine\n"
	.string "that is supposed to enhance the\l"
	.string "capability of pokemon.\p"
	.string "It follows some very prominent\n"
	.string "research.\p"
	.string "Would you like to help me test\n"
	.string "it out?$"

Route119_NigelHouse_2_Text_NotReady:
	.string "Hm? Sorry, you aren't ready for this.\p"
	.string "Come back once you're stronger.$"

Route119_NigelHouse_2_Text_BusyAnotherTime:
	.string "Alright then, I see you're busy.\n"
	.string "Maybe another time.$"

Route119_NigelHouse_2_Text_BringMeFeatures:
	.string "Great! I was hoping you could bring\n"
	.string "me a pokemon that exhibits these\l"
	.string "features:$"

Route119_NigelHouse_2_Text_RequestHariyama:
	.string "A pokemon that is as strong as\n"
	.string "a sumo wrestler!$"

Route119_NigelHouse_2_Text_RequestTyranitar:
	.string "A tyrant pokemon capable of\n"
	.string "smashing mountains!$"

Route119_NigelHouse_2_Text_RequestDelibird:
	.string "A generous delivery pokemon!$"

Route119_NigelHouse_2_Text_RequestDonphan:
	.string "A pokemon who can roll around and\n"
	.string "smash through obstacles!$"

Route119_NigelHouse_2_Text_RequestGallade:
	.string "A gallant swordsman pokemon or\n"
	.string "a graceful counterpart!$"

Route119_NigelHouse_2_Text_WrongMon:
	.string "Hmm… that's not what \n"
	.string "I was thinking...\p"
	.string "Bring me a different Pokémon.$"

Route119_NigelHouse_2_Text_ThatsTheOne:
	.string "Yes! That fits what I envisioned!\n"
	.string "Are you ready? You...\p"
	.string "might not get your pokemon back...\p"
	.string "at least in the same shape...$"

Route119_NigelHouse_2_Text_ReadyLater:
	.string "Alright let me know when\n"
	.string "you're ready.$"

Route119_NigelHouse_2_Text_SeeThePokemon:
	.string "Great, let me see the Pokémon.$"

Route119_NigelHouse_2_Text_NeedAnotherMon:
	.string "I can't take your only Pokémon!$"

Route119_NigelHouse_2_Text_GoStandOverThere:
	.string "Alright go stand over there and\n"
	.string "wait for your Pokémon!$"

Route119_NigelHouse_2_Text_LookOutItSeemsAngry:
	.string "Look out! It seems angry!$"

Route119_NigelHouse_2_Text_OneMoreIdea:
	.string "I think there's one more I have an\n"
	.string "idea on, but it's not ready yet...$"

Route119_NigelHouse_2_Text_FirstBattleReaction:
	.string "PHEW! heh heh... that was\n"
	.string "unexpected.\p"
	.string "Thanks for saving us, I suppose\n"
	.string "we'll have to be more careful\l"
	.string "next time.$"

Route119_NigelHouse_2_Text_WellDone:
	.string "Well done! Let me know when\n"
	.string "you're ready to do more research.$"

Route119_NigelHouse_2_Text_ResearchExhausted:
	.string "Well that's all my research I\n"
	.string "think I can accomplish at this\l"
	.string "point...\p"
	.string "boy I bit off more than I\n"
	.string "could chew.\p"
	.string "However... that Bill guy did warn\n"
	.string "me about this machine he sold me...\p"
	.string "Something about a mishap with\n"
	.string "a clefairy...Hm...$"

@ PC_LOCATION_OTHER is the right entry here: the room's PC is the plain
@ METATILE_Building_PC_Off tile, so the special swaps it for the lit twin and
@ flickers the screen while it does. This is the full PC so the storage system
@ is reachable, not the plain item PC the bedrooms and professor's lab carry.
Route119_NigelHouse_2_EventScript_PC::
	goto EventScript_PC
