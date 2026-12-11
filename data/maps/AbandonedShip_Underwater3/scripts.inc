AbandonedShip_Underwater3_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, AbandonedShip_Underwater3_OnResume
	.byte 0

AbandonedShip_Underwater3_OnResume:
	setdivewarp MAP_ABANDONED_SHIP_SUNK_FLOOR_CORRIDORS, 1, 6
	end
