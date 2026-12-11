Route114_FarmHouse_MapScripts::
	.byte 0

@ ============================================================
@ IV Pastry Lady - Route 114 Farm House
@
@ She takes 10 berries of a matching flavor and bakes one
@ pastry in exchange.  Using the pastry from the bag raises
@ a chosen Pokémon's IV in the corresponding stat by 5 (max 31).
@
@ Gated behind FLAG_RECEIVED_HM_FLY: the rival hands over HM02 on Route 119 and
@ tells you this shop has opened, so that flag is what opens her.
@
@ Flavor / stat mapping:
@   Red     → HP      (Pomeg / Kelpsy / Qualot / Hondew / Grepa / Tamato)
@   Orange  → Attack  (Spicy berries)
@   Purple  → Defense (Sour  berries)
@   Blue    → Sp. Atk (Dry   berries)
@   Green   → Sp. Def (Bitter berries)
@   Yellow  → Speed   (Sweet berries)
@
@ FindBerryForPastry special:
@   In:  VAR_0x8005 = stat index (STAT_HP/ATK/DEF/SPEED/SPATK/SPDEF)
@   Out: VAR_0x8006 = item ID of first qualifying berry (count >= 10),
@                     or ITEM_NONE if none found
@ ============================================================

Route114_FarmHouse_EventScript_PastryLady::
	lock
	faceplayer
	goto_if_unset FLAG_RECEIVED_HM_FLY, Route114_FarmHouse_EventScript_NotOpenYet
	@ First visit: full welcome speech; return visits: short greeting
	goto_if_set FLAG_MET_PASTRY_LADY, Route114_FarmHouse_EventScript_ReturnVisit
	setflag FLAG_MET_PASTRY_LADY
	msgbox Route114_FarmHouse_Text_Welcome, MSGBOX_DEFAULT
	goto Route114_FarmHouse_EventScript_ChooseFlavor
	end

Route114_FarmHouse_EventScript_ReturnVisit::
	msgbox Route114_FarmHouse_Text_WelcomeBack, MSGBOX_DEFAULT
	goto Route114_FarmHouse_EventScript_ChooseFlavor
	end

Route114_FarmHouse_EventScript_ChooseFlavor::
	multichoice 0, 0, MULTI_PASTRY_FLAVOR, FALSE
	@ VAR_RESULT:  0=HP  1=ATK  2=DEF  3=SpAtk  4=SpDef  5=Speed  6=Cancel
	goto_if_eq VAR_RESULT, 6, Route114_FarmHouse_EventScript_CancelMenu
	goto_if_eq VAR_RESULT, 255, Route114_FarmHouse_EventScript_CancelMenu
	copyvar VAR_0x8005, VAR_RESULT
	@ Remap multichoice index -> STAT constant
	@ multichoice order: HP=0,ATK=1,DEF=2,SpAtk=3,SpDef=4,Speed=5
	@ STAT order:        HP=0,ATK=1,DEF=2,SPEED=3,SPATK=4,SPDEF=5
	goto_if_eq VAR_RESULT, 0, Route114_FarmHouse_EventScript_CheckHP
	goto_if_eq VAR_RESULT, 1, Route114_FarmHouse_EventScript_CheckATK
	goto_if_eq VAR_RESULT, 2, Route114_FarmHouse_EventScript_CheckDEF
	goto_if_eq VAR_RESULT, 3, Route114_FarmHouse_EventScript_CheckSPATK
	goto_if_eq VAR_RESULT, 4, Route114_FarmHouse_EventScript_CheckSPDEF
	goto_if_eq VAR_RESULT, 5, Route114_FarmHouse_EventScript_CheckSPEED
	release
	end

Route114_FarmHouse_EventScript_NotOpenYet::
	msgbox Route114_FarmHouse_Text_NotOpenYet, MSGBOX_DEFAULT
	release
	end

Route114_FarmHouse_EventScript_CancelMenu::
	msgbox Route114_FarmHouse_Text_ComeAgain, MSGBOX_DEFAULT
	release
	end

@ ── Per-stat entry points (set VAR_0x8005 = STAT constant, fall through) ─────

