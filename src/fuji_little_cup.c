// fuji_little_cup.c
// Mr. Fuji's Little Cup event on Mirage Island (Route 130).
//
// Player brings a team of 3 level-5 unevolved Pokémon built from a shared pool,
// battles Mr. Fuji's mirrored team, and earns Strange Shells (currency) on a win.
// Terastallization is banned in Little Cup battles whatever the adventure-menu
// switch says. The pool still stamps its curated Tera types onto the mons, so
// nothing changes if the ban is ever lifted.
// The Wobbuffet shopkeeper takes them at 3-20 a ware: Strange Candy (3), Strange
// Ball (20), Rare Candy (5), Ability Capsule (8), Strange Egg (10), Ability Patch
// (10) and PP Max (20).

#include "global.h"
#include "constants/battle.h"
#include "constants/egg_ids.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/opponents.h"
#include "constants/region_map_sections.h"
#include "constants/species.h"
#include "constants/vars.h"
#include "daycare.h"
#include "event_data.h"
#include "item.h"
#include "load_save.h"
#include "item_icon.h"
#include "menu.h"
#include "move.h"
#include "nuzlocke.h"
#include "palette.h"
#include "pokemon.h"
#include "random.h"
#include "script_pokemon_util.h"
#include "sprite.h"
#include "string_util.h"
#include "text.h"
#include "window.h"

// ---------------------------------------------------------------------------
// LC pool — unevolved, Gen 1-3, level-5 viable.
// 30 entries: player and Fuji each draw 3 without replacement from the same
// shuffled list, so neither party is a strict copy of the other.
// ---------------------------------------------------------------------------

#define LC_PARTY_SIZE 3
#define LC_POOL_SIZE  30

// Roles only steer the nature draw: a wall should not come out Adamant and a
// special sweeper should not come out Jolly.
enum LCRole
{
    LC_ROLE_PHYSICAL, // +Atk natures
    LC_ROLE_SPECIAL,  // +SpA natures
    LC_ROLE_WALL,     // +Def or +SpD natures
    LC_ROLE_SPEED,    // +Speed natures
};

struct LCPoolEntry
{
    enum Species species;
    enum Item    heldItem;
    enum Move    move1;
    enum Move    move2;
    enum Move    move3;
    enum Move    move4;
    u8           abilityNum; // 0=ability1, 1=ability2, 2=hidden; 0 is the default
    enum Type    teraType;   // curated; CreateBoxMon otherwise stamps an own type from the personality
    enum LCRole  role;       // which nature pool this set draws from
};

