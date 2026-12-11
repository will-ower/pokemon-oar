RusturfTunnel_Screamtail_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, RusturfTunnel_Screamtail_OnResume
	.byte 0

RusturfTunnel_Screamtail_OnResume:
	call_if_set FLAG_SYS_CTRL_OBJ_DELETE, RusturfTunnel_Screamtail_EventScript_TryRemoveScreamTail
	end

@ Called on map resume while FLAG_SYS_CTRL_OBJ_DELETE is set (player saved/quit during battle).
@ Check outcome and clean up if Scream Tail was caught.
RusturfTunnel_Screamtail_EventScript_TryRemoveScreamTail::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, Common_EventScript_NopReturn
	setflag FLAG_DEFEATED_SCREAM_TAIL
	removeobject LOCALID_RUSTURF_TUNNEL_SCREAMTAIL_SCREAM_TAIL
	return

@ Player interacts with Scream Tail.
RusturfTunnel_Screamtail_EventScript_ScreamTail::
	lockall
	msgbox RusturfTunnel_Screamtail_Text_ScreamTailScreams, MSGBOX_DEFAULT
	setwildbattle SPECIES_SCREAM_TAIL, 40
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	special BattleSetup_StartLegendaryBattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, RusturfTunnel_Screamtail_EventScript_ScreamTailDefeated
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, RusturfTunnel_Screamtail_EventScript_ScreamTailFled
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, RusturfTunnel_Screamtail_EventScript_ScreamTailFled
	@ Caught — FLAG_SYS_CTRL_OBJ_DELETE already removed the NPC; mark as gone.
	setflag FLAG_DEFEATED_SCREAM_TAIL
	releaseall
	end

@ Player defeated Scream Tail.
RusturfTunnel_Screamtail_EventScript_ScreamTailDefeated::
	setflag FLAG_DEFEATED_SCREAM_TAIL
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_RUSTURF_TUNNEL_SCREAMTAIL_SCREAM_TAIL
	fadescreenswapbuffers FADE_FROM_BLACK
	releaseall
	end

@ Player ran or teleported — Scream Tail stays so the player can try again.
RusturfTunnel_Screamtail_EventScript_ScreamTailFled::
	releaseall
	end

RusturfTunnel_Screamtail_Text_ScreamTailScreams:
	.string "A scream pierces the air!$"