Route114_FarmHouse_EventScript_CheckHP::
	setvar VAR_0x8005, 0   @ STAT_HP
	goto Route114_FarmHouse_EventScript_FindBerry
	end

Route114_FarmHouse_EventScript_CheckATK::
	setvar VAR_0x8005, 1   @ STAT_ATK
	goto Route114_FarmHouse_EventScript_FindBerry
	end

Route114_FarmHouse_EventScript_CheckDEF::
	setvar VAR_0x8005, 2   @ STAT_DEF
	goto Route114_FarmHouse_EventScript_FindBerry
	end

Route114_FarmHouse_EventScript_CheckSPEED::
	setvar VAR_0x8005, 3   @ STAT_SPEED
	goto Route114_FarmHouse_EventScript_FindBerry
	end

Route114_FarmHouse_EventScript_CheckSPATK::
	setvar VAR_0x8005, 4   @ STAT_SPATK
	goto Route114_FarmHouse_EventScript_FindBerry
	end

Route114_FarmHouse_EventScript_CheckSPDEF::
	setvar VAR_0x8005, 5   @ STAT_SPDEF
	goto Route114_FarmHouse_EventScript_FindBerry
	end

@ ── FindBerryForPastry and branch ────────────────────────────────────────────

Route114_FarmHouse_EventScript_FindBerry::
	specialvar VAR_RESULT, FindBerryForPastry
	@ FindBerryForPastry sets VAR_0x8006 = item ID of berry found (or ITEM_NONE=0)
	goto_if_eq VAR_0x8006, 0, Route114_FarmHouse_EventScript_NotEnoughBerries
	@ We have 10 of a qualifying berry - confirm and bake
	goto Route114_FarmHouse_EventScript_Bake
	end

Route114_FarmHouse_EventScript_NotEnoughBerries::
	@ Branch per stat to give specific "what to bring" hint
	goto_if_eq VAR_0x8005, 0, Route114_FarmHouse_EventScript_NeedHP_Berries
	goto_if_eq VAR_0x8005, 1, Route114_FarmHouse_EventScript_NeedATK_Berries
	goto_if_eq VAR_0x8005, 2, Route114_FarmHouse_EventScript_NeedDEF_Berries
	goto_if_eq VAR_0x8005, 3, Route114_FarmHouse_EventScript_NeedSPEED_Berries
	goto_if_eq VAR_0x8005, 4, Route114_FarmHouse_EventScript_NeedSPATK_Berries
	goto_if_eq VAR_0x8005, 5, Route114_FarmHouse_EventScript_NeedSPDEF_Berries
	release
	end

Route114_FarmHouse_EventScript_NeedHP_Berries::
	msgbox Route114_FarmHouse_Text_NeedHP_Berries, MSGBOX_DEFAULT
	release
	end

Route114_FarmHouse_EventScript_NeedATK_Berries::
	msgbox Route114_FarmHouse_Text_NeedSpicy_Berries, MSGBOX_DEFAULT
	release
	end

Route114_FarmHouse_EventScript_NeedDEF_Berries::
	msgbox Route114_FarmHouse_Text_NeedSour_Berries, MSGBOX_DEFAULT
	release
	end

Route114_FarmHouse_EventScript_NeedSPEED_Berries::
	msgbox Route114_FarmHouse_Text_NeedSweet_Berries, MSGBOX_DEFAULT
	release
	end

Route114_FarmHouse_EventScript_NeedSPATK_Berries::
	msgbox Route114_FarmHouse_Text_NeedDry_Berries, MSGBOX_DEFAULT
	release
	end

Route114_FarmHouse_EventScript_NeedSPDEF_Berries::
	msgbox Route114_FarmHouse_Text_NeedBitter_Berries, MSGBOX_DEFAULT
	release
	end

@ ── Bake: take 10 berries (VAR_0x8006), give pastry ─────────────────────────

