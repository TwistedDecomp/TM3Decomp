#include "effect_spawn_callbacks.h"
#include "entity_spawn.h"
#include "gte_trig_tables.h"


static inline s32 radialOffset(s32 component, s32 radius) {
    s32 rounded = (u32)component * radius + 0x800;
    return rounded >> 12;
}

void spawnRadialBurst(const EffectPosition *origin, s32 particleMode, s32 size, s8 duration,
                   s32 count, s32 particleSize, s32 variant, const EffectPosition *velocity,
                   s32 soundVolume) {
    EffectPosition position;
    SpriteEffectParameters spawn;
    s32 angle = 0;
    s32 radius = 0;
    s32 i;

    spawn.kind = ENTITY_SPRITE_EFFECT;
    spawn.field1 = 0;
    spawn.size = size;
    spawn.position.x = origin->x;
    spawn.position.y = origin->y;
    spawn.position.z = origin->z;
    spawn.recordSize = sizeof(spawn);
    spawn.sequence = 3;
    spawn.height = (s32)((u32)size * 3) / 2;
    spawn.duration = duration;
    spawn.width = size;
    spawn.flags = 1;

    for (i = 0; i < count; i++) {
        s32 magnitude, sign, zOffset, z;
        spawnEntity(ENTITY_SPRITE_EFFECT, &spawn);
        sign = angle >> 31;
        magnitude = (angle ^ sign) - sign;
        spawn.position.x = origin->x + radialOffset(rcossin_tbl[magnitude].part.cosine, radius);
        z = origin->z;
        if (angle >= 0) {
            zOffset = radialOffset(-rcossin_tbl[angle].part.sine, radius);
        } else {
            zOffset = radialOffset(rcossin_tbl[-angle].part.sine, radius);
        }
        spawn.position.z = z + zOffset;
        angle += 0x400;
        radius += 200;
    }
    setEffectPosition(&position, origin->x, origin->y, origin->z);
    spawnEntity(ENTITY_BURST_PARTICLE, particleMode, &position, velocity, particleSize, variant, soundVolume, 12);
}
