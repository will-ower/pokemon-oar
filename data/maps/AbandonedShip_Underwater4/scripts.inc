AbandonedShip_Underwater4_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, AbandonedShip_Underwater4_OnResume
	.byte 0

AbandonedShip_Underwater4_OnResume:
	setdivewarp MAP_ABANDONED_SHIP_SUNK_FLOOR_ROOMS_B1F, 19, 25
	end
