MeteorFalls_Summit_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, MeteorFalls_Summit_OnResume
	.byte 0

@ ON_RESUME also fires when the player comes back from the battle, which is why
@ the sky sparkles are started here instead of on transition.
MeteorFalls_Summit_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, MeteorFalls_Summit_EventScript_TryRemoveRoaringMoon
	special StartNightSkySparkles
	end

@ The tile at the bottom of the falls is deep water, so the warp event on it
@ never fires on its own - a warp needs a door or ladder behaviour. Surfing
@ south onto the tile lands on this trigger instead, which crosses to the
@ warp on the 1F_1R side of the falls.
MeteorFalls_Summit_EventScript_ExitWaterfall::
	warp MAP_METEOR_FALLS_1F_1R, 16, 0
	end

@ Saving mid-battle skips the scene's own cleanup, so a caught Roaring Moon is
@ flagged and taken off the map here.
MeteorFalls_Summit_EventScript_TryRemoveRoaringMoon::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	removeobject LOCALID_METEOR_FALLS_SUMMIT_ROARING_MOON
	return

@ Triggered at (15,16), straight under the hovering mon.
MeteorFalls_Summit_EventScript_RoaringMoonScene::
	goto_if_set FLAG_DEFEATED_METEOR_FALLS_ROARING_MOON, MeteorFalls_Summit_EventScript_SceneEnd
	lockall
	fadeoutbgm 1
	@ It calls from off-screen first, so the beat before the descent reads as an
	@ approach instead of a frozen frame.
	playmoncry SPECIES_ROARING_MOON, CRY_MODE_NORMAL
	waitmoncry
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	applymovement LOCALID_METEOR_FALLS_SUMMIT_ROARING_MOON, MeteorFalls_Summit_Movement_RoaringMoonDescend
	waitmovement 0
	playmoncry SPECIES_ROARING_MOON, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_ROARING_MOON, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, MeteorFalls_Summit_EventScript_RoaringMoonDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, MeteorFalls_Summit_EventScript_RoaringMoonDefeated
	@ It ran: climb back into the sky and let the scene be replayed.
	applymovement LOCALID_METEOR_FALLS_SUMMIT_ROARING_MOON, MeteorFalls_Summit_Movement_RoaringMoonAscend
	waitmovement 0
	fadedefaultbgm
	releaseall
	end

MeteorFalls_Summit_EventScript_RoaringMoonDefeated::
	setflag FLAG_DEFEATED_METEOR_FALLS_ROARING_MOON
	releaseall
	end

MeteorFalls_Summit_EventScript_SceneEnd::
	end

@ Four tiles down from (15,11) to (15,15) at walking pace. A slide per tile with
@ delay_16 between them read as a hop rather than a descent; the ordinary step
@ animation runs straight through the four tiles. Movement actions ignore
@ collision, so the mon still crosses the black sky. It has to start no higher
@ than row 11 - object events only exist inside the camera's spawn window
@ (pos.y = player - 7), and at (15,8) the mon was never created, so the whole
@ scene ran against an object that was not there.
MeteorFalls_Summit_Movement_RoaringMoonDescend:
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

MeteorFalls_Summit_Movement_RoaringMoonAscend:
	walk_up
	walk_up
	walk_up
	walk_up
	step_end
