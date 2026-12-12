#include "field_offset.h"
#include "animated_effect.h"
#include "entity_storage.h"

void drawAnimatedEffect(AnimatedEffect *effect, u32 *table, u8 **cursor, u8 *limit) {
    s16 midpoint[3];
    const QuadTexture *texture = effect->sequence->frames[effect->frame].texture;
    s16 *out = midpoint;
    s16 *position = entityHeaderFromPayload(effect)->position;
    s32 x = position[0], y = position[1], z = position[2];

    out[0] = x;
    out[1] = y;
    out[2] = z;
    /* PsyQ schedules these byte-offset height loads after each origin is ready. */
    drawBillboardQuad(out, effect->width, READ_FIELD(effect, AnimatedEffect, height), 0x404040, texture,
                      table, cursor, 1, limit);
    drawBillboardQuad(&effect->current, effect->width, READ_FIELD(effect, AnimatedEffect, height), 0x404040, texture,
                      table, cursor, 1, limit);
}
