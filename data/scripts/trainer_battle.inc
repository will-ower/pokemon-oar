@ As of 04.06.26 event Script are superseded by Event Snippets (see below).
@ Kept for backwards compatability.

EventScript_StartTrainerApproach::
	selectapproachingtrainer
	lockfortrainer
EventScript_TrainerApproach::
	special PlayTrainerEncounterMusic
	special DoTrainerApproach
	goto EventScript_ShowTrainerIntroMsg

EventScript_TryDoNormalTrainerBattle::
	lock
	faceplayer
	setflag FLAG_SAFE_FOLLOWER_MOVEMENT
	applymovement VAR_LAST_TALKED, Movement_RevealTrainer
	waitmovement 0
	clearflag FLAG_SAFE_FOLLOWER_MOVEMENT
	specialvar VAR_RESULT, GetTrainerFlag
	goto_if_ne VAR_RESULT, FALSE, EventScript_NoNormalTrainerBattle
	special PlayTrainerEncounterMusic
	special SetTrainerFacingDirection
	goto EventScript_ShowTrainerIntroMsg

EventScript_NoNormalTrainerBattle::
	gotopostbattlescript

EventScript_TryDoDoubleTrainerBattle::
	lock
	faceplayer
	call EventScript_RevealTrainer
	specialvar VAR_RESULT, GetTrainerFlag
	goto_if_ne VAR_RESULT, FALSE, EventScript_NoDoubleTrainerBattle
	special HasEnoughMonsForDoubleBattle
	goto_if_ne VAR_RESULT, PLAYER_HAS_TWO_USABLE_MONS, EventScript_NotEnoughMonsForDoubleBattle
	special PlayTrainerEncounterMusic
	special SetTrainerFacingDirection
	goto EventScript_ShowTrainerIntroMsg

EventScript_NotEnoughMonsForDoubleBattle::
	special ShowTrainerCantBattleSpeech
	waitmessage
	waitbuttonpress
	release
	end

EventScript_NoDoubleTrainerBattle::
	gotopostbattlescript

EventScript_DoNoIntroTrainerBattle::
	setflag FLAG_SAFE_FOLLOWER_MOVEMENT
	applymovement VAR_LAST_TALKED, Movement_RevealTrainer
	waitmovement 0
	clearflag FLAG_SAFE_FOLLOWER_MOVEMENT
	special PlayTrainerEncounterMusic
	dotrainerbattle
	gotopostbattlescript

EventScript_TryDoRematchBattle::
	call EventScript_RevealTrainer
	specialvar VAR_RESULT, IsTrainerReadyForRematch
	goto_if_eq VAR_RESULT, FALSE, EventScript_NoRematchTrainerBattle
	special PlayTrainerEncounterMusic
	special SetTrainerFacingDirection
	special ShowTrainerIntroSpeech
	waitmessage
	waitbuttonpress
	special BattleSetup_StartRematchBattle
	releaseall
	end

EventScript_NoRematchTrainerBattle::
	gotopostbattlescript

EventScript_TryDoDoubleRematchBattle::
	specialvar VAR_RESULT, IsTrainerReadyForRematch
	goto_if_eq VAR_RESULT, FALSE, EventScript_NoDoubleRematchTrainerBattle
	special HasEnoughMonsForDoubleBattle
	goto_if_ne VAR_RESULT, PLAYER_HAS_TWO_USABLE_MONS, EventScript_NotEnoughMonsForDoubleRematchBattle
	special PlayTrainerEncounterMusic
	special SetTrainerFacingDirection
	special ShowTrainerIntroSpeech
	waitmessage
	waitbuttonpress
	special BattleSetup_StartRematchBattle
	releaseall
	end

EventScript_NoDoubleRematchTrainerBattle::
	gotopostbattlescript

EventScript_NotEnoughMonsForDoubleRematchBattle::
	special ShowTrainerCantBattleSpeech
	waitmessage
	waitbuttonpress
	release
	end

EventScript_RevealTrainer::
	setflag FLAG_SAFE_FOLLOWER_MOVEMENT
	applymovement VAR_LAST_TALKED, Movement_RevealTrainer
	waitmovement 0
	clearflag FLAG_SAFE_FOLLOWER_MOVEMENT
	return

Movement_RevealTrainer:
	reveal_trainer
	step_end

Std_MsgboxAutoclose::
	message NULL
	waitmessage
	waitbuttonpress
	release
	return

EventScript_ShowTrainerIntroMsg::
	special ShowTrainerIntroSpeech
	waitmessage
	waitbuttonpress
	special TryPrepareSecondApproachingTrainer
	goto_if_eq VAR_RESULT, TRUE, EventScript_TrainerApproach
	goto EventScript_DoTrainerBattle

