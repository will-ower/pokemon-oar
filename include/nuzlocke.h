#ifndef GUARD_NUZLOCKE_H
#define GUARD_NUZLOCKE_H

#include "global.h"

// ── Core state ────────────────────────────────────────────────────────────────

bool32 IsNuzlockeActive(void);
bool32 IsNuzlockeDisabled(void);

// Enable nuzlocke mode and set clause flags from the clause-selection menu result.
// clauseBits is a bitmask using the NUZLOCKE_CLAUSE_* defines below.
void NuzlockeEnable(u8 clauseBits);

// Permanently disable nuzlocke (whiteout path or mom's house).
// Clears the active and clause flags, sets the disabled flag, and leaves Battle
// Style SET and the level cap ON for the rest of the save.
void NuzlockeDisable(void);

// ── Clause bitmask flags ─────────────────────────────────────────────────────
// These match the bit positions used by the clause-selection menu task.
#define NUZLOCKE_CLAUSE_SPECIES     (1 << 0)  // Species/Duplicate Clause
#define NUZLOCKE_CLAUSE_SHINY       (1 << 1)  // Shiny Clause
#define NUZLOCKE_CLAUSE_GIFT        (1 << 2)  // Gift PKMN Clause (gifts bypass area slot)
#define NUZLOCKE_CLAUSE_NO_ITEMS    (1 << 3)  // No Items in Battle
#define NUZLOCKE_CLAUSE_STATIC      (1 << 4)  // Static PKMN Clause (legendaries/scripted bypass area slot)
#define NUZLOCKE_CLAUSE_DIVERGENT   (1 << 5)  // Divergent Clause (divergent wild mons bypass area slot)

// ── Clause helpers ────────────────────────────────────────────────────────────
bool32 NuzlockeClauseSpecies(void);
bool32 NuzlockeClauseShiny(void);
bool32 NuzlockeClauseGift(void);
bool32 NuzlockeClauseNoItems(void);
bool32 NuzlockeClauseStatic(void);
bool32 NuzlockeClauseDivergent(void);

// ── MAPSEC catch-area tracking ────────────────────────────────────────────────

// Returns TRUE if the player has already used their first-encounter slot for
// the current map section (MAPSEC_* value from gSaveBlock1Ptr->location).
bool32 NuzlockeAreaIsUsed(u8 mapSec);

// Mark a map section as used (call on successful catch).
void NuzlockeMarkAreaUsed(u8 mapSec);

// One catch the catch ledger's map can show for a cursor position.
struct NuzlockeAreaEncounter
{
    u16 species;  // enum Species
    u16 mapSec;   // section the mon was caught in, not necessarily the cursor's
    u8 level;
    u8 marker;    // enum NuzlockeCatchMarker: the clause that allowed the extra catch
    u32 personality;
};

#define NUZLOCKE_AREA_ENCOUNTER_MAX 6

// Every mon whose met location is one of mapSecs[], party first then the boxes
// in storage order.  The ledger passes the single section under the cursor, so a
// hosted off-map area only answers for the cell it is drawn on.  Returns the
// number written, capped at max.
u8 NuzlockeGetAreaEncounters(const u16 *mapSecs, u8 mapSecCount,
                             struct NuzlockeAreaEncounter *out, u8 max);

// TRUE when Shiny Clause covers this mon, or Static PKMN Clause covers this
// battle: the encounter must not consume the area slot.
bool32 NuzlockeMonBypassesArea(struct Pokemon *mon);

// Why a ball thrown at this battler would be refused.  AREA: the map section
// has no slot left and no clause spares it.  SPECIES: Species Clause is on and
// the species is already owned (party, boxes, Day Care).
enum NuzlockeCatchResult
{
    NUZLOCKE_CATCH_OK,
    NUZLOCKE_CATCH_BLOCK_AREA,
    NUZLOCKE_CATCH_BLOCK_SPECIES,
};

