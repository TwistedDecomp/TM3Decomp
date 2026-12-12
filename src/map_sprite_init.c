#include "tracked_sound.h"
#include "game_random.h"
#include "entity_spawn_args.h"
#include "tile_map.h"
#include "entity_storage.h"
#include "map_sprite.h"
#include "map_effect.h"
#include "map_sprite_spawn.h"


/*
 * Like the other two map-sprite initializers, this one has no return statement.
 * The entity dispatcher still tests the result, so it sees whatever the last
 * statement left in the return register: the address of the header position
 * written by setMapSpriteWorldPosition(). That is retail behavior.
 */
s32 initializeMapSprite(MapSprite *sprite, void *arguments) {
    const s32 *position;
    s32 size, variant, shade;

    position = NEXT_SPAWN_ARG(arguments, const s32 *);
    size = NEXT_SPAWN_ARG(arguments, s32);
    variant = NEXT_SPAWN_ARG(arguments, s32);
    setEffectPosition(&sprite->position, position[0], position[1], position[2]);
    shade = sampleMapShade(position[0], position[2]) * 17;
    sprite->appearance.bytes.red = shade;
    sprite->appearance.bytes.green = shade;
    sprite->appearance.bytes.blue = shade;
    sprite->width = size;
    if (sprite->width < 0x80)
        sprite->width = 0x80;
    sprite->height = size / 4;
    if (sprite->height < 0x200)
        sprite->height = 0x200;
    if (sprite->width > 0x300)
        sprite->width = 0x300;
    if (sprite->height > 0x500)
        sprite->height = 0x500;
    sprite->growth = size / 8 + 40;
    if (sprite->growth > 160)
        sprite->growth = 160;
    sprite->variant = variant;
    sprite->frame = nextGameRandom() % mapMaterials[sprite->variant].sprite.frameCount;
    if (mapMaterials[sprite->variant].sprite.frameCount >= 2) {
        sprite->ticks = mapMaterials[sprite->variant].sprite.frameDelay;
    } else {
        sprite->ticks = -1;
    }
    sprite->flip = nextGameRandom() % 2;
    setMapSpriteFrame(sprite);

    {
        MapEffectEntry *material = spriteEffectEntry(sprite->variant);
        s32 count = material->spriteSoundCount;
        if (count > 0) {
            s32 first = material->firstSpriteSound;
            s32 offset = nextGameRandom() % count;
            spawnEntity(ENTITY_TRACKED_SOUND, first + offset,
                        SOUND_WITH_POSITION, position[0], position[1], position[2]);
        }
    }
    setMapSpriteWorldPosition(sprite, position);
}
