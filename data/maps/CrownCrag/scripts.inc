CrownCrag_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, CrownCrag_OnFrame
	.byte 0

CrownCrag_OnFrame:
	map_script_2 VAR_CROWN_CRAG_VOYAGE, TRUE, CrownCrag_EventScript_ArriveBySea
	.2byte 0

@ The Slateport sailor drops the player on the tile above him; both turn to
@ face each other before he gives his warning.
CrownCrag_EventScript_ArriveBySea::
	lockall
	setvar VAR_CROWN_CRAG_VOYAGE, FALSE
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterDown
	applymovement LOCALID_CROWN_CRAG_SAILOR, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	msgbox CrownCrag_Text_SailorWelcome, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

CrownCrag_EventScript_Sailor::
	lock
	faceplayer
	msgbox CrownCrag_Text_SailorReturn, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, CrownCrag_EventScript_AsYouLike
	msgbox EventTicket_Text_SailHome, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_LAST_TALKED, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	delay 30
	hideobjectat LOCALID_CROWN_CRAG_SAILOR, MAP_CROWN_CRAG
	setvar VAR_0x8004, LOCALID_CROWN_CRAG_SS_TIDAL
	call Common_EventScript_FerryDepartIsland
	warp MAP_SLATEPORT_CITY_HARBOR, 8, 11
	waitstate
	release
	end

CrownCrag_EventScript_AsYouLike::
	msgbox EventTicket_Text_AsYouLike, MSGBOX_DEFAULT
	release
	end