static const struct LCPoolEntry sLCPool[LC_POOL_SIZE] = {
    // -----------------------------------------------------------------------
    // S-tier / top threats (ADV LC staples per Smogon)
    // -----------------------------------------------------------------------

    // Porygon: best mon in ADV LC. Trace + Oran Berry. Return for Normal
    // STAB, Thunderbolt + Ice Beam for BoltBeam coverage, Thunder Wave to
    // cripple faster mons.
    // (Oran Berry heals a flat 10 HP; Sitrus heals 25% max HP — at most 8 HP at level 5.)
    { SPECIES_PORYGON,    ITEM_ORAN_BERRY,
      MOVE_RETURN, MOVE_THUNDERBOLT, MOVE_ICE_BEAM, MOVE_THUNDER_WAVE,
      .teraType = TYPE_GHOST, .role = LC_ROLE_SPECIAL },

    // Elekid: fast mixed attacker. Petaya Berry. Thunderbolt STAB,
    // Ice Punch for Grass/Flying coverage, Thunder Punch filler,
    // Substitute to fish the Petaya boost safely.
    { SPECIES_ELEKID,     ITEM_PETAYA_BERRY,
      MOVE_THUNDERBOLT, MOVE_ICE_PUNCH, MOVE_THUNDER_PUNCH, MOVE_SUBSTITUTE,
      .teraType = TYPE_ELECTRIC, .role = LC_ROLE_SPEED },

    // Gastly: Glass-cannon Ghost. Salac Berry + Endure for pinch sweep.
    // Explosion as the nuclear option, Thunderbolt + Shadow Ball coverage,
    // Hypnosis to open lanes.
    { SPECIES_GASTLY,     ITEM_SALAC_BERRY,
      MOVE_EXPLOSION, MOVE_THUNDERBOLT, MOVE_SHADOW_BALL, MOVE_HYPNOSIS,
      .teraType = TYPE_GHOST, .role = LC_ROLE_SPEED },

    // Diglett: Sand Veil + high Speed. Liechi Berry. Earthquake STAB,
    // Rock Slide for Flying coverage, Thief to strip items,
    // Substitute to fish the Liechi boost.
    // abilityNum=0 forces Sand Veil (slot 0) instead of Arena Trap (slot 1).
    { SPECIES_DIGLETT,    ITEM_LIECHI_BERRY,
      MOVE_EARTHQUAKE, MOVE_ROCK_SLIDE, MOVE_THIEF, MOVE_SUBSTITUTE,
      .abilityNum = 0, .teraType = TYPE_GROUND, .role = LC_ROLE_PHYSICAL },

    // Abra: 105 base SpAtk at level 5. Oran Berry. Psychic STAB,
    // Thunderbolt + Fire Punch for coverage, Encore to lock setup moves.
    { SPECIES_ABRA,       ITEM_ORAN_BERRY,
      MOVE_PSYCHIC, MOVE_THUNDERBOLT, MOVE_FIRE_PUNCH, MOVE_ENCORE,
      .teraType = TYPE_PSYCHIC, .role = LC_ROLE_SPECIAL },

    // Machop: Fighting wallbreaker. Choice Band. Cross Chop high-crit STAB,
    // Dynamic Punch for confusion, Rock Slide for Flying coverage,
    // Earthquake for Poison/Steel coverage.
    { SPECIES_MACHOP,     ITEM_CHOICE_BAND,
      MOVE_CROSS_CHOP, MOVE_DYNAMIC_PUNCH, MOVE_ROCK_SLIDE, MOVE_EARTHQUAKE,
      .teraType = TYPE_FIGHTING, .role = LC_ROLE_PHYSICAL },

    // Houndour: Dark/Fire sweeper. Oran Berry. Fire Blast STAB,
    // Crunch for Dark STAB, Hidden Power for coverage, Will-O-Wisp to
    // burn physical attackers.
    { SPECIES_HOUNDOUR,   ITEM_ORAN_BERRY,
      MOVE_FIRE_BLAST, MOVE_CRUNCH, MOVE_HIDDEN_POWER, MOVE_WILL_O_WISP,
      .teraType = TYPE_FIRE, .role = LC_ROLE_SPECIAL },

    // Larvitar: Rock/Ground powerhouse. Liechi Berry. Rock Slide STAB,
    // Earthquake for Ground STAB, Crunch for coverage, Endure to set
    // up the Liechi pinch boost.
    { SPECIES_LARVITAR,   ITEM_LIECHI_BERRY,
      MOVE_ROCK_SLIDE, MOVE_EARTHQUAKE, MOVE_CRUNCH, MOVE_ENDURE,
      .teraType = TYPE_ROCK, .role = LC_ROLE_PHYSICAL },

    // -----------------------------------------------------------------------
    // A-tier
    // -----------------------------------------------------------------------

    // Doduo: Choice Band physical Normal/Flying. Double-Edge for massive
    // Normal STAB, Drill Peck for Flying STAB, Quick Attack for priority,
    // Thief as filler.
    { SPECIES_DODUO,      ITEM_CHOICE_BAND,
      MOVE_DOUBLE_EDGE, MOVE_DRILL_PECK, MOVE_QUICK_ATTACK, MOVE_THIEF,
      .teraType = TYPE_NORMAL, .role = LC_ROLE_PHYSICAL },

    // Bagon: Dragon dancer. Oran Berry. Dragon Dance setup, Rock Slide
    // STAB, Crunch coverage, Bite as secondary Dark STAB.
    { SPECIES_BAGON,      ITEM_ORAN_BERRY,
      MOVE_DRAGON_DANCE, MOVE_ROCK_SLIDE, MOVE_CRUNCH, MOVE_BITE,
      .teraType = TYPE_ROCK, .role = LC_ROLE_PHYSICAL },

    // Dratini: Dragon with Shed Skin. Oran Berry. Extreme Speed for priority,
    // Thunder Wave to cripple faster threats, Agility for speed, Wrap for chip.
    { SPECIES_DRATINI,    ITEM_ORAN_BERRY,
      MOVE_EXTREME_SPEED, MOVE_THUNDER_WAVE, MOVE_AGILITY, MOVE_WRAP,
      .teraType = TYPE_NORMAL, .role = LC_ROLE_SPEED },

    // Anorith: Rock/Bug Swift Swim. Oran Berry. Rock Blast multi-hit STAB,
    // Ancient Power for STAB with boost chance, Swords Dance to sweep,
    // Rapid Spin as utility.
    { SPECIES_ANORITH,    ITEM_ORAN_BERRY,
      MOVE_ROCK_BLAST, MOVE_ANCIENT_POWER, MOVE_SWORDS_DANCE, MOVE_RAPID_SPIN,
      .teraType = TYPE_ROCK, .role = LC_ROLE_PHYSICAL },

    // Horsea: Swift Swim special attacker. Oran Berry. Hydro Pump STAB,
    // Ice Beam for Grass coverage, Hidden Power for extra coverage,
    // Agility for speed.
    { SPECIES_HORSEA,     ITEM_ORAN_BERRY,
      MOVE_HYDRO_PUMP, MOVE_ICE_BEAM, MOVE_HIDDEN_POWER, MOVE_AGILITY,
      .teraType = TYPE_WATER, .role = LC_ROLE_SPECIAL },

    // Misdreavus: Ghost status spreader. Oran Berry. Will-O-Wisp to
    // burn physical attackers, Calm Mind for special setup, Shadow Ball STAB,
    // Thunderbolt coverage.
    { SPECIES_MISDREAVUS, ITEM_ORAN_BERRY,
      MOVE_WILL_O_WISP, MOVE_CALM_MIND, MOVE_SHADOW_BALL, MOVE_THUNDERBOLT,
      .teraType = TYPE_GHOST, .role = LC_ROLE_WALL },

    // Trapinch: Hyper Cutter wallbreaker. Oran Berry. Earthquake STAB,
    // Rock Slide for Flying coverage, Crunch for Ghost/Psychic,
    // Sand Tomb for chip. abilityNum=0 forces Hyper Cutter (not Arena Trap).
    { SPECIES_TRAPINCH,   ITEM_ORAN_BERRY,
      MOVE_EARTHQUAKE, MOVE_ROCK_SLIDE, MOVE_CRUNCH, MOVE_SAND_TOMB,
      .abilityNum = 0, .teraType = TYPE_GROUND, .role = LC_ROLE_PHYSICAL },

    // Corphish: Water/Dark bruiser. Oran Berry. Crabhammer for powerful
    // Water STAB, Crunch for Dark STAB, Swords Dance to set up,
    // Hidden Power for coverage.
    { SPECIES_CORPHISH,   ITEM_ORAN_BERRY,
      MOVE_CRABHAMMER, MOVE_CRUNCH, MOVE_SWORDS_DANCE, MOVE_HIDDEN_POWER,
      .teraType = TYPE_WATER, .role = LC_ROLE_PHYSICAL },

    // -----------------------------------------------------------------------
    // B-tier / flavor and Hoenn representation
    // -----------------------------------------------------------------------

    // Ralts: Psychic/Fairy with Trace. Oran Berry. Psychic STAB,
    // Calm Mind for setup, Thunderbolt coverage, Thunder Wave support.
    { SPECIES_RALTS,      ITEM_ORAN_BERRY,
      MOVE_PSYCHIC, MOVE_CALM_MIND, MOVE_THUNDERBOLT, MOVE_THUNDER_WAVE,
      .teraType = TYPE_PSYCHIC, .role = LC_ROLE_SPECIAL },

    // Shroomish: Spore user. Oran Berry. Spore for sleep, Absorb for chip,
    // Substitute to block status, Leech Seed for recovery.
    { SPECIES_SHROOMISH,  ITEM_ORAN_BERRY,
      MOVE_SPORE, MOVE_ABSORB, MOVE_SUBSTITUTE, MOVE_LEECH_SEED,
      .teraType = TYPE_STEEL, .role = LC_ROLE_WALL },

    // Makuhita: Guts Fighting tank. Oran Berry. Cross Chop STAB,
    // Fake Out for free priority turn-1 chip, Knock Off to strip items,
    // Bulk Up for setup.
    { SPECIES_MAKUHITA,   ITEM_ORAN_BERRY,
      MOVE_CROSS_CHOP, MOVE_FAKE_OUT, MOVE_KNOCK_OFF, MOVE_BULK_UP,
      .teraType = TYPE_FIGHTING, .role = LC_ROLE_PHYSICAL },

    // Carvanha: Rough Skin Water/Dark. Salac Berry. Crunch STAB,
    // Hydro Pump for Water STAB, Endure to fish Salac, Agility for speed.
    { SPECIES_CARVANHA,   ITEM_SALAC_BERRY,
      MOVE_CRUNCH, MOVE_HYDRO_PUMP, MOVE_ENDURE, MOVE_AGILITY,
      .teraType = TYPE_DARK, .role = LC_ROLE_PHYSICAL },

    // Sableye: Ghost/Dark with Keen Eye. Oran Berry. Will-O-Wisp to
    // burn, Shadow Ball STAB, Knock Off for item removal, Recover for
    // longevity (via Egg moves).
    { SPECIES_SABLEYE,    ITEM_ORAN_BERRY,
      MOVE_WILL_O_WISP, MOVE_SHADOW_BALL, MOVE_KNOCK_OFF, MOVE_RECOVER,
      .teraType = TYPE_STEEL, .role = LC_ROLE_WALL },

    // Wynaut: Telepathy tank. Oran Berry. Counter and Mirror Coat to
    // punish attacks, Encore to lock moves, Safeguard for status protection.
    // Shadow Tag replaced with Telepathy (slot 2); abilityNum=2 forces it.
    { SPECIES_WYNAUT,     ITEM_ORAN_BERRY,
      MOVE_COUNTER, MOVE_MIRROR_COAT, MOVE_ENCORE, MOVE_SAFEGUARD,
      .abilityNum = 2, .teraType = TYPE_STEEL, .role = LC_ROLE_WALL },

    // Pikachu: Light Ball doubles SpAtk — one of the strongest special
    // attackers in LC. Thunderbolt STAB, Hidden Power Ice for coverage,
    // Quick Attack for priority, Thunder Wave for support.
    { SPECIES_PIKACHU,    ITEM_LIGHT_BALL,
      MOVE_THUNDERBOLT, MOVE_HIDDEN_POWER, MOVE_QUICK_ATTACK, MOVE_THUNDER_WAVE,
      .teraType = TYPE_ELECTRIC, .role = LC_ROLE_SPEED },

    // Marill: Huge Power makes this a physical powerhouse. Oran Berry.
    // Body Slam for Normal STAB with para chance, Surf for Water STAB,
    // Defense Curl + Rollout for momentum.
    { SPECIES_MARILL,     ITEM_ORAN_BERRY,
      MOVE_BODY_SLAM, MOVE_SURF, MOVE_DEFENSE_CURL, MOVE_ROLLOUT,
      .teraType = TYPE_NORMAL, .role = LC_ROLE_PHYSICAL },

    // Exeggcute: Sleep Powder lead. Oran Berry. Sleep Powder to force free
    // turns, Bullet Seed multi-hit STAB, Psychic coverage, Sunny Day.
    { SPECIES_EXEGGCUTE,  ITEM_ORAN_BERRY,
      MOVE_SLEEP_POWDER, MOVE_BULLET_SEED, MOVE_PSYCHIC, MOVE_SUNNY_DAY,
      .teraType = TYPE_PSYCHIC, .role = LC_ROLE_SPECIAL },

    // Mawile: Steel with Intimidate + Fairy. Oran Berry. Swords Dance
    // setup, Iron Defense for bulk, Crunch for coverage, Return STAB.
    { SPECIES_MAWILE,     ITEM_ORAN_BERRY,
      MOVE_SWORDS_DANCE, MOVE_IRON_DEFENSE, MOVE_CRUNCH, MOVE_RETURN,
      .teraType = TYPE_NORMAL, .role = LC_ROLE_PHYSICAL },

    // Treecko: fast Grass attacker. Oran Berry. Leaf Blade STAB,
    // Quick Attack for priority, Pursuit to trap switching threats,
    // Screech to force switches.
    { SPECIES_TREECKO,    ITEM_ORAN_BERRY,
      MOVE_LEAF_BLADE, MOVE_QUICK_ATTACK, MOVE_PURSUIT, MOVE_SCREECH,
      .teraType = TYPE_GRASS, .role = LC_ROLE_PHYSICAL },

    // Mudkip: Torrent Water/Ground. Oran Berry. Surf STAB, Earthquake
    // for Ground STAB, Ice Beam coverage, Protect to scout Choice Band.
    { SPECIES_MUDKIP,     ITEM_ORAN_BERRY,
      MOVE_SURF, MOVE_EARTHQUAKE, MOVE_ICE_BEAM, MOVE_PROTECT,
      .teraType = TYPE_WATER, .role = LC_ROLE_SPECIAL },

    // Torchic: Blaze Fire. Oran Berry. Fire Blast STAB, Hidden Power
    // for coverage, Swords Dance to set up, Aerial Ace for Fighting coverage.
    { SPECIES_TORCHIC,    ITEM_ORAN_BERRY,
      MOVE_FIRE_BLAST, MOVE_HIDDEN_POWER, MOVE_SWORDS_DANCE, MOVE_AERIAL_ACE,
      .teraType = TYPE_FIRE, .role = LC_ROLE_SPECIAL },

    // Spoink: Thick Fat bulk + Psychic power. Oran Berry. Psychic STAB,
    // Calm Mind for setup, Thunder Wave for speed control, Return filler.
    { SPECIES_SPOINK,     ITEM_ORAN_BERRY,
      MOVE_PSYCHIC, MOVE_CALM_MIND, MOVE_THUNDER_WAVE, MOVE_RETURN,
      .teraType = TYPE_PSYCHIC, .role = LC_ROLE_SPECIAL },
};