Route114_FarmHouse_EventScript_Bake::
	@ VAR_0x8006 = berry item ID,  VAR_0x8005 = stat index
	@ Pastry is given first; berries are removed only after giveitem succeeds (bag-full guard per branch)
	@ Decide which pastry to give based on stat
	goto_if_eq VAR_0x8005, 0, Route114_FarmHouse_EventScript_GiveHP_Pastry
	goto_if_eq VAR_0x8005, 1, Route114_FarmHouse_EventScript_GiveATK_Pastry
	goto_if_eq VAR_0x8005, 2, Route114_FarmHouse_EventScript_GiveDEF_Pastry
	goto_if_eq VAR_0x8005, 3, Route114_FarmHouse_EventScript_GiveSPEED_Pastry
	goto_if_eq VAR_0x8005, 4, Route114_FarmHouse_EventScript_GiveSPATK_Pastry
	goto_if_eq VAR_0x8005, 5, Route114_FarmHouse_EventScript_GiveSPDEF_Pastry
	release
	end

Route114_FarmHouse_EventScript_GiveHP_Pastry::
	msgbox Route114_FarmHouse_Text_BakingHP, MSGBOX_DEFAULT
	giveitem ITEM_HP_PASTRY
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	removeitem VAR_0x8006, 10
	goto Route114_FarmHouse_EventScript_FinishGift
	end

Route114_FarmHouse_EventScript_GiveATK_Pastry::
	msgbox Route114_FarmHouse_Text_BakingATK, MSGBOX_DEFAULT
	giveitem ITEM_ATK_PASTRY
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	removeitem VAR_0x8006, 10
	goto Route114_FarmHouse_EventScript_FinishGift
	end

Route114_FarmHouse_EventScript_GiveDEF_Pastry::
	msgbox Route114_FarmHouse_Text_BakingDEF, MSGBOX_DEFAULT
	giveitem ITEM_DEF_PASTRY
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	removeitem VAR_0x8006, 10
	goto Route114_FarmHouse_EventScript_FinishGift
	end

Route114_FarmHouse_EventScript_GiveSPATK_Pastry::
	msgbox Route114_FarmHouse_Text_BakingSPATK, MSGBOX_DEFAULT
	giveitem ITEM_SPATK_PASTRY
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	removeitem VAR_0x8006, 10
	goto Route114_FarmHouse_EventScript_FinishGift
	end

Route114_FarmHouse_EventScript_GiveSPDEF_Pastry::
	msgbox Route114_FarmHouse_Text_BakingSPDEF, MSGBOX_DEFAULT
	giveitem ITEM_SPDEF_PASTRY
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	removeitem VAR_0x8006, 10
	goto Route114_FarmHouse_EventScript_FinishGift
	end

Route114_FarmHouse_EventScript_GiveSPEED_Pastry::
	msgbox Route114_FarmHouse_Text_BakingSPEED, MSGBOX_DEFAULT
	giveitem ITEM_SPEED_PASTRY
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	removeitem VAR_0x8006, 10
	goto Route114_FarmHouse_EventScript_FinishGift
	end

Route114_FarmHouse_EventScript_FinishGift::
	msgbox Route114_FarmHouse_Text_EnjoyPastry, MSGBOX_DEFAULT
	release
	end

@ ── Dialogue ─────────────────────────────────────────────────────────────────

Route114_FarmHouse_Text_NotOpenYet:
	.string "Oh, hello dear. I'm afraid my\n"
	.string "recipes aren't quite ready yet.\p"
	.string "Come back once you're more\n"
	.string "experienced in your travels.$"

Route114_FarmHouse_Text_Welcome:
	.string "Well, look at you! A real TRAINER!\p"
	.string "I bake special pastries from\n"
	.string "berries. Each one can sharpen a\l"
	.string "POKéMON's natural potential.\p"
	.string "Bring me ten berries of the right\n"
	.string "kind and I'll whip something up!\p"
	.string "Which pastry would you like?$"

Route114_FarmHouse_Text_WelcomeBack:
	.string "Welcome back, dear!\n"
	.string "Shall I bake you another pastry?$"

Route114_FarmHouse_Text_ComeAgain:
	.string "Come back whenever you like!\n"
	.string "My oven is always on.$"

