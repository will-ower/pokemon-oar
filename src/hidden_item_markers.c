#include "global.h"
#include "hidden_item_markers.h"
#include "config/overworld.h"
#include "event_data.h"
#include "fieldmap.h"
#include "field_camera.h"
#include "global.fieldmap.h"
#include "tilesets.h"
#include "constants/event_bg.h"
#include "constants/flags.h"
#include "constants/items.h"

#if OW_HIDDEN_ITEM_MARKERS

// A marker is a metatile swap, not a sprite. A 16x16 sprite cannot sit above the
// ground half of a metatile and below its top half: DrawMetatile sends entries 4-7 of
// covered metatiles to the higher-priority BG layer, so a tuft sprite is either painted
// over by tall grass and canopies or, at priority 0, paints over the player. Blending
// was the second dead end - BLDCNT/BLDALPHA is one global pair claimed by fades, flash
// darkness, weather, the orb effect and field moves, so a tuft could never own it.
//
// The tuft is instead baked into the tile's own top layer (entry 0 on plain ground,
// entry 4 where the metatile has a covered top half). The variant is a metatile id no
// layout references, and its tile is a tile number no metatile references, so every
// other tile on every map is untouched. Nothing here needs save data: the swap is
// derived from the item flag on each map load.
#define MARKER_COUNT_MAX 24

#include "data/hidden_item_marker_tufts.h"

struct MarkerState
{
    s16 x;
    s16 y;
    u16 flag;
    u16 base;
    u16 tuft;
};

static struct MarkerState sMarkers[MARKER_COUNT_MAX];
static u8 sMarkerCount;

static const u16 *FindTuftMetatile(const struct Tileset *tileset, u16 metatile)
{
    u32 i, j;

    for (i = 0; i < ARRAY_COUNT(sHiddenItemTuftSets); i++)
    {
        if (sHiddenItemTuftSets[i].tileset != tileset)
            continue;

        for (j = 0; j < sHiddenItemTuftSets[i].count; j++)
        {
            if (sHiddenItemTuftSets[i].tufts[j].base == metatile)
                return &sHiddenItemTuftSets[i].tufts[j].tuft;
        }
    }

    return NULL;
}

// MapGridSetMetatileIdAt takes the collision bits from its argument, so they have to be
// carried across or a boulder or trash can would become walkable while marked.
static void WriteMarkerMetatile(s16 x, s16 y, u16 metatile)
{
    MapGridSetMetatileIdAt(x, y, metatile | (MapGridGetCollisionAt(x, y) << MAPGRID_COLLISION_SHIFT));
}

// Markers are built while the map is loading, before the tilesets are in VRAM, so
// creation only writes the grid and lets the map's own draw read it from there. Taking
// an item away happens mid-map, with nothing redrawing behind it, so that path paints
// the tile itself.
static void SetMarkerMetatile(s16 x, s16 y, u16 metatile)
{
    WriteMarkerMetatile(x, y, metatile);
    CurrentMapDrawMetatileAt(x, y);
}

// A full redraw asks for the markers again, so the previous swap is undone first: the
// tile no longer carries its base id, so the rebuild would skip it and the entry needed
// to unswap it on pickup would be lost. Map load refills the grid from ROM, though, and
// a list left over from the previous map must not paint its tiles over the new one, so
// only a swap that is still in the grid is undone.
static void RestoreMarkers(void)
{
    u32 i;

    for (i = 0; i < sMarkerCount; i++)
    {
        if (MapGridGetMetatileIdAt(sMarkers[i].x, sMarkers[i].y) == sMarkers[i].tuft)
            WriteMarkerMetatile(sMarkers[i].x, sMarkers[i].y, sMarkers[i].base);
    }
}

void CreateHiddenItemMarkers(void)
{
    const struct MapEvents *events = gMapHeader.events;
    const struct MapLayout *layout = gMapHeader.mapLayout;
    u32 i;

    RestoreMarkers();
    sMarkerCount = 0;
    if (events == NULL || layout == NULL)
        return;

    for (i = 0; i < events->bgEventCount && sMarkerCount < MARKER_COUNT_MAX; i++)
    {
        const struct BgEvent *bgEvent = &events->bgEvents[i];
        const struct Tileset *tileset;
        const u16 *tuft;
        u16 flag, metatile;
        s16 x, y;

        if (bgEvent->kind != BG_EVENT_HIDDEN_ITEM)
            continue;

        // The Abandoned Ship hides its four room keys, and the flashing lights in its
        // corridors are the puzzle that tells the player which rooms to search. A tuft on
        // those tiles points straight at them and gives the puzzle away, so the keys stay
        // bare even on a fresh save.
        switch (bgEvent->bgUnion.hiddenItem.item)
        {
        case ITEM_KEY_TO_ROOM_1:
        case ITEM_KEY_TO_ROOM_2:
        case ITEM_KEY_TO_ROOM_4:
        case ITEM_KEY_TO_ROOM_6:
            continue;
        }

        flag = bgEvent->bgUnion.hiddenItem.hiddenItemId + FLAG_HIDDEN_ITEMS_START;
        if (FlagGet(flag))
            continue;

        // The map grid carries a MAP_OFFSET border, so a bg event tile has to be shifted
        // into that space before it can index the grid.
        x = bgEvent->x + MAP_OFFSET;
        y = bgEvent->y + MAP_OFFSET;
        metatile = MapGridGetMetatileIdAt(x, y);
        tileset = (metatile < GetNumMetatilesInPrimary(layout)) ? layout->primaryTileset : layout->secondaryTileset;
        tuft = FindTuftMetatile(tileset, metatile);
        if (tuft == NULL)
            continue;

        sMarkers[sMarkerCount].x = x;
        sMarkers[sMarkerCount].y = y;
        sMarkers[sMarkerCount].flag = flag;
        sMarkers[sMarkerCount].base = metatile;
        sMarkers[sMarkerCount].tuft = *tuft;
        sMarkerCount++;

        WriteMarkerMetatile(x, y, *tuft);
    }
}

void RemoveHiddenItemMarker(u16 flag)
{
    u32 i;

    for (i = 0; i < sMarkerCount; i++)
    {
        if (sMarkers[i].flag != flag)
            continue;

        SetMarkerMetatile(sMarkers[i].x, sMarkers[i].y, sMarkers[i].base);
        sMarkerCount--;
        sMarkers[i] = sMarkers[sMarkerCount];
        return;
    }
}

#else

void CreateHiddenItemMarkers(void)
{
}

void RemoveHiddenItemMarker(u16 flag)
{
    (void)flag;
}

#endif // OW_HIDDEN_ITEM_MARKERS
