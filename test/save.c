#include "global.h"
#include "load_save.h"
#include "pokemon_storage_system.h"
#include "save.h"
#include "test/test.h"

// If you would like to ensure save compatibility, update the values below with those for your hack. You can find these through the debug menu.
// Please note that this simple check is not 100% foolproof, but should be able to catch most unintended shifts.
#define T_SAVEBLOCK1_SIZE 15560
#define T_SAVEBLOCK2_SIZE 3884
#define T_SAVEBLOCK3_SIZE 16
#define T_POKEMONSTORAGE_SIZE 34144

TEST("SaveBlock1 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock1), T_SAVEBLOCK1_SIZE);
}

TEST("SaveBlock2 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock2), T_SAVEBLOCK2_SIZE);
}

TEST("SaveBlock3 is backwards compatible")
{
    EXPECT_EQ(sizeof(struct SaveBlock3), T_SAVEBLOCK3_SIZE);
}

TEST("PokemonStorage is backwards compatible")
{
    EXPECT_EQ(sizeof(struct PokemonStorage), T_POKEMONSTORAGE_SIZE);
}

// The pockets of the save layout MigrateSaveLayout converts, in struct Bag order.
static const u16 sTestLegacyPocketCounts[] = {30, 30, 16, 64, 46};
static const u16 sTestPocketCounts[] = {
    BAG_ITEMS_COUNT, BAG_KEYITEMS_COUNT, BAG_POKEBALLS_COUNT, BAG_TMHM_COUNT, BAG_BERRIES_COUNT,
};

TEST("MigrateSaveLayout converts the 1.0 bag and shifts the tail")
{
    enum { LEGACY_BAG_BYTES = 186 * sizeof(struct ItemSlot), LEGACY_BLOCK_BYTES = 15224, TAIL_BYTES = LEGACY_BLOCK_BYTES - 0x560 - LEGACY_BAG_BYTES };
    EWRAM_DATA static u32 block[sizeof(struct SaveBlock1) / sizeof(u32)];
    EWRAM_DATA static struct SaveBlock2 save2;
    struct SaveBlock1 *loaded = (struct SaveBlock1 *)block;
    struct SaveBlock1 *savedSave1 = gSaveBlock1Ptr;
    struct SaveBlock2 *savedSave2 = gSaveBlock2Ptr;
    u8 *bag = (u8 *)&loaded->bag;
    struct ItemSlot *legacy = (struct ItemSlot *)bag;
    struct ItemSlot *current = (struct ItemSlot *)bag;
    u32 i, src = 0, dst = 0;

    memset(block, 0, sizeof(block));
    memset(&save2, 0, sizeof(save2));
    for (i = 0; i < LEGACY_BAG_BYTES / sizeof(struct ItemSlot); i++)
        legacy[i] = (struct ItemSlot){i + 1, i + 1};
    memset(bag + LEGACY_BAG_BYTES, 0x5A, TAIL_BYTES);

    gSaveBlock1Ptr = loaded;
    gSaveBlock2Ptr = &save2;
    MigrateSaveLayout();

    EXPECT_EQ(save2.saveLayoutMagic, SAVE_LAYOUT_MAGIC);
    EXPECT_EQ(save2.saveLayoutVersion, SAVE_LAYOUT_VERSION);

    for (i = 0; i < ARRAY_COUNT(sTestLegacyPocketCounts); i++)
    {
        u32 kept = min(sTestLegacyPocketCounts[i], sTestPocketCounts[i]);
        u32 slot;
        for (slot = 0; slot < kept; slot++)
            EXPECT_EQ(current[dst + slot].itemId, src + slot + 1);
        for (slot = kept; slot < sTestPocketCounts[i]; slot++)
            EXPECT_EQ(current[dst + slot].itemId, 0);
        src += sTestLegacyPocketCounts[i];
        dst += sTestPocketCounts[i];
    }

    for (i = 0; i < TAIL_BYTES; i++)
        EXPECT_EQ(bag[sizeof(struct Bag) + i], 0x5A);

    // A second load of the converted save is a no-op.
    EXPECT_EQ(loaded->mail[0].species, 0x5A5A);
    MigrateSaveLayout();
    EXPECT_EQ(loaded->mail[0].species, 0x5A5A);

    gSaveBlock1Ptr = savedSave1;
    gSaveBlock2Ptr = savedSave2;
}

#undef T_SAVEBLOCK1_SIZE
#undef T_SAVEBLOCK2_SIZE
#undef T_SAVEBLOCK3_SIZE
#undef T_POKEMONSTORAGE_SIZE