// ---------------------------------------------------------------------------
// Strange Egg prize pool — eggs hatch with a move the species cannot
// normally learn.  Use MOVE_NONE for entries with no injected move.
// Fast hatch: STRANGE_EGG_HATCH_CYCLES egg cycles (~510 steps).
// ---------------------------------------------------------------------------

#define STRANGE_EGG_POOL_SIZE  24
#define STRANGE_EGG_HATCH_CYCLES 2

struct StrangeEggEntry
{
    enum Species species;
    enum Move    moveOverride;  // injected into move slot 1; illegal for the species
    enum Move    moveOverride2; // optional second illegal move, goes into slot 2
    // 0=ability1, 1=ability2, 2=hidden. The slot index survives evolution, so it
    // is picked against the final form's list (Sunflora, Banette, ...). Never
    // point it at a slot the line leaves ABILITY_NONE: a normal slot then hatches
    // with no ability at all.
    u8           abilityNum;
};

static const struct StrangeEggEntry sStrangeEggPool[STRANGE_EGG_POOL_SIZE] = {
    { SPECIES_SNORUNT,         MOVE_QUIVER_DANCE,    .abilityNum = 0 }, // Froslass/Glalie with +1 SpAtk/SpDef/Speed
    { SPECIES_SURSKIT,         MOVE_AEROBLAST,       .abilityNum = 0 }, // Lugia's cannon on Masquerain; Flying coverage its Bug/Water STABs cannot reach
    { SPECIES_SPINDA,          MOVE_BOOMBURST,       .abilityNum = 2 }, // 140BP nuke on the joke mon
    { SPECIES_RELICANTH,       MOVE_SHELL_SMASH,     .abilityNum = 2 }, // ancient fish becomes a wallbreaker
    { SPECIES_DRATINI,         MOVE_DRAGON_DARTS,    .abilityNum = 2 }, // Dragapult's twin darts on Dragonite; illegal for the whole line
    { SPECIES_WOOPER,          MOVE_STRENGTH_SAP,    .abilityNum = 2 }, // Shiinotic's sap on Quagsire; heals off the attacker's Attack and drops it
    { SPECIES_BONSLY,          MOVE_SALT_CURE,       .abilityNum = 0 }, // Sudowoodo with Garganacl's DoT; double damage on Water/Steel
    { SPECIES_WOOPER_PALDEA,   MOVE_STRENGTH_SAP,    .abilityNum = 2 }, // Shiinotic's sap on Clodsire; pairs with Poison/Water stall
    { SPECIES_SANDSHREW_ALOLA, MOVE_MOUNTAIN_GALE,   .abilityNum = 2 }, // Avalugg-Hisui's gale on Sandslash-A; 100BP physical Ice with a flinch
    { SPECIES_CARVANHA,        MOVE_FISHIOUS_REND,   .abilityNum = 2 }, // Sharpedo with the Bite-class nuke
    { SPECIES_TROPIUS,         MOVE_MATCHA_GOTCHA,   .abilityNum = 0 }, // Grass/Flying with the Matcha cannon
    { SPECIES_CYNDAQUIL,       MOVE_TORCH_SONG,      .abilityNum = 2 }, // Skeledirge's signature on Typhlosion; +1 SpAtk every hit
    { SPECIES_CHIKORITA,       MOVE_FLEUR_CANNON,    .abilityNum = 2 }, // Magearna's cannon on Grass/Fairy Meganium; 130BP Fairy STAB, Leaf Guard since Overgrow cannot boost it
    { SPECIES_SEEDOT,          MOVE_CEASELESS_EDGE,  .abilityNum = 0 }, // Sneasler's signature on Shiftry; Dark + Splinters hazard
    { SPECIES_LEDYBA,          MOVE_VICTORY_DANCE,   .abilityNum = 2 }, // Oricorio's signature on Ledian; +1 Atk/Def/Speed
    { SPECIES_CACNEA,          MOVE_STONE_AXE,       .abilityNum = 2 }, // Kleavor's axe on Cacturne; Rock hit that leaves Stealth Rock
    { SPECIES_QWILFISH_HISUI,  MOVE_DIRE_CLAW,       .abilityNum = 2 }, // Sneasler's claw on Overqwil; 80BP Poison with a 50% status roll
    { SPECIES_TRAPINCH,        MOVE_THOUSAND_ARROWS, .abilityNum = 2 }, // Zygarde's signature on Flygon; hits Flying/Levitate for Ground
    { SPECIES_SUNKERN,         MOVE_SEED_FLARE,      .abilityNum = 0 }, // Shaymin's signature on the Little Cup seed; 120BP + SpDef drop
    { SPECIES_ELEKID,          MOVE_PLASMA_FISTS,    .abilityNum = 0 }, // Zeraora's signature on Electivire; Normal moves become Electric
    { SPECIES_MEDITITE,        MOVE_WICKED_BLOW,     .abilityNum = 0 }, // Urshifu's always-crit punch on Medicham; Dark covers Psychic/Ghost
    { SPECIES_TOTODILE,        MOVE_AQUA_STEP,       .abilityNum = 2 }, // Palafin's signature on Feraligatr; Water + Speed boost
    { SPECIES_FARFETCHD_GALAR, MOVE_BITTER_BLADE,    .abilityNum = 2 }, // Ceruledge's draining slash on the Little Cup bird; illegal for it
    { SPECIES_SHUPPET,         MOVE_SPECTRAL_THIEF,  .abilityNum = 1 }, // Marshadow's thief on Banette; 90BP Ghost that steals the foe's boosts
};

