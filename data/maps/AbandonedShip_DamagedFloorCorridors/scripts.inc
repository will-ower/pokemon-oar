AbandonedShip_DamagedFloorCorridors_MapScripts::
	.byte 0

AbandonedShip_DamagedFloorCorridors_EventScript_CollapseWarning::
	lockall
	msgbox AbandonedShip_DamagedFloorCorridors_Text_CollapseWarning, MSGBOX_DEFAULT
	goto_if_eq VAR_FACING, DIR_SOUTH, AbandonedShip_DamagedFloorCorridors_EventScript_PushBackNorth
	applymovement OBJ_EVENT_ID_PLAYER, AbandonedShip_DamagedFloorCorridors_Movement_TurnBackEast
	waitmovement 0
	releaseall
	end

AbandonedShip_DamagedFloorCorridors_EventScript_PushBackNorth::
	applymovement OBJ_EVENT_ID_PLAYER, AbandonedShip_DamagedFloorCorridors_Movement_TurnBackNorth
	waitmovement 0
	releaseall
	end

AbandonedShip_DamagedFloorCorridors_Movement_TurnBackEast:
	face_right
	walk_right
	step_end

AbandonedShip_DamagedFloorCorridors_Movement_TurnBackNorth:
	face_up
	walk_up
	step_end

AbandonedShip_DamagedFloorCorridors_Text_CollapseWarning:
	.string "This level of the ship is falling\n"
	.string "apart… It looks like it could\l"
	.string "collapse into the sea at any\l"
	.string "moment.$"
