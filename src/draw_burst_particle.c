#include "burst_particle.h"


void drawBurstParticle(BurstParticle *burst, u32 *table, u8 **cursor, u8 *limit) {
    TerrainFrameSet *sequence = burst->sequence;
    s32 frame = burst->color.channels.frame;

    if (frame < sequence->count) {
        const QuadTexture *texture = sequence->frames[frame].texture;
        drawBillboardQuad(&burst->position, burst->width, burst->height, burst->color.word,
                      texture, table, cursor, 1, limit);
    }
}