// ---------------------------------------------------------------------------
// Saved player party — swapped out before the LC battle and restored after.
// ---------------------------------------------------------------------------

static EWRAM_DATA struct Pokemon sFujiSavedParty[PARTY_SIZE] = {0};
static EWRAM_DATA u8 sFujiSavedPartyCount = 0;

// ---------------------------------------------------------------------------
// Internal helpers
// ---------------------------------------------------------------------------

// Fisher-Yates shuffle of the first LC_POOL_SIZE indices into outIndices[].
static void ShuffleLCPool(u8 outIndices[LC_POOL_SIZE])
{
    u8 i, j, tmp;
    for (i = 0; i < LC_POOL_SIZE; i++)
        outIndices[i] = i;
    for (i = LC_POOL_SIZE - 1; i > 0; i--)
    {
        j = Random() % (i + 1);
        tmp = outIndices[i];
        outIndices[i] = outIndices[j];
        outIndices[j] = tmp;
    }
}

// One neutral nature in five draws: the five neutrals are a single collective
// outcome instead of five entries in a flat roll, which would otherwise let
// them outnumber any role's boosted natures purely by volume.
#define LC_NEUTRAL_NATURE_PERCENT 20

// A set with a physical move is worth 31 Attack; one without gets 0 so it takes
// less from confusion and Foul Play for free.
static bool32 LCPoolHasPhysicalMove(u8 poolIdx)
{
    const struct LCPoolEntry *entry = &sLCPool[poolIdx];
    const enum Move moves[] = { entry->move1, entry->move2, entry->move3, entry->move4 };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(moves); i++)
    {
        if (GetMoveCategory(moves[i]) == DAMAGE_CATEGORY_PHYSICAL)
            return TRUE;
    }
    return FALSE;
}

