#include "entity_spawn.h"
#include "sprite_effect.h"
#include "effect_spawn_callbacks.h"
#include "entity_storage.h"

void updateSpriteEffect(SpriteEffect *effect) {
    EffectPosition position;
    const s16 *headerPosition = entityHeaderFromPayload(effect)->position;
    EffectPosition *out = &position;
    s32 x = headerPosition[0], y = headerPosition[1], z = headerPosition[2];

    position.x = x;
    out->y = y;
    out->z = z;
    if ((effect->ticks & effect->flags) == 0)
        spawnScatteredRisingParticle(out, effect->width);

    if (effect->frameTicks >= 2) {
        if (++effect->frame >= effect->sequence->count)
            effect->frame = 0;
        effect->frameTicks = 0;
    }
    effect->frameTicks++;
    if (effect->ticks >= 30 && effect->duration != 255) {
        effect->ticks = 0;
        if (++effect->elapsed >= effect->duration)
            requestEntityRemoval(effect);
    }
    effect->ticks++;
}
