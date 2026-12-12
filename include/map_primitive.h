#ifndef TM3_MAP_PRIMITIVE_H
#define TM3_MAP_PRIMITIVE_H

#include "textured_quad.h"

typedef struct {
    MapVertex vertices[4];
    GpuColorCommand color;
    const QuadTexture *texture;
} FlatMapPrimitive;

typedef struct {
    MapVertex vertices[4];
    GpuColorCommand colors[4];
    const QuadTexture *texture;
} GouraudMapPrimitive;

extern GouraudMapPrimitive *mapGouraudPrimitives;

void drawGouraudMapPrimitives(const GouraudMapPrimitive *primitives, s32 count, u32 *table, u8 **cursor, u8 *limit);
void drawFlatMapPrimitives(const FlatMapPrimitive *primitives, s32 count, u32 *table, u8 **cursor, u8 *limit);

#endif