static u8 DrawLCNature(enum LCRole role)
{
    static const u8 sPhysical[] = { NATURE_ADAMANT, NATURE_LONELY, NATURE_BRAVE, NATURE_NAUGHTY };
    static const u8 sSpecial[]  = { NATURE_MODEST, NATURE_MILD, NATURE_QUIET, NATURE_RASH };
    static const u8 sWall[]     = { NATURE_BOLD, NATURE_IMPISH, NATURE_LAX, NATURE_RELAXED,
                                    NATURE_CALM, NATURE_CAREFUL, NATURE_GENTLE, NATURE_SASSY };
    static const u8 sSpeed[]    = { NATURE_TIMID, NATURE_HASTY, NATURE_JOLLY, NATURE_NAIVE };
    static const u8 sNeutral[]  = { NATURE_HARDY, NATURE_DOCILE, NATURE_SERIOUS, NATURE_BASHFUL, NATURE_QUIRKY };

    if (Random() % 100 < LC_NEUTRAL_NATURE_PERCENT)
        return sNeutral[Random() % ARRAY_COUNT(sNeutral)];

    switch (role)
    {
    case LC_ROLE_SPECIAL:
        return sSpecial[Random() % ARRAY_COUNT(sSpecial)];
    case LC_ROLE_WALL:
        return sWall[Random() % ARRAY_COUNT(sWall)];
    case LC_ROLE_SPEED:
        return sSpeed[Random() % ARRAY_COUNT(sSpeed)];
    case LC_ROLE_PHYSICAL:
    default:
        return sPhysical[Random() % ARRAY_COUNT(sPhysical)];
    }
}

