VerdanturfTown_PokemonCenter_1F_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, VerdanturfTown_PokemonCenter_1F_OnTransition
	map_script MAP_SCRIPT_ON_RESUME, CableClub_OnResume
	.byte 0

VerdanturfTown_PokemonCenter_1F_OnTransition:
	setrespawn HEAL_LOCATION_VERDANTURF_TOWN
	call Common_EventScript_UpdateBrineyLocation
	goto_if_set FLAG_BILL_LEFT_VERDANTURF, VerdanturfTown_PokemonCenter_1F_EventScript_BillGone
	goto_if_unset FLAG_RUSTURF_TUNNEL_OPENED, VerdanturfTown_PokemonCenter_1F_EventScript_BillNotYetHere
	clearflag FLAG_HIDE_VERDANTURF_POKECENTER_BILL
	end

@ BILL is the visitor who could not reach DEVON CORP because of the cave-in,
@ so he only shows up once the RUSTURF TUNNEL rubble is gone.
VerdanturfTown_PokemonCenter_1F_EventScript_BillNotYetHere::
	setflag FLAG_HIDE_VERDANTURF_POKECENTER_BILL
	end

@ Once the storage scene is over he is waiting in RUSTBORO and must stay gone
@ even though the tunnel is open by then.
VerdanturfTown_PokemonCenter_1F_EventScript_BillGone::
	setflag FLAG_HIDE_VERDANTURF_POKECENTER_BILL
	end

VerdanturfTown_PokemonCenter_1F_EventScript_Nurse::
	setvar VAR_0x800B, LOCALID_VERDANTURF_NURSE
	call Common_EventScript_PkmnCenterNurse
	waitmessage
	waitbuttonpress
	release
	end

VerdanturfTown_PokemonCenter_1F_EventScript_Gentleman::
	msgbox VerdanturfTown_PokemonCenter_1F_Text_FaithInYourPokemon, MSGBOX_NPC
	end

VerdanturfTown_PokemonCenter_1F_EventScript_ExpertM::
	msgbox VerdanturfTown_PokemonCenter_1F_Text_VisitForBattleTent, MSGBOX_NPC
	end

VerdanturfTown_PokemonCenter_1F_Text_FaithInYourPokemon:
	.string "You can't consider yourself a real\n"
	.string "TRAINER if you don't have faith\l"
	.string "in your POKéMON.\p"
	.string "Only those people who can believe\n"
	.string "in their battling POKéMON can win\l"
	.string "through to the very end.$"

VerdanturfTown_PokemonCenter_1F_Text_VisitForBattleTent:
	.string "The reason why anyone would visit\n"
	.string "VERDANTURF…\p"
	.string "It's the BATTLE TENT. It goes without\n"
	.string "saying.\p"
	.string "Or is there somebody here that you\n"
	.string "came to see?$"


VerdanturfTown_PokemonCenter_1F_EventScript_Bill::
	lock
	faceplayer
	msgbox VerdanturfTown_PokemonCenter_1F_Text_BillAtThePC
	applymovement LOCALID_VERDANTURF_POKECENTER_BILL, VerdanturfTown_PokemonCenter_1F_Movement_BillBackToThePC
	waitmovement 0
	faceplayer
	msgbox VerdanturfTown_PokemonCenter_1F_Text_BillWillYouTakeIt, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VerdanturfTown_PokemonCenter_1F_EventScript_BillDeclined
	goto VerdanturfTown_PokemonCenter_1F_EventScript_BillAccepted
	end

VerdanturfTown_PokemonCenter_1F_EventScript_BillDeclined::
	msgbox VerdanturfTown_PokemonCenter_1F_Text_BillDeclined
	goto VerdanturfTown_PokemonCenter_1F_EventScript_BillLeave
	end

@ Saying yes hands the EEVEE over on the spot; the courtyard only offers it
@ again to players who turned him down here.
VerdanturfTown_PokemonCenter_1F_EventScript_BillAccepted::
	msgbox VerdanturfTown_PokemonCenter_1F_Text_BillAccepted
	setvar VAR_TEMP_TRANSFERRED_SPECIES, SPECIES_EEVEE
	givemon SPECIES_EEVEE, 25
	goto_if_eq VAR_RESULT, 0, VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeParty
	goto_if_eq VAR_RESULT, 1, VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveePC
	goto Common_EventScript_NoMoreRoomForPokemon

VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeParty::
	playfanfare MUS_LEVEL_UP
	message VerdanturfTown_PokemonCenter_1F_Text_ObtainedTheEevee
	waitmessage
	waitfanfare
	bufferspeciesname STR_VAR_1, SPECIES_EEVEE
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeDone
	call Common_EventScript_GetGiftMonPartySlot
	call Common_EventScript_NameReceivedPartyMon
	goto VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeDone
	end

VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveePC::
	playfanfare MUS_LEVEL_UP
	message VerdanturfTown_PokemonCenter_1F_Text_ObtainedTheEevee
	waitmessage
	waitfanfare
	bufferspeciesname STR_VAR_1, SPECIES_EEVEE
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeTransferred
	call Common_EventScript_NameReceivedBoxMon
	goto VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeTransferred
	end

VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeTransferred::
	call Common_EventScript_TransferredToPC
	goto VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeDone
	end

VerdanturfTown_PokemonCenter_1F_EventScript_BillEeveeDone::
	setflag FLAG_GOT_BILLS_EEVEE
	goto VerdanturfTown_PokemonCenter_1F_EventScript_BillLeave
	end

@ Either answer ends the scene: BILL is done with this PC and heads to DEVON.
VerdanturfTown_PokemonCenter_1F_EventScript_BillLeave::
	closemessage
	msgbox VerdanturfTown_PokemonCenter_1F_Text_BillOffToRustboro
	closemessage
	@ The player is standing on the first tile of BILL's walk, so they step to
	@ the side ((11,3) is free) and watch him go rather than block him.
	applymovement LOCALID_PLAYER, VerdanturfTown_PokemonCenter_1F_Movement_PlayerStepAside
	waitmovement 0
	applymovement LOCALID_VERDANTURF_POKECENTER_BILL, VerdanturfTown_PokemonCenter_1F_Movement_BillExit
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_VERDANTURF_POKECENTER_BILL
	setflag FLAG_HIDE_VERDANTURF_POKECENTER_BILL
	setflag FLAG_BILL_LEFT_VERDANTURF
	clearflag FLAG_HIDE_RUSTBORO_CITY_BILL
	release
	end

@ He has just said "Here, I know.", so he turns back to the storage PC for a
@ beat before turning to the player again and making the offer.
VerdanturfTown_PokemonCenter_1F_Movement_BillBackToThePC::
	face_up
	delay_16
	delay_16
	delay_16
	step_end

VerdanturfTown_PokemonCenter_1F_Movement_PlayerStepAside::
	walk_right
	face_left
	step_end

@ Three down then across at row 5: the LITTLE BOY stands at (10,6) and the
@ GENTLEMAN wanders row 5 only as far as x 5, so nothing can block the walk.
VerdanturfTown_PokemonCenter_1F_Movement_BillExit::
	walk_down
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	walk_down
	step_end

VerdanturfTown_PokemonCenter_1F_Text_BillAtThePC:
	.string "BILL: Sorry, I was just admiring\n"
	.string "the storage system here in HOENN.\p"
	.string "See, I came from VERMILION CITY\n"
	.string "in KANTO for a meeting at\l"
	.string "DEVON CORP, but apparently\l"
	.string "there's a cave-in.\p"
	.string "Oh! You've cleared the rubble?\n"
	.string "Thank you!\p"
	.string "Here, I know.$"

VerdanturfTown_PokemonCenter_1F_Text_BillWillYouTakeIt:
	.string "Would you take this EEVEE\n"
	.string "with you?\p"
	.string "I'm sure it would do much better\n"
	.string "with a real TRAINER.$"

VerdanturfTown_PokemonCenter_1F_Text_BillAccepted:
	.string "BILL: Perfect, take good care\n"
	.string "of it!$"

VerdanturfTown_PokemonCenter_1F_Text_BillDeclined:
	.string "BILL: Okay, maybe in the future\n"
	.string "then.$"

VerdanturfTown_PokemonCenter_1F_Text_BillOffToRustboro:
	.string "BILL: Well, I'm off to RUSTBORO\n"
	.string "now, thanks again!$"

VerdanturfTown_PokemonCenter_1F_Text_ObtainedTheEevee:
	.string "{PLAYER} received the EEVEE\n"
	.string "from BILL.$"
