#include "psyq_matrix.h"
#include "ordering_table.h"
#include "particle_effect.h"
#include "gpu_tag.h"

typedef TransformAxis Vertex;

typedef struct {
    GpuTag tag;
    union {
        u32 color;
        struct { u8 red, green, blue, code; } bytes;
    } command;
    s32 screen[3];
} FlatTriangle;

static inline ParticleEffect *particleEffect(struct Entity *entity) {
    return (ParticleEffect *)entity;
}

void drawParticleTriangles(struct Entity *entity, u32 *orderingTable, u8 **cursor,
                           u8 *limit, Matrix *view) {
    Vertex a, b, c;
    Matrix transform;
    s32 cue, flags;
    s32 i;

    if ((u32)*cursor + 12 * sizeof(FlatTriangle) >= (u32)limit)
        return;

    PushMatrix();

    for (i = 0; i < 12; i++) {
        s32 depth;
        s32 low = -(s32)particleEffect(entity)->size / 2;
        s32 high;

        b.y = low;
        a.y = low;
        c.x = low;
        a.x = low;
        high = particleEffect(entity)->size / 2;
        c.z = 0;
        b.z = 0;
        a.z = 0;
        c.y = high;
        b.x = high;

        CompMatrix(view, &particleEffect(entity)->particles[i].matrix.transform, &transform);
        SetRotMatrix(&transform);
        SetTransMatrix(&transform);
        depth = RotTransPers3(&a, &b, &c, &((FlatTriangle *)*cursor)->screen[0],
                              &((FlatTriangle *)*cursor)->screen[1],
                              &((FlatTriangle *)*cursor)->screen[2], &cue, &flags);
        if (depth >= 21 && depth < orderingTableBucketCount) {
            GpuTag *head = (GpuTag *)((depth * sizeof(u32)) + (u32)orderingTable);
            ((FlatTriangle *)*cursor)->command.color = particleEffect(entity)->color;
            ((FlatTriangle *)*cursor)->tag.length = 4;
            ((FlatTriangle *)*cursor)->command.bytes.code = 0x20;
            gpuLinkPacket(head, &((FlatTriangle *)*cursor)->tag);
            *cursor += sizeof(FlatTriangle);
        }
    }
    PopMatrix();
}
