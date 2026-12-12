#include "psyq_matrix.h"
#include "ordering_table.h"
#include "effect_matrix.h"
#include "tile_map.h"
#include "gpu_tag.h"
#include "gpu_draw_mode.h"
#include "identity_rotation.h"

typedef struct {
    GpuTag tag;
    union {
        u32 color;
        struct { u8 red, green, blue, code; } bytes;
    } command;
    s32 screen[4];
} QuadPacket;

void drawFlatBillboardQuad(MapVertex *position, s32 width, s32 height, u32 color,
                   u32 *orderingTable, u8 **cursor, u8 *limit) {
    MapVertex vertices[4];
    EffectMatrix matrix;
    s32 flags, cue, depth;

    if ((u32)*cursor + sizeof(QuadPacket) + sizeof(DrawModePacket) >= (u32)limit) return;
    PushMatrix();
    RotTrans(position, (GteVector *)matrix.transform.t, &flags);
    vertices[0].x = vertices[2].x = (s32)(0u - width) / 2;
    vertices[1].x = vertices[3].x = width / 2;
    vertices[0].y = vertices[1].y = (s32)(0u - height) / 2;
    vertices[2].y = vertices[3].y = height / 2;
    vertices[0].z = vertices[1].z = vertices[2].z = vertices[3].z = 0;
    SET_IDENTITY_ROTATION(&matrix);
    SetRotMatrix(&matrix.transform);
    SetTransMatrix(&matrix.transform);

    depth = RotTransPers4(vertices, vertices + 1, vertices + 2, vertices + 3,
                          &((QuadPacket *)*cursor)->screen[0], &((QuadPacket *)*cursor)->screen[1],
                          &((QuadPacket *)*cursor)->screen[2], &((QuadPacket *)*cursor)->screen[3],
                          &cue, &flags);
    if (depth >= 9) {
        s32 difference = 96u - depth;
        depth = 0u - (difference & (difference >> 31));
        if (depth >= orderingTableBucketCount) depth = orderingTableBucketCount - 1;
        ((QuadPacket *)*cursor)->command.color = color;
        ((QuadPacket *)*cursor)->tag.length = 5;
        ((QuadPacket *)*cursor)->command.bytes.code = 0x28;
        gpuLinkPacket((GpuTag *)&orderingTable[depth], &((QuadPacket *)*cursor)->tag);
        *cursor += sizeof(QuadPacket);
    }
    PopMatrix();
}