// The single implementation of the catch rules, used by the thrown-ball
// command, both last-used-ball previews, the first-turn slot banner, the
// post-catch marking and the healthbox marker.  Takes the battler being thrown
// at: gBattlerTarget is 0 (the player) at battle start.  OK when nuzlocke is
// off or this is the first battle, so callers need no IsNuzlockeActive() gate.
enum NuzlockeCatchResult NuzlockeCheckCatch(u32 battler);

// TRUE when the healthbox marker should be drawn for this battler: the rules
// are on and a ball would be allowed right now.
bool32 NuzlockeEncounterIsCatchable(u32 battler);

// Which healthbox marker an allowed encounter earns.  FREE_SLOT is the green
// "1" shown while the map section still has its slot; a clause value means that
// clause is what makes the catch legal (the slot is spent, or Species Clause
// would otherwise refuse a duplicate).  NONE when no marker should be drawn.
enum NuzlockeCatchMarker
{
    NUZLOCKE_MARKER_NONE,
    NUZLOCKE_MARKER_FREE_SLOT,
    NUZLOCKE_MARKER_SHINY,
    NUZLOCKE_MARKER_DIVERGENT,
    NUZLOCKE_MARKER_STATIC,
};

enum NuzlockeCatchMarker NuzlockeGetCatchMarker(u32 battler);

// Returns TRUE if a Pokémon of the given species' evolution family is in the
// player's party, the Day Care or any PC box.  A Wurmple is blocked by a Dustox,
// and a split evolution cannot open a second slot.  Dead mons count, so a
// fainted mon still blocks the recatch.  Used for Species Clause.
bool32 NuzlockePlayerHasSpecies(u16 species);

// Clear all caught-area bits (called on NuzlockeEnable to start fresh).
void NuzlockeClearCaughtAreas(void);

// ── Permadeath ────────────────────────────────────────────────────────────────

// Returns TRUE if the given BoxPokemon is flagged as dead.
bool32 NuzlockeMonIsDead(struct BoxPokemon *boxMon);

// Mark a Pokémon as permanently dead (stays where it is; cannot be healed or
// have Rare Candies used on it; shows semi-transparent in the PC).  This sets a
// per-mon bit and does NOT move the mon anywhere.
// Call after the fainting animation resolves, passing the party index.
void NuzlockeMarkMonDead(u8 partyIndex);

// Mark the current map's region as having used its nuzlocke encounter slot.
// Kept for event scripts that must force a slot; `givemon` handles gift slots
// on its own (see the Gift PKMN section below).
void NuzlockeMarkCurrentArea(void);

// ── Gift PKMN slot handling ───────────────────────────────────────────────────
// Driven by the engine, no script calls needed:
//   - Clause ON  : a gift bypasses the area slot entirely.
//   - Clause OFF : a gift takes the slot like a wild catch, so a gift in an area
//                  whose slot is already used is refused.
//
// TRUE when a scripted gift must be refused because the clause is OFF and the
// current area's slot is already taken.
bool32 NuzlockeGiftRefused(void);

// Claim the current area's slot for a gift once it has been handed over.
// No-op when the Gift PKMN clause is ON or nuzlocke is off.
void NuzlockeConsumeAreaForGift(void);

// Clear the current map's nuzlocke encounter slot (marks area as free again).
// Call via `special NuzlockeClearCurrentArea` after scripted events that must
// not consume the encounter slot (e.g. Route 103 rival fight end).
void NuzlockeClearCurrentArea(void);

// Build a human-readable list of active nuzlocke clauses into gStringVar4.
// Call via `special NuzlockeGetRulesText` then `msgbox gStringVar4, MSGBOX_DEFAULT`.
void NuzlockeGetRulesText(void);

// Panel display of the same list: fills names[] with the short labels of the
// active clauses and returns how many there are.  Inactive clauses are left
// out, so the base's rules plaque shows only what is in effect.
#define NUZLOCKE_CLAUSE_MAX 6
u8 NuzlockeGetActiveClauseNames(const u8 **names);

