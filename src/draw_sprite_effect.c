#include "sprite_effect.h"
#include "entity_storage.h"

void drawSpriteEffect(SpriteEffect *sprite, u32 *table, u8 **cursor, u8 *limit) {
    TerrainFrameSet *sequence = sprite->sequence;
    s32 frame = sprite->frame;
    if (frame < sequence->count) {
        const QuadTexture *texture = sequence->frames[frame].texture;
        const s16 *position = entityHeaderFromPayload(sprite)->position;
        s32 x, y, z;
        s16 center[3];
        s16 *out;
        x = entityHeaderFromPayload(sprite)->position[0];
        y = position[1];
        z = position[2];
        out = center;
        center[0] = x;
        out[1] = y;
        out[2] = z;
        center[1] -= sprite->height / 2;
        drawBillboardQuad(out, sprite->width, sprite->height, 0x303030, texture, table, cursor, 1, limit);
    }
}
