#include "gte_vector.h"
#include "game_random.h"
#include "entity_spawn_args.h"
#include "tile_map.h"
#include "moving_map_sprite.h"
#include "entity_storage.h"
#include "vector_projection.h"

#include "map_effect.h"
#include "map_sprite_spawn.h"

/*
 * Like the other two map-sprite initializers, this one has no return statement.
 * The entity dispatcher still tests the result, so it sees whatever the last
 * statement left in the return register: the address of the header position
 * written by setMapSpriteWorldPosition(). That is retail behavior.
 */
s32 initializeMovingMapSprite(MovingMapSprite *sprite, void *arguments) {
    const s32 *position;
    const s32 *direction;
    s32 sequence, length, shade;
    Vec3s *velocity;

    position = NEXT_SPAWN_ARG(arguments, const s32 *);
    direction = NEXT_SPAWN_ARG(arguments, const s32 *);
    sequence = NEXT_SPAWN_ARG(arguments, s32);
    velocity = (Vec3s *)&sprite->velocity;
    setEffectPosition(&sprite->position, position[0], position[1], position[2]);
    scaleVec32To16(&velocity->x, direction, 0x2222, 18);
    scaleVec16To16(&velocity->x, &velocity->x, 0x555, 12);
    sprite->variant = sequence;
    length = gteVecLength(direction);
    sprite->width = length / 16;
    sprite->height = length / 32;
    sprite->growing = 1;
    sprite->frame = nextGameRandom() % mapMaterials[sprite->variant].movingSprite.frameCount;
    if (mapMaterials[sprite->variant].movingSprite.frameCount >= 2) {
        sprite->ticks = mapMaterials[sprite->variant].movingSprite.frameDelay;
    } else {
        sprite->ticks = -1;
    }
    sprite->flip = nextGameRandom() % 2;
    setMovingMapSpriteFrame(sprite);
    sprite->appearance.bytes.command = 0x2C;
    if (!mapMaterials[sprite->variant].mode) {
        sprite->appearance.bytes.command = 0x2E;
    }
    shade = sampleMapShade(position[0], position[2]) * 17;
    sprite->appearance.bytes.red = shade;
    sprite->appearance.bytes.green = shade;
    sprite->appearance.bytes.blue = shade;
    setMapSpriteWorldPosition(sprite, position);
}
