#include "gte_vector.h"
#include "game_random.h"
#include "entity_spawn_args.h"
#include "tile_map.h"
#include "falling_map_sprite.h"
#include "entity_storage.h"
#include "map_effect.h"
#include "map_sprite_spawn.h"
#include "vector_projection.h"

static inline void setDimension(s16 *out, s32 length) {
    s32 jitter = nextGameRandom();
    *out = ((s32)((u32)length * 64 + 0x800) >> 12) + jitter % 16 - 8;
    if (*out < 16)
        *out = 16;
    else if (*out > 32)
        *out = 32;
}

/*
 * Like the other two map-sprite initializers, this one has no return statement.
 * The entity dispatcher still tests the result, so it sees whatever the last
 * statement left in the return register: the address of the header position
 * written by setMapSpriteWorldPosition(). That is retail behavior.
 */
s32 initializeFallingMapSprite(FallingMapSprite *sprite, void *arguments) {
    const s32 *position;
    const s32 *direction;
    s32 variant;
    Vec3s *velocity;
    s32 length, speed, shade;

    position = NEXT_SPAWN_ARG(arguments, const s32 *);
    direction = NEXT_SPAWN_ARG(arguments, const s32 *);
    variant = NEXT_SPAWN_ARG(arguments, s32);
    sprite->variant = variant;
    sprite->frame = nextGameRandom() % mapMaterials[sprite->variant].fallingSprite.frameCount;
    if (mapMaterials[sprite->variant].fallingSprite.frameCount >= 2) {
        sprite->ticks = mapMaterials[sprite->variant].fallingSprite.frameDelay;
    } else {
        sprite->ticks = -1;
    }
    sprite->flip = nextGameRandom() % 2;
    setFallingMapSpriteFrame(sprite);
    setEffectPosition(&sprite->position, position[0], position[1], position[2]);
    velocity = (Vec3s *)&sprite->velocity;
    scaleVec32To16(&velocity->x, direction, 0x2222, 18);
    scaleVec16To16(&velocity->x, &velocity->x, 0x800, 12);
    length = gteVecLength(direction);
    speed = (s32)((u32)length * 1365 + 0x800) >> 12;
    sprite->velocity.y = -((s32)((u32)speed * 136 + 0x800) >> 12);
    if (sprite->velocity.y < -24)
        sprite->velocity.y = -24;
    setDimension(&sprite->width, length);
    setDimension(&sprite->height, length);
    sprite->appearance.bytes.command = 0x2C;
    shade = sampleMapShade(position[0], position[2]) * 17;
    sprite->appearance.bytes.red = shade;
    sprite->appearance.bytes.green = shade;
    sprite->appearance.bytes.blue = shade;
    setMapSpriteWorldPosition(sprite, position);
}
