#ifndef TM3_GOURAUD_PACKET_H
#define TM3_GOURAUD_PACKET_H

#include "gpu_tag.h"

enum { GOURAUD_TRIANGLE_COMMAND = 0x30, GOURAUD_QUAD_COMMAND = 0x38 };

typedef struct {
    u32 color;
    union {
        struct { s16 x, y; } xy;
        u32 word;
    } screen;
} ColorVertex;

typedef struct {
    GpuTag tag;
    ColorVertex vertex[3];
} GouraudTriangle;

typedef struct {
    GpuTag tag;
    ColorVertex vertex[4];
} GouraudQuad;

/* A packet stream can mix triangles (three vertices) and quads (four). */
typedef struct {
    u32 tag;
    ColorVertex vertex[0];
} GouraudPacket;

#endif
