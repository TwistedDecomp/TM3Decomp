#include "psyq_matrix.h"
#include "battle_state.h"
#include "ordering_table.h"
#include "tile_map.h"
#include "gpu_tag.h"
#include "gpu_draw_mode.h"

typedef struct {
    GpuTag tag;
    struct {
        union { u32 color; struct { u8 red, green, blue, code; } bytes; } command;
        s32 screen;
    } vertex[4];
} GouraudQuad;

void drawGouraudQuad(MapVertex *corners, const u32 *color,
                   u32 *orderingTable, u8 **cursor, s32 blend, u8 *limit, s32 bias) {
    s32 interpolation, flags, depth;

    if ((u32)*cursor + sizeof(GouraudQuad) + sizeof(DrawModePacket) >= (u32)limit) {
        return;
    }
    depth = RotTransPers4(&corners[0], &corners[1], &corners[2], &corners[3],
                          &((GouraudQuad *)*cursor)->vertex[0].screen, &((GouraudQuad *)*cursor)->vertex[1].screen,
                          &((GouraudQuad *)*cursor)->vertex[2].screen, &((GouraudQuad *)*cursor)->vertex[3].screen,
                          &interpolation, &flags);
    if (depth < 9) {
        return;
    }
    {
        /* Clamp the biased depth to zero using the signed difference. */
        s32 delta = (u32)bias - depth;
        depth = 0u - (delta & (delta >> 31));
    }
    if (depth >= orderingTableBucketCount) {
        depth = orderingTableBucketCount - 1;
    }

    ((GouraudQuad *)*cursor)->vertex[0].command.color = color[0];
    ((GouraudQuad *)*cursor)->vertex[1].command.color = color[1];
    ((GouraudQuad *)*cursor)->vertex[2].command.color = color[2];
    ((GouraudQuad *)*cursor)->vertex[3].command.color = color[3];
    ((GouraudQuad *)*cursor)->tag.length = 8;
    ((GouraudQuad *)*cursor)->vertex[0].command.bytes.code = 0x38;
    if (blend) {
        ((GouraudQuad *)*cursor)->vertex[0].command.bytes.code |= 2;
        gpuLinkPacket((GpuTag *)&orderingTable[depth], (GpuTag *)*cursor);
        *cursor += sizeof(GouraudQuad);
        SetDrawTPage((DrawModePacket *)*cursor, 0, gBattleState.options.drawDither, 0x20);
        gpuLinkPacket((GpuTag *)&orderingTable[depth], (GpuTag *)*cursor);
        *cursor += sizeof(DrawModePacket);
    } else {
        gpuLinkPacket((GpuTag *)&orderingTable[depth], (GpuTag *)*cursor);
        *cursor += sizeof(GouraudQuad);
    }
}
