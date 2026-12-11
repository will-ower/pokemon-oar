#include "global.h"
#include "event_object_movement.h"
#include "field_effect.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "random.h"
#include "sprite.h"
#include "task.h"
#include "constants/event_objects.h"
#include "constants/field_effects.h"
#include "constants/maps.h"
#include "constants/species.h"

// Declared here rather than by including data/field_effects/field_effect_object_template_pointers.h,
// which defines these in the single translation unit that owns the field effects.
extern const struct SpriteTemplate *const gFieldEffectObjectTemplatePointers[];
extern const struct SpritePalette gSpritePalette_SmallSparkle;

// The summit's night sky is one flat black metatile. Rather than paint a second,
// animated star tile, every tile painted with it has a chance to twinkle, so the
// stars are never in the same place twice.
#define NIGHT_SKY_METATILE 0x29C

#define SPARKLE_INTERVAL    12 // frames between attempts
#define SPARKLE_TRIES       16 // samples per attempt; most of the screen is cave floor
#define SPARKLE_SUBPRIORITY 82
#define SPARKLE_PRIORITY     0 // the sky's top bg layer covers priority-2 object sprites

static void SpawnSparkleAt(s32 x, s32 y)
{
    s16 screenX = x;
    s16 screenY = y;
    u8 spriteId;

    // The map coords have to go through the engine's own conversion: gSaveBlock1Ptr->pos is
    // the camera's top-left tile, seven tiles up and left of the player, so offsetting from
    // the player's sprite with that base put every twinkle seven tiles down-right of the sky
    // tile it came from - on the rock instead of the black. It is only spawned while the
    // player stands still, which is what stops it sliding as the camera moves.
    if (IndexOfSpritePaletteTag(FLDEFF_PAL_TAG_SMALL_SPARKLE) == 0xFF)
        LoadSpritePalette(&gSpritePalette_SmallSparkle);

    SetSpritePosToOffsetMapCoords(&screenX, &screenY, 8, 8);

    spriteId = CreateSpriteAtEndUnchecked(gFieldEffectObjectTemplatePointers[FLDEFFOBJ_SMALL_SPARKLE],
        screenX, screenY, SPARKLE_SUBPRIORITY);
    if (spriteId == MAX_SPRITES)
        return;

    gSprites[spriteId].oam.priority = SPARKLE_PRIORITY;
    // Pin the twinkle to the map tile it was sampled from. Without this the sprite keeps the
    // screen position it was born at, so the moment the player walks the camera slides the
    // sky past it and a star spawned on the black ends up sitting on the rock.
    gSprites[spriteId].coordOffsetEnabled = TRUE;
}

static void Task_NightSkySparkles(u8 taskId)
{
    const struct MapLayout *layout = gMapHeader.mapLayout;
    struct Sprite *player = &gSprites[gPlayerAvatar.spriteId];
    s32 x, y;
    u32 i;

    if (gSaveBlock1Ptr->location.mapGroup != MAP_GROUP(MAP_METEOR_FALLS_SUMMIT)
     || gSaveBlock1Ptr->location.mapNum != MAP_NUM(MAP_METEOR_FALLS_SUMMIT))
    {
        DestroyTask(taskId);
        return;
    }

    if (player->x != gTasks[taskId].data[1] || player->y != gTasks[taskId].data[2])
    {
        gTasks[taskId].data[1] = player->x;
        gTasks[taskId].data[2] = player->y;
        gTasks[taskId].data[0] = 0;
        return;
    }

    if (++gTasks[taskId].data[0] < SPARKLE_INTERVAL)
        return;

    gTasks[taskId].data[0] = 0;

    // Sample the whole visible window, not a box around the player. The sky fills the
    // top of the screen, so a box sized around the player kept every twinkle in one
    // clump beside them and left the rest of the black empty.
    for (i = 0; i < SPARKLE_TRIES; i++)
    {
        x = gSaveBlock1Ptr->pos.x + (Random() % (MAP_OFFSET_W + 2)) - 1;
        y = gSaveBlock1Ptr->pos.y + (Random() % (MAP_OFFSET_H + 2)) - 1;

        if (x < 0 || y < 0 || x >= layout->width || y >= layout->height)
            continue;
        if (MapGridGetMetatileIdAt(x, y) != NIGHT_SKY_METATILE)
            continue;

        SpawnSparkleAt(x, y);
        return;
    }
}

void StartNightSkySparkles(void)
{
    if (FindTaskIdByFunc(Task_NightSkySparkles) != TASK_NONE)
        return;

    CreateTask(Task_NightSkySparkles, 5);
}
