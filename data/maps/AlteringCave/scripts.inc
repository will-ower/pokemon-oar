AlteringCave_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AlteringCave_OnTransition
	.byte 0

AlteringCave_OnTransition:
	setflag FLAG_LANDMARK_ALTERING_CAVE
	end

@ Braille wall at (27,10), read from the cracked floor tile at (27,11).
@ With the RAINBOW KEY in the Bag it sinks into the slot, the floor gives way
@ and the player drops into Altering Cave 1F.
AlteringCave_EventScript_BrailleWall::
	lockall
	goto_if_set FLAG_ALTERING_CAVE_BRAILLE_OPEN, AlteringCave_EventScript_ReadBrailleWall
	checkitem ITEM_RAINBOW_KEY, 1
	compare VAR_RESULT, FALSE
	goto_if_eq AlteringCave_EventScript_ReadBrailleWall
	msgbox AlteringCave_Text_RainbowKeyFits, MSGBOX_DEFAULT
	playse SE_UNLOCK
	waitse
	setflag FLAG_ALTERING_CAVE_BRAILLE_OPEN
	setmetatile 27, 11, METATILE_Cave_CrackedFloor_Hole, TRUE
	special DrawWholeMapView
	delay 20
	applymovement LOCALID_PLAYER, Movement_SetInvisible
	waitmovement 0
	playse SE_FALL
	delay 60
	warp MAP_ALTERING_CAVE_1F, 33, 20
	waitstate
	end

AlteringCave_EventScript_ReadBrailleWall::
	braillemsgbox AlteringCave_Braille_LikeLightThroughGlass
	releaseall
	end

AlteringCave_Text_RainbowKeyFits:
	.string "The Rainbow Key feels\n"
	.string "drawn to the stone...\p"
	.string "It fits!$"