// Nature is the personality modulo NUM_NATURES, so it has to be drawn before
// the mon is created: the encrypted substructs are XOR-keyed with
// otId ^ personality, and writing MON_DATA_PERSONALITY afterwards leaves them
// keyed to the old PID. Every read then fails the checksum and the mon becomes
// a Bad Egg with a garbage sprite pointer.
static u32 RollLCPersonality(enum LCRole role)
{
    u8 nature = DrawLCNature(role);

    // Random high part, rounded down to a multiple of the modulo, plus the
    // drawn nature.
    return ((Random32() & 0x7FFFFFFF) / NUM_NATURES) * NUM_NATURES + nature;
}

// Build one LC party of LC_PARTY_SIZE mons into *party from pool entries
// starting at indices[startIdx].
// Each mon is created with its final nature and 31 IVs, then all four move
// slots are overwritten with the pool's defined moveset so every species has a
// consistent, competitive set rather than its default learnset moves.
static void BuildLCPartyFromPool(struct Pokemon *party, const u8 indices[], u8 startIdx)
{
    u8 i;
    for (i = 0; i < LC_PARTY_SIZE; i++)
    {
        u8 poolIdx = indices[startIdx + i];
        enum Move move;
        u8 pp;
        u32 personality = RollLCPersonality(sLCPool[poolIdx].role);

        CreateMonWithIVs(&party[i], sLCPool[poolIdx].species, 5, personality,
                         OTID_STRUCT_PLAYER_ID, MAX_PER_STAT_IVS);

        // Apply defined moveset — overwrite all four slots.
        // CalculatePPWithBonus(move, ppBonuses=0, moveIndex) gives base PP.
        move = sLCPool[poolIdx].move1;
        SetMonData(&party[i], MON_DATA_MOVE1, &move);
        pp = CalculatePPWithBonus(move, 0, 0);
        SetMonData(&party[i], MON_DATA_PP1, &pp);

        move = sLCPool[poolIdx].move2;
        SetMonData(&party[i], MON_DATA_MOVE2, &move);
        pp = CalculatePPWithBonus(move, 0, 1);
        SetMonData(&party[i], MON_DATA_PP2, &pp);

        move = sLCPool[poolIdx].move3;
        SetMonData(&party[i], MON_DATA_MOVE3, &move);
        pp = CalculatePPWithBonus(move, 0, 2);
        SetMonData(&party[i], MON_DATA_PP3, &pp);

        move = sLCPool[poolIdx].move4;
        SetMonData(&party[i], MON_DATA_MOVE4, &move);
        pp = CalculatePPWithBonus(move, 0, 3);
        SetMonData(&party[i], MON_DATA_PP4, &pp);

        // Attack IV 0 on sets with no physical move, so confusion and Foul Play
        // do not get a free 31. The other five IVs are already 31.
        if (!LCPoolHasPhysicalMove(poolIdx))
        {
            u8 zeroAtkIV = 0;
            SetMonData(&party[i], MON_DATA_ATK_IV, &zeroAtkIV);
            CalculateMonStats(&party[i]);
        }

        // Force ability slot — prevents Arena Trap / Shadow Tag on Diglett,
        // Trapinch, Wynaut (trapping abilities are banned from this format).
        {
            u8 abilityNum = sLCPool[poolIdx].abilityNum;
            SetMonData(&party[i], MON_DATA_ABILITY_NUM, &abilityNum);
        }

        // Curated Tera type. CreateBoxMon stamps an own type from the
        // personality, so half the pool would Tera into a type its set does
        // not use.
        {
            enum Type teraType = sLCPool[poolIdx].teraType;
            SetMonData(&party[i], MON_DATA_TERA_TYPE, &teraType);
        }

        // Apply held item if any.
        if (sLCPool[poolIdx].heldItem != ITEM_NONE)
        {
            enum Item heldItem = sLCPool[poolIdx].heldItem;
            SetMonData(&party[i], MON_DATA_HELD_ITEM, &heldItem);
        }
    }
}

// ---------------------------------------------------------------------------
// Specials — called from map scripts via the specials table.
// ---------------------------------------------------------------------------

// Special 1: Build both parties from the shared shuffled pool, save player party.
// Indices 0-2 → player, 3-5 → Fuji.
void Special_FujiLCBuildBothParties(void)
{
    u8 shuffled[LC_POOL_SIZE];
    u8 i;

    // Save the real player party.
    sFujiSavedPartyCount = gPartiesCount[B_TRAINER_PLAYER];
    for (i = 0; i < PARTY_SIZE; i++)
        sFujiSavedParty[i] = gParties[B_TRAINER_PLAYER][i];

    // Mirror the stash into the save block now: if the player resets mid-script,
    // the next LoadPlayerParty() restores the real team instead of the LC team
    // we are about to write into gParties.
    SavePlayerParty();

    // Shuffle pool and deal cards.
    ShuffleLCPool(shuffled);

    // Player gets indices 0, 1, 2.
    for (i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gParties[B_TRAINER_PLAYER][i]);
    BuildLCPartyFromPool(gParties[B_TRAINER_PLAYER], shuffled, 0);
    gPartiesCount[B_TRAINER_PLAYER] = LC_PARTY_SIZE;

    // Fuji gets indices 3, 4, 5.
    for (i = 0; i < PARTY_SIZE; i++)
        ZeroMonData(&gParties[B_TRAINER_OPPONENT_A][i]);
    BuildLCPartyFromPool(gParties[B_TRAINER_OPPONENT_A], shuffled, LC_PARTY_SIZE);
    gPartiesCount[B_TRAINER_OPPONENT_A] = LC_PARTY_SIZE;
}

