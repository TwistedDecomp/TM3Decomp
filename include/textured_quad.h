#ifndef TM3_TEXTURED_QUAD_H
#define TM3_TEXTURED_QUAD_H

#include "tile_map.h"
#include "gpu_tag.h"

typedef union {
    u32 word;
    struct { u16 uv, page; } halves;
    struct { u8 u, v; u16 page; } bytes;
} TextureWord;

typedef union {
    u32 color;
    struct { u8 red, green, blue, code; } bytes;
} TexturedPacketCommand;

typedef struct {
    s32 screen;
    TextureWord texture;
} TexturedPacketVertex;

typedef struct {
    GpuTag tag;
    TexturedPacketCommand command;
    TexturedPacketVertex vertex[3];
} TexturedTriangle;

typedef struct {
    GpuTag tag;
    TexturedPacketCommand command;
    TexturedPacketVertex vertex[4];
} TexturedQuad;

typedef struct {
    GpuColorCommand command;
    s32 screen;
    TextureWord texture;
} GouraudTexturedVertex;

typedef struct {
    GpuTag tag;
    GouraudTexturedVertex vertex[3];
} GouraudTexturedTriangle;

typedef struct {
    GpuTag tag;
    GouraudTexturedVertex vertex[4];
} GouraudTexturedQuad;

typedef struct {
    u32 uv0Clut, uv1Page;
    u16 uv2, uv3;
} QuadTexture;

void drawBillboardQuad(void *origin, s32 width, s32 height, u32 color, const QuadTexture *texture,
                       u32 *orderingTable, u8 **cursor, s32 blend, u8 *limit);
void drawTexturedQuad(MapVertex *corners, u32 color, const QuadTexture *texture,
                      u32 *orderingTable, u8 **cursor, s32 blend, u8 *limit, s32 bias);

#endif
