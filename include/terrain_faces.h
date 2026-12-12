#ifndef TM3_TERRAIN_FACES_H
#define TM3_TERRAIN_FACES_H

#include "textured_quad.h"

typedef struct {
    u8 u, v;
} QuadUV;

typedef union {
    QuadTexture packed;
    struct {
        QuadUV first;
        u16 clut;
        QuadUV second;
        u16 page;
        QuadUV third, fourth;
    } corners;
} TerrainFaceTexture;

typedef struct {
    MapPolygon polygon;
    union {
        u32 otherColors[3];
        struct {
            u8 rgb1[3], depthBias;
            u8 rgb2[3], doubleSided;
            u8 rgb3[3], enabled;
        } flags;
    } shading;
    const TerrainFaceTexture *texture;
} GouraudMapQuad;

typedef struct {
    MapPolygon polygon;
    u8 depthBias, doubleSided, enabled, pad;
    const TerrainFaceTexture *texture;
} FlatMapQuad;

u32 *subdivideGouraudMapQuad(const GouraudMapQuad *face, const MapVertex *vertices, u32 *packet, u32 *head);
u32 *subdivideFlatMapQuad(const FlatMapQuad *face, const MapVertex *vertices, u32 *packet, u32 *head);

#endif
