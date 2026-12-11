#ifndef GUARD_CONFIG_BAG_H
#define GUARD_CONFIG_BAG_H

// Bag capacities, in `struct Bag` order (see include/global.h).
//
// Raising these grows `struct Bag`, and with it every field after the bag in
// SaveBlock1, so a save made with different values does not line up. Keep the
// total at or below 3240 slots: SaveBlock1 lives in four 3968-byte sectors and
// is already close to that ceiling. src/load_save.c converts the pre-1.0 bag
// (30/30/16/64/46 slots) forward on load; test/save.c pins the resulting
// SaveBlock1 size, so a change here that is not mirrored there fails the build's
// save-compatibility test.
#define BAG_ITEMS_COUNT     50 // POCKET_ITEMS
#define BAG_KEYITEMS_COUNT  50 // POCKET_KEY_ITEMS
#define BAG_POKEBALLS_COUNT 20 // POCKET_POKE_BALLS
#define BAG_TMHM_COUNT      90 // POCKET_TM_HM
#define BAG_BERRIES_COUNT   60 // POCKET_BERRIES

#endif // GUARD_CONFIG_BAG_H
