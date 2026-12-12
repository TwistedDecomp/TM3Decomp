#ifndef TM3_MAP_COLLISION_H
#define TM3_MAP_COLLISION_H

#include "tile_map.h"

typedef struct {
    s32 start[3], delta[3];
} MapSegment;

typedef struct {
    s16 x, y, z;
    union {
        s16 vertexCount;      /* vertices[0] */
        s16 materialIndex;    /* vertices[1] */
        s16 mapEntryIndex;    /* vertices[2] */
        s16 collisionEnabled; /* edges[0] */
        s16 raw;              /* Bounds and camera faces initialize vertices[3] to -1. */
    } attribute;
} MapCollisionVector;

typedef struct {
    s32 normal[3];
    MapCollisionVector vertices[4];
    MapCollisionVector edges[4];
} MapCollisionFace;

typedef struct {
    s32 position[3];
    s16 normal[3], padding;
    s32 material, entryIndex;
    MapCollisionFace *face;
} MapCollisionHit;

typedef struct {
    MapCollisionFace *faces;
    s32 faceCount;
    s16 *indices;
    s32 indexCount;
} MapCollisionTable;
extern MapCollisionTable mapCollisionTable;

/* Vertical traces end at +0x4000, also the returned height on a miss. */
s32 traceMapGroundHeight(s32 x, s32 startY, s32 z);
s32 findMapGroundHeight(s32 x, s32 z);

/* Each endpoint starts with three aligned signed halfwords. Callers pass
   both six-byte positions and eight-byte padded vertices. */
s32 traceMapSegment(const void *start, const void *end, s32 mode, MapCollisionHit *out);
/*
 * Front-face directed segment vs convex map-face intersection (0x800138A0,
 * asm/func_800138A0.s; retail alias func_800138A0 preserved in ld_placements.txt).
 * Returns -1 on back-face/parallel/zero-length (dot(delta, normal) >= 0), out of
 * segment bounds (numerator > 0 or numerator < denominator), or outside any edge
 * (dot((end - v) x (start - v), edge) < 0); otherwise returns truncated Q12
 * fraction in [0..4096] (accepting exact endpoints t=0/t=4096, edges, and vertices).
 */
s32 intersectSegmentWithFace(const MapCollisionFace *face, const MapSegment *segment);
s32 projectSegmentOntoFace(const MapCollisionFace *face, const MapSegment *segment, s32 mode, s32 *out);

#endif
