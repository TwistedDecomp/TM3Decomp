#include "psyq_matrix.h"
#include "battle_state.h"
#include "ordering_table.h"
#include "animated_effect.h"
#include "gpu_tag.h"
#include "gpu_draw_mode.h"

typedef struct {
    GpuTag tag;
    union {
        u32 color;
        struct { u8 red, green, blue, code; } bytes;
    } command;
    s32 screen[4];
} QuadPacket;

void drawFlatQuad(EffectOffset *vertices, u32 color, u32 *orderingTable, u8 **cursor,
                   s32 blend, u8 *limit, s32 depthBias) {
    s32 cue, flags, depth, difference;

    if ((u32)*cursor + sizeof(QuadPacket) + sizeof(DrawModePacket) >= (u32)limit)
        return;

    depth = RotTransPers4((const TransformAxis *)vertices, (const TransformAxis *)(vertices + 1), (const TransformAxis *)(vertices + 2), (const TransformAxis *)(vertices + 3),
                          &((QuadPacket *)*cursor)->screen[0], &((QuadPacket *)*cursor)->screen[1],
                          &((QuadPacket *)*cursor)->screen[2], &((QuadPacket *)*cursor)->screen[3],
                          &cue, &flags);
    if (depth < 9)
        return;
    difference = (u32)depthBias - depth;
    depth = 0u - (difference & (difference >> 31));
    if (depth >= orderingTableBucketCount)
        depth = orderingTableBucketCount - 1;

    ((QuadPacket *)*cursor)->command.color = color;
    ((QuadPacket *)*cursor)->tag.length = 5;
    ((QuadPacket *)*cursor)->command.bytes.code = 0x28;
    if (blend) {
        ((QuadPacket *)*cursor)->command.bytes.code |= 2;
        gpuLinkPacket((GpuTag *)&orderingTable[depth], &((QuadPacket *)*cursor)->tag);
        *cursor += sizeof(QuadPacket);
        if (blend == 4) {
            SetDrawTPage((DrawModePacket *)*cursor, 0, gBattleState.options.drawDither, 0);
        } else {
            SetDrawTPage((DrawModePacket *)*cursor, 0, gBattleState.options.drawDither, (blend & 3) << 5);
        }
        gpuLinkPacket((GpuTag *)&orderingTable[depth], (GpuTag *)*cursor);
        *cursor += sizeof(DrawModePacket);
    } else {
        gpuLinkPacket((GpuTag *)&orderingTable[depth], &((QuadPacket *)*cursor)->tag);
        *cursor += sizeof(QuadPacket);
    }
}
