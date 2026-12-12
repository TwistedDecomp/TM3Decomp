#include "ordering_table.h"
#include "gpu_tag.h"
#include "entity_storage.h"
#include "model_parts.h"

extern s32 RotTransPers(void *vertex, void *screen, void *depthCue, s32 *flags);

static inline GouraudLine *lineAt(u8 **cursor) {
    return (GouraudLine *)*cursor;
}

void drawProjectedLine(struct Entity *entity, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view) {
    ModelVertex *vertices = (ModelVertex *)entity;
    s32 depthCue, flags;
    s32 firstDepth, secondDepth;
    s32 depth, buckets;
    GouraudLine *line = lineAt(cursor);
    GpuTag *bucket;

    if ((u8 *)(line + 1) >= limit) {
        return;
    }
    firstDepth = RotTransPers(&vertices[1], &line->screen0, &depthCue, &flags);
    if (firstDepth <= 0) {
        return;
    }
    secondDepth = RotTransPers(vertices, &lineAt(cursor)->screen1, &depthCue, &flags);
    if (secondDepth <= 0) {
        return;
    }
    depth = (firstDepth + secondDepth) / 2;
    buckets = orderingTableBucketCount;
    if (depth >= buckets) {
        depth = buckets - 1;
    }
    lineAt(cursor)->tag.length = 4;
    lineAt(cursor)->code = 0x50;
    lineAt(cursor)->code &= ~2;
    lineAt(cursor)->red0 = 255;
    lineAt(cursor)->green0 = 255;
    lineAt(cursor)->blue0 = 0;
    lineAt(cursor)->red1 = 255;
    lineAt(cursor)->green1 = 0;
    lineAt(cursor)->blue1 = 0;
    bucket = (GpuTag *)(depth * sizeof(*bucket) + (u32)orderingTable);
    lineAt(cursor)->tag.address = bucket->address;
    bucket->address = (u32)*cursor;
    *cursor += sizeof(GouraudLine);
}