// Special 2: Restore the player's real party after the LC battle.
void Special_FujiLCRestorePlayerParty(void)
{
    u8 i;
    for (i = 0; i < PARTY_SIZE; i++)
        gParties[B_TRAINER_PLAYER][i] = sFujiSavedParty[i];
    gPartiesCount[B_TRAINER_PLAYER] = sFujiSavedPartyCount;
    // Sync the restored party back to the save block.
    // Without this, gSaveBlock1Ptr->playerParty still holds the 3-mon LC party.
    // Any subsequent LoadPlayerParty() call (battle engine teardown, OW code)
    // would overwrite gParties[B_TRAINER_PLAYER] with the LC party again,
    // leaving the player stuck with borrowed mons and potentially crashing.
    SavePlayerParty();
}

// Special 3: Record a win — increment win count, increment streak, award shells.
// Shell formula: 1 + (streak / 3) bonus, capped at 5 per win.
// Returns the number of shells the Bag actually took.
u16 Special_FujiLCRecordWin(void)
{
    u16 winCount = VarGet(VAR_FUJI_LC_WIN_COUNT);
    u16 streak   = VarGet(VAR_FUJI_LC_STREAK);
    u16 best     = VarGet(VAR_FUJI_LC_BEST_STREAK);
    u16 before, next, shells;

    winCount++;
    streak++;
    VarSet(VAR_FUJI_LC_WIN_COUNT, winCount);
    VarSet(VAR_FUJI_LC_STREAK, streak);

    // The streak itself resets on a loss; the best-ever does not.
    if (streak > best)
        VarSet(VAR_FUJI_LC_BEST_STREAK, streak);

    // Award 1 shell + 1 bonus per 3-win streak tier, max 5.
    shells = 1 + (streak / 3);
    if (shells > 5)
        shells = 5;

    // The Bag is the only shell ledger: count around AddBagItem so a full Bag
    // reports the shells it actually accepted instead of the ones offered.
    before = CountTotalItemQuantityInBag(ITEM_STRANGE_SHELL);
    AddBagItem(ITEM_STRANGE_SHELL, shells);
    next = CountTotalItemQuantityInBag(ITEM_STRANGE_SHELL);

    gSpecialVar_Result = next - before;
    return gSpecialVar_Result;
}

// Special 4: Record a loss — reset streak.
void Special_FujiLCRecordLoss(void)
{
    VarSet(VAR_FUJI_LC_STREAK, 0);
}

// Special 9: Report the spendable shell count in gSpecialVar_Result.
// The shop buffers this instead of a mirrored var so the number shown and the
// number the buy handlers can take always agree.
u16 Special_FujiLCGetShellCount(void)
{
    gSpecialVar_Result = CountTotalItemQuantityInBag(ITEM_STRANGE_SHELL);
    return gSpecialVar_Result;
}

// Special 5: Give a random Strange Egg to the player.
// The egg hatches with an illegal move injected into move slot 1 (where
// the pool specifies one), hatches quickly (STRANGE_EGG_HATCH_CYCLES),
// and is tagged with METLOC_STRANGE_EGG so the party icon shows the
// custom Strange Egg sprite regardless of what species is inside.
// Answers with MON_GIVEN_TO_PARTY / MON_GIVEN_TO_PC / MON_CANT_GIVE, so the
// shop only charges for an egg that was actually handed over.
u16 Special_FujiLCGiveStrangeEgg(void)
{
    u8 poolIdx  = Random() % STRANGE_EGG_POOL_SIZE;
    enum Species species = sStrangeEggPool[poolIdx].species;
    enum Move    move    = sStrangeEggPool[poolIdx].moveOverride;
    enum Move    move2   = sStrangeEggPool[poolIdx].moveOverride2;
    u8 metLoc  = METLOC_STRANGE_EGG;
    u8 cycles  = STRANGE_EGG_HATCH_CYCLES;
    u8 isEgg   = TRUE;
    struct Pokemon egg;

    // Build the egg here rather than through ScriptGiveEgg() so the met location
    // and the injected moves are already on it before it is handed over:
    // GiveCapturedMonToPlayer() copies the whole mon, including the PC path.
    CreateEgg(&egg, species, FALSE);
    SetMonData(&egg, MON_DATA_IS_EGG, &isEgg);

    // Force the ability slot. CreateEgg derives one from personality & 1, which
    // is how Trapinch eggs used to arrive with the format-banned Arena Trap and
    // why no egg could hatch with a hidden ability. The pool's index is chosen
    // against the evolution's ability list, so it is written here instead.
    {
        u8 abilityNum = sStrangeEggPool[poolIdx].abilityNum;
        SetMonData(&egg, MON_DATA_ABILITY_NUM, &abilityNum);
    }

    // Stamp the Strange Egg metloc so the custom icon shows in the party.
    SetMonData(&egg, MON_DATA_MET_LOCATION, &metLoc);

    // Fast hatch — 2 egg cycles (~510 steps).
    SetMonData(&egg, MON_DATA_FRIENDSHIP, &cycles);

    // Inject the illegal move into slot 1 if this pool entry has one.  PP1 has
    // to be written too — a move with 0 PP is a dead slot once the egg hatches.
    if (move != MOVE_NONE)
    {
        u8 pp = CalculatePPWithBonus(move, 0, 0);
        SetMonData(&egg, MON_DATA_MOVE1, &move);
        SetMonData(&egg, MON_DATA_PP1, &pp);
    }

    // A few pool entries carry a second illegal move in slot 2.
    if (move2 != MOVE_NONE)
    {
        u8 pp2 = CalculatePPWithBonus(move2, 0, 1);
        SetMonData(&egg, MON_DATA_MOVE2, &move2);
        SetMonData(&egg, MON_DATA_PP2, &pp2);
    }

    gSpecialVar_Result = GiveCapturedMonToPlayer(&egg);
    // Eggs count as gifts, so buying one claims the shop's encounter slot when
    // the Gift PKMN clause is OFF (the purchase is never refused).
    if (gSpecialVar_Result == MON_GIVEN_TO_PARTY || gSpecialVar_Result == MON_GIVEN_TO_PC)
        NuzlockeConsumeAreaForGift();
    return gSpecialVar_Result;
}

