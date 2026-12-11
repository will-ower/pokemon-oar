AbandonedShip_SunkFloorCorridors_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, AbandonedShip_SunkFloorCorridors_OnResume
	.byte 0

AbandonedShip_SunkFloorCorridors_OnResume:
	setdivewarp MAP_ABANDONED_SHIP_UNDERWATER3, 9, 4
	end
