#include "map_collision.h"
#include "rounded_multiply.h"

TileMap *activeTileMap;

typedef struct {
    s32 x, y, z;
} MapHitPosition;

typedef struct {
    s16 x, y, z;
} MapHitNormal;

typedef struct {
    u32 fraction;
    MapCollisionHit hit;
} NearestMapHit;

static inline const s16 *pointCoordinate(const void *point, u32 axis) {
    const u8 *bytes = point;
    return (const s16 *)(bytes + axis * sizeof(s16));
}

static inline void makeSegment(MapSegment *segment, const void *start, const void *end) {
    {
        s32 *base = segment->start;
        s32 sx = *pointCoordinate(start, 0);
        s32 sy = *pointCoordinate(start, 1);
        s32 sz = *pointCoordinate(start, 2);
        base[0] = sx;
        base[1] = sy;
        base[2] = sz;
    }
    {
        s32 *delta = segment->delta;
        s32 ex = *pointCoordinate(end, 0);
        s32 ey = *pointCoordinate(end, 1);
        s32 ez = *pointCoordinate(end, 2);
        ex -= *pointCoordinate(start, 0);
        ey -= *pointCoordinate(start, 1);
        ez -= *pointCoordinate(start, 2);
        delta[0] = ex;
        delta[1] = ey;
        delta[2] = ez;
    }
}

#define COPY_VEC3(dst, src) { \
    s32 *outVec = (dst); \
    const s32 *inVec = (src); \
    s32 vx = inVec[0], vy = inVec[1], vz = inVec[2]; \
    outVec[0] = vx; \
    outVec[1] = vy; \
    outVec[2] = vz; \
}

#define SET_DEFAULT_HIT(hit, seg) { \
    { \
        MapHitPosition *pos = (MapHitPosition *)(hit)->position; \
        s32 sx = (seg)->start[0]; \
        s32 sy = (seg)->start[1]; \
        s32 sz = (seg)->start[2]; \
        pos->x = sx << 12; \
        pos->y = sy << 12; \
        pos->z = sz << 12; \
    } \
    { \
        MapHitNormal *norm = (MapHitNormal *)(hit)->normal; \
        norm->x = 0; \
        norm->y = 0; \
        norm->z = 0; \
    } \
    (hit)->material = activeTileMap->materialCount - 1; \
    (hit)->entryIndex = -1; \
}

#define GRID_COORD(c) (((s16)(c) >> 10) + 32)

s32 traceMapSegment(const void *start, const void *end, s32 mode, MapCollisionHit *out) {
    MapSegment segment;
    s32 position[3];
    NearestMapHit nearest;
    s32 x, z, i;
    s32 firstX, lastX, firstZ, lastZ, xStep, zStep;
    s32 found = 0;

    nearest.fraction = -1;
    makeSegment(&segment, start, end);
    lastX = GRID_COORD(*pointCoordinate(end, 0));
    lastZ = GRID_COORD(*pointCoordinate(end, 2));
    firstX = GRID_COORD(*pointCoordinate(start, 0));
    firstZ = GRID_COORD(*pointCoordinate(start, 2));
    xStep = lastX < firstX ? -1 : 1;
    zStep = lastZ < firstZ ? -1 : 1;
    lastX += xStep;
    lastZ += zStep;
    for (x = firstX; x != lastX; x += xStep) {
        for (z = firstZ; z != lastZ; z += zStep) {
            MapTile *tile;
            const s16 *faceIndex;
            u16 cell;
            if ((u32)x >= 64 || z < 0 || z >= 64 || (cell = activeTileMap->grid[z][x]) == 0xFFFF) {
                if (x == lastX - xStep && z == lastZ - zStep && !found) {
                    found = 1;
                    SET_DEFAULT_HIT(&nearest.hit, &segment);
                }
                continue;
            }
            tile = &activeTileMap->tiles[cell];
            faceIndex = &mapCollisionTable.indices[tile->firstCollisionIndex];
            for (i = 0; i < tile->collisionFaceCount; i++, faceIndex++) {
                s32 index = *faceIndex;
                MapCollisionFace *face = &mapCollisionTable.faces[index];
                s32 fraction;
                if (!face->edges[0].attribute.collisionEnabled)
                    continue;
                fraction = projectSegmentOntoFace(face, &segment, mode, position);
                if (fraction < 0 || (u32)fraction >= nearest.fraction)
                    continue;
                nearest.fraction = fraction;
                COPY_VEC3(nearest.hit.position, position);
                nearest.hit.face = face;
                normalizeVec32To16(face->normal, nearest.hit.normal);
                nearest.hit.material = face->vertices[1].attribute.materialIndex;
                nearest.hit.entryIndex = face->vertices[2].attribute.mapEntryIndex;
                found = 1;
            }
        }
    }
    if (!found) {
        if ((u32)(segment.start[1] + segment.delta[1] + 0x4000) > 0x8000) {
            found = 1;
            SET_DEFAULT_HIT(&nearest.hit, &segment);
        }
    }
    if (found) {
        /* Retail copies all 32 bytes. The normal padding and, on a fallback,
           the face pointer retain the prior contents of the local hit record. */
        *out = nearest.hit;
        return 1;
    }
    return 0;
}