EventScript_DoTrainerBattle::
	dotrainerbattle
EventScript_EndTrainerBattle::
	gotobeatenscript
	releaseall
	end

@ Event Snippets for dynamic trainer battle scripting
EventSnippet_Lock::
	lock
	setflag FLAG_SAFE_FOLLOWER_MOVEMENT
	return

EventSnippet_FacePlayer::
	faceplayer
	return

EventSnippet_StartTrainerApproach::
	selectapproachingtrainer
	lockfortrainer
	return

EventSnippet_TrainerApproach::
	special DoTrainerApproach
	return

EventSnippet_RevealTrainer::
	applymovement VAR_LAST_TALKED, Movement_RevealTrainer
	waitmovement 0
	clearflag FLAG_SAFE_FOLLOWER_MOVEMENT
	return

EventSnippet_PlayTrainerEncounterMusic::
	special PlayTrainerEncounterMusic
	return

EventSnippet_SetTrainerFacingDirection::
	special SetTrainerFacingDirection
	return

EventSnippet_ShowTrainerIntroMsg::
	special ShowTrainerIntroSpeech
	waitmessage
	waitbuttonpress
	return 

EventSnippet_PrepareSecondTrainerApproach::
	special PrepareSecondApproachingTrainer
	return

EventSnippet_GotoPostBattleScript::
	gotopostbattlescript
	return

EventSnippet_DoTrainerBattle::
	dotrainerbattle
	return

EventSnippet_DoRematchTrainerBattle::
	special BattleSetup_StartRematchBattle
	return

EventSnippet_EndTrainerBattle::
	gotobeatenscript
	releaseall
	end

EventSnippet_NotEnoughMonsForDoubleBattle::
	special ShowTrainerCantBattleSpeech
	waitmessage
	waitbuttonpress
	release
	end

@ TRUE in VAR_RESULT once every visiting GYM LEADER has been beaten. The
@ post-LEAGUE superbosses and the hard GYM rematches both wait on this, so the
@ visitors stay the bridge into the LEAGUE instead of optional side content.
Common_EventScript_AreAllVisitingLeadersBeaten::
	setvar VAR_RESULT, TRUE
	checktrainerflag TRAINER_BUGSY_OVERWORLD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllVisitingLeadersBeaten_No
	checktrainerflag TRAINER_WHITNEY_OVERWORLD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllVisitingLeadersBeaten_No
	checktrainerflag TRAINER_ERIKA_OVERWORLD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllVisitingLeadersBeaten_No
	checktrainerflag TRAINER_JANINE_OVERWORLD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllVisitingLeadersBeaten_No
	checktrainerflag TRAINER_JASMINE_OVERWORLD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllVisitingLeadersBeaten_No
	checktrainerflag TRAINER_GIOVANNI_OVERWORLD
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllVisitingLeadersBeaten_No
	return

Common_EventScript_AreAllVisitingLeadersBeaten_No::
	setvar VAR_RESULT, FALSE
	return

@ TRUE in VAR_RESULT once all eight tier-5 gym rosters have been beaten. The
@ LEAGUE uses it to decide whether the ELITE FOUR and CHAMPION field their hard
@ rematch teams.
Common_EventScript_AreAllHardGymsCleared::
	setvar VAR_RESULT, TRUE
	checktrainerflag TRAINER_ROXANNE_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	checktrainerflag TRAINER_BRAWLY_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	checktrainerflag TRAINER_WATTSON_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	checktrainerflag TRAINER_FLANNERY_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	checktrainerflag TRAINER_NORMAN_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	checktrainerflag TRAINER_WINONA_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	checktrainerflag TRAINER_TATE_AND_LIZA_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	@ JUAN's eighth GYM is the double battle with WALLACE, which sets this flag.
	checktrainerflag TRAINER_JUAN_5
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_AreAllHardGymsCleared_No
	return

Common_EventScript_AreAllHardGymsCleared_No::
	setvar VAR_RESULT, FALSE
	return

@ The LEAGUE CHAMPION object in the CHAMPIONS ROOM and the HALL OF FAME reads its
@ sprite from a graphics variable, so the same object is WALLACE for the normal
@ LEAGUE and STEVEN for the hard one. Called from both maps' OnTransition, which
@ runs before the objects are created.
Common_EventScript_SetupChampionGfxId::
	call Common_EventScript_AreAllHardGymsCleared
	goto_if_eq VAR_RESULT, TRUE, Common_EventScript_SetupChampionGfxId_Steven
	setvar VAR_OBJ_GFX_ID_D, OBJ_EVENT_GFX_WALLACE
	return

Common_EventScript_SetupChampionGfxId_Steven::
	setvar VAR_OBJ_GFX_ID_D, OBJ_EVENT_GFX_STEVEN
	return