// Special 6: Check if the LC event is unlocked (wrapper for FLAG_FUJI_LC_UNLOCKED).
// Sets gSpecialVar_Result = 1 if unlocked, 0 otherwise.
u16 Special_FujiLCCheckUnlocked(void)
{
    gSpecialVar_Result = FlagGet(FLAG_FUJI_LC_UNLOCKED) ? 1 : 0;
    return gSpecialVar_Result;
}

// ---------------------------------------------------------------------------
// Wobbuffet shop Strange Shell icon — shows the Strange Shell item icon
// at the right side of the message box (x=212, y=132) so the player can
// see the currency while browsing.  Uses a dedicated tag so it doesn't
// conflict with the overworld found-item icon.
// ---------------------------------------------------------------------------

#define WOBBUFFET_SHOP_SHELL_ICON_TAG  0x2750

// Shell icon sits inside the bottom message box, right side.
// GBA screen: 240x160. Message box is approx y=128-160 (bottom 4 tiles).
// Position the 24x24 item icon at the far right, vertically centred in the box.
// These are screen pixels: the callback below turns them into map coordinates.
#define SHELL_ICON_X  212
#define SHELL_ICON_Y  132

static EWRAM_DATA u8   sWobbuffetShopShellIconSpriteId     = 0;
static EWRAM_DATA bool8 sWobbuffetShopShellIconSpriteIdInited = FALSE;

// Overworld sprites are drawn at map coordinates with the camera offset added
// at draw time, so a one-off x/y would leave the icon wherever the player
// happened to be standing. Re-anchor it to the screen every frame instead.
static void SpriteCB_WobbuffetShopShellIcon(struct Sprite *sprite)
{
    sprite->x = SHELL_ICON_X - sprite->centerToCornerVecX - gSpriteCoordOffsetX;
    sprite->y = SHELL_ICON_Y - sprite->centerToCornerVecY - gSpriteCoordOffsetY;
}

// Special 7: Show the Strange Shell icon sprite in the bottom message box.
// No BG window is used — the shell count is shown via a plain msgbox in the
// script, so there is no tile-map conflict with the scrollable multichoice.
// Safe to call repeatedly; the sprite is created only once per shop visit.
void Special_ShowWobbuffetShopShellIcon(void)
{
    u8 spriteId;

    if (!sWobbuffetShopShellIconSpriteIdInited)
    {
        sWobbuffetShopShellIconSpriteId       = MAX_SPRITES;
        sWobbuffetShopShellIconSpriteIdInited = TRUE;
    }

    if (sWobbuffetShopShellIconSpriteId != MAX_SPRITES)
        return; // already visible

    spriteId = AddItemIconSprite(WOBBUFFET_SHOP_SHELL_ICON_TAG,
                                 WOBBUFFET_SHOP_SHELL_ICON_TAG,
                                 ITEM_STRANGE_SHELL);
    if (spriteId != MAX_SPRITES)
    {
        gSprites[spriteId].oam.priority = 0;
        gSprites[spriteId].callback     = SpriteCB_WobbuffetShopShellIcon;
        SpriteCB_WobbuffetShopShellIcon(&gSprites[spriteId]);
        sWobbuffetShopShellIconSpriteId = spriteId;
    }
}

// Special 8: Destroy the shell icon sprite when the shop closes.
void Special_HideWobbuffetShopShellIcon(void)
{
    if (!sWobbuffetShopShellIconSpriteIdInited)
        return;

    if (sWobbuffetShopShellIconSpriteId != MAX_SPRITES)
    {
        FreeSpriteTilesByTag(WOBBUFFET_SHOP_SHELL_ICON_TAG);
        FreeSpritePaletteByTag(WOBBUFFET_SHOP_SHELL_ICON_TAG);
        DestroySprite(&gSprites[sWobbuffetShopShellIconSpriteId]);
        sWobbuffetShopShellIconSpriteId = MAX_SPRITES;
    }

    sWobbuffetShopShellIconSpriteIdInited = FALSE;
}