// ── Secret base memorial panel ────────────────────────────────────────────────
// The stone now draws its own framed window with party icons, so it needs the
// entries themselves rather than the paged message built below.
#define NUZLOCKE_MEMORIAL_MAX 32

struct NuzlockeMemorialEntry
{
    u32 personality;
    u16 species;
    u8 level;
    u8 nickname[12];  // POKEMON_NAME_LENGTH + 1, plus alignment
};

// Party first, then the boxes in storage order, capped at max.  Returns how
// many entries were written.
u16 NuzlockeGetMemorialEntries(struct NuzlockeMemorialEntry *entries, u16 max);

// ── Secret base displays ──────────────────────────────────────────────────────
// Both build their message in gStringVar4 for the same `msgbox gStringVar4`
// pattern as the rules text, so the display objects in the base carry no text.

// Names and levels of the mons permadeath has taken, in party-then-box order.
void NuzlockeGetMemorialText(void);

// Count of claimed encounter areas and the map sections they cover.
void NuzlockeGetLedgerText(void);

// Dead mons are marked in place, never moved here.  The box exists so saves made
// by older builds still resolve their box name and wallpaper.

// ── New-game pending state ────────────────────────────────────────────────────
// Stashed by Task_AdventureFinish; consumed by CB2_NewGame after
// NewGameInitData() clears SaveBlock1 flags.  Do not read/write outside of those
// two sites.
extern u8    gPendingNuzlockeClauseBits;
extern bool8 gPendingNuzlockeEnabled;
extern bool8 gPendingGymRosters;
extern bool8 gPendingDivergentWild;
extern bool8 gPendingTeraEnabled;
extern bool8 gPendingInfiniteTMs;
extern bool8 gPendingMinimalStory;
extern u8    gPendingWildRandomizerMode;
extern bool8 gPendingWildRandomizerArea;
extern bool8 gPendingStarterRandomizer;
extern bool8 gPendingStaticGiftRandomizer;
extern bool8 gPendingLegendaryRandomizer;

// ── Game-wide adventure switches ──────────────────────────────────────────────
// All five are chosen on page 1 of the new-game adventure menu and stored in
// ordinary save flags so scripts and the item code can read them cheaply.

// TRUE when the player asked for the overhauled gym leader parties.
bool32 AreUpdatedGymRostersActive(void);

// TRUE when Terastallization is enabled for this save.  The player may
// Terastallize once per battle (the Tera Orb is recharged between battles),
// trainers on the tera class list may too, and this gates the wild tera-type
// roll in wild_encounter.c.
bool32 IsTeraEnabled(void);

// TRUE when TMs stay in the Bag after teaching their move.  This is the default
// (and what saves made before the switch existed expect); FLAG_FINITE_TMS is the
// opt-out recorded by the new-game adventure menu.
bool32 IsInfiniteTMsEnabled(void);

// ── Wild Pokémon randomizer ───────────────────────────────────────────────────
enum WildRandomizerMode
{
    WILD_RANDOMIZER_OFF,
    WILD_RANDOMIZER_SCALED,
    WILD_RANDOMIZER_WILD,
};

// Current mode chosen on the RANDOMIZER page.  Pre-existing saves have all the
// flags clear, so they read as OFF and keep their original encounters.
enum WildRandomizerMode GetWildRandomizerMode(void);

// TRUE when the randomizer is on and each area's encounter table gets its own
// mapping instead of one global species mapping.
bool32 IsWildRandomizerAreaMode(void);

// TRUE when the randomizer is on and the named extra category is switched on.
bool32 IsStarterRandomizationEnabled(void);
bool32 IsStaticGiftRandomizationEnabled(void);
bool32 AreLegendaryPokemonIncludedInRandomizer(void);

// ── New-game menu entry point ─────────────────────────────────────────────────
// Called from main_menu.c after the player confirms their name.  Prints Birch's
// "What kind of adventure are you having?" and opens the three-page settings menu.
void Task_NuzlockePrompt_Start(u8 taskId);

#endif // GUARD_NUZLOCKE_H