Route114_FarmHouse_Text_NeedHP_Berries:
	.string "For the red HP pastry I need\n"
	.string "ten of the red berries-\p"
	.string "POMEG, KELPSY, QUALOT, HONDEW,\n"
	.string "GREPA or TAMATO will do.\p"
	.string "Bring me ten of any one of those\n"
	.string "and I'll get the oven going!$"

Route114_FarmHouse_Text_NeedSpicy_Berries:
	.string "For the orange Attack pastry I need\n"
	.string "ten SPICY berries.\p"
	.string "Those are the hot ones-\n"
	.string "CHERI, FIGY, TAMATO and the like.\p"
	.string "Bring me ten and I'll\n"
	.string "get started right away!$"

Route114_FarmHouse_Text_NeedSour_Berries:
	.string "For the purple Defense pastry I\n"
	.string "need ten SOUR berries.\p"
	.string "WIKI, AGUAV, IAPAPA… those tart\n"
	.string "ones with a real pucker to them.\p"
	.string "Bring me ten and I'll\n"
	.string "get started right away!$"

Route114_FarmHouse_Text_NeedSweet_Berries:
	.string "For the yellow Speed pastry I need\n"
	.string "ten SWEET berries.\p"
	.string "PECHA, MAGO, QUALOT… the ones\n"
	.string "that taste like candy.\p"
	.string "Bring me ten and I'll\n"
	.string "get started right away!$"

Route114_FarmHouse_Text_NeedDry_Berries:
	.string "For the blue Sp. Atk pastry I need\n"
	.string "ten DRY berries.\p"
	.string "CHESTO, WIKI, CORNN… those cool,\n"
	.string "crisp ones with little sweetness.\p"
	.string "Bring me ten and I'll\n"
	.string "get started right away!$"

Route114_FarmHouse_Text_NeedBitter_Berries:
	.string "For the green Sp. Def pastry I\n"
	.string "need ten BITTER berries.\p"
	.string "RAWST, NANAB, NOMEL… the ones\n"
	.string "with that lasting bitter finish.\p"
	.string "Bring me ten and I'll\n"
	.string "get started right away!$"

Route114_FarmHouse_Text_BakingHP:
	.string "Oh, those red berries!\n"
	.string "Perfect for constitution.\p"
	.string "One moment while I mix the batter…\p"
	.string "Here you are - a RED PASTRY!\n"
	.string "Feed it to a POKéMON you trust.$"

Route114_FarmHouse_Text_BakingATK:
	.string "Spicy berries - good choice!\n"
	.string "These bring out real fighting spirit.\p"
	.string "One moment while I mix the batter…\p"
	.string "Here you are - an ORANGE PASTRY!\n"
	.string "Feed it to a POKéMON you trust.$"

Route114_FarmHouse_Text_BakingDEF:
	.string "Sour berries! The old reliable.\n"
	.string "Nothing hardens a frame like these.\p"
	.string "One moment while I mix the batter…\p"
	.string "Here you are - a PURPLE PASTRY!\n"
	.string "Feed it to a POKéMON you trust.$"

Route114_FarmHouse_Text_BakingSPATK:
	.string "Dry berries - a refined palette!\n"
	.string "Wonderful for mental clarity.\p"
	.string "One moment while I mix the batter…\p"
	.string "Here you are - a BLUE PASTRY!\n"
	.string "Feed it to a POKéMON you trust.$"

Route114_FarmHouse_Text_BakingSPDEF:
	.string "Bitter berries! An acquired taste,\n"
	.string "but the best for inner resilience.\p"
	.string "One moment while I mix the batter…\p"
	.string "Here you are - a GREEN PASTRY!\n"
	.string "Feed it to a POKéMON you trust.$"

Route114_FarmHouse_Text_BakingSPEED:
	.string "Sweet berries - light and lively!\n"
	.string "Just the thing for quick feet.\p"
	.string "One moment while I mix the batter…\p"
	.string "Here you are - a YELLOW PASTRY!\n"
	.string "Feed it to a POKéMON you trust.$"

Route114_FarmHouse_Text_EnjoyPastry:
	.string "Come back whenever you have more\n"
	.string "berries. I'm always here!\p"
	.string "There's no rush, dear - a POKéMON's\n"
	.string "potential unfolds at its own pace.$"
