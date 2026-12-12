#include "game_random.h"
#include "effect_spawn_callbacks.h"
#include "entity_dispatch.h"


static inline s32 atLeast(s32 value, s32 minimum) {
    s32 difference = (u32)value - minimum;
    return (u32)value - (difference & (difference >> 31));
}

/*
 * Spawn one effect near a point. It starts within a spread that grows with
 * the size (at least 32 units, the same offset on x and z and a quarter of it
 * on y) and moves straight up at a random speed that also grows with the size.
 */
void spawnScatteredRisingParticle(const EffectPosition *origin, s32 size) {
    EffectPosition velocity, position;
    EffectPosition *speedVector, *point;
    s32 speed, spread, random, offset, verticalOffset;
    s32 x, y, z, spawnX;
    /* Retail reserves room for a third position that is never used. */
    EffectPosition unused;

    speed = atLeast((u32)size * 4, 128);
    spread = atLeast(size / 2, 32);
    random = nextGameRandom();
    velocity.x = 0;
    speedVector = &velocity;
    speedVector->z = 0;
    speedVector->y = (u32)(random % (speed >> 1)) - speed;
    random = nextGameRandom();
    offset = random % spread - spread / 2;
    point = &position;
    x = origin->x;
    y = origin->y;
    spawnX = x + offset;
    verticalOffset = offset / 4;
    z = origin->z;
    position.x = spawnX;
    point->y = y + verticalOffset;
    point->z = z + offset;
    spawnEntity(ENTITY_BURST_PARTICLE, 5, point, speedVector, size, 0, -2, 30);
}
