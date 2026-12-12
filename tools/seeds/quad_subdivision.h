#ifndef TM3_QUAD_SUBDIVISION_H
#define TM3_QUAD_SUBDIVISION_H

#include "gte_macros.h"
#include "terrain_faces.h"
#include "model_projection.h"

void subdivideMapQuad(const MapPolygon *quad, const MapVertex *vertices, MapVertex *points);
u32 *emitSubdividedMapQuad(u8 *points, const TerrainFaceTexture *texture,
                           const MapPolygon *face, u32 *packet, u32 *head, s32 gouraud);

static inline void projectSubdividedMapQuad(const MapPolygon *quad, const MapVertex *vertices,
                                            s32 stride) {
    MapVertex *midpoints = (MapVertex *)0x1F8002AC;
    const s32 *corners = (const s32 *)0x1F800000;
    u8 *points = (u8 *)0x1F8002D4;
    s32 i;

    subdivideMapQuad(quad, vertices, midpoints);
    gte_ldv3_contiguous(midpoints);
    gte_rtpt();
    gte_stsxy0(points + 4 * stride);
    gte_stsxy1(points + 5 * stride);
    gte_stsxy2(points + 6 * stride);

    /* RTPT retains V2 (midpoints[2]) as its third input for the second projection. */
    gte_ldv2_contiguous(midpoints + 3);
    gte_rtpt();
    for (i = 0; i < 4; i++)
        *(s32 *)(points + i * stride) = corners[quad->vertex[i]];
    gte_stsxy0(points + 7 * stride);
    gte_stsxy1(points + 8 * stride);
}

#endif
