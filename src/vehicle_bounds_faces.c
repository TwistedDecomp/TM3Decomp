#include "psyq_matrix.h"
#include "vehicle_health.h"
#include "gte_square.h"

/* Corner numbers for the four vertices of each box face. */
extern u8 vehicleBoundsFaceCorners[6][4];

static inline void setCorner(ModelVertex *corner, s32 x, s32 y, s32 z) {
    corner->x = x;
    corner->y = y;
    corner->z = z;
}

static inline void setFaceVector(MapCollisionVector *vector, s32 x, s32 y, s32 z) {
    vector->x = x;
    vector->y = y;
    vector->z = z;
}

static inline void setWideVector(GteVector *vector, s32 x, s32 y, s32 z) {
    vector->component[0] = x;
    vector->component[1] = y;
    vector->component[2] = z;
}

static inline s32 componentSign(s16 value) {
    return (value > 0) - (value < 0);
}

/*
 * Build a vehicle's collision box from its minimum and maximum points: the
 * eight corners, the box size and six four-sided faces. Each face gets its
 * corner positions, the direction of each side reduced to -1, 0 or 1 per
 * axis, and the cross product of its first two sides as the normal.
 */
void buildVehicleBoundsFaces(VehicleBounds *bounds) {
    s32 i, j, k;

    setCorner(&bounds->corners[0], bounds->minimum.x, bounds->maximum.y, bounds->maximum.z);
    setCorner(&bounds->corners[1], bounds->maximum.x, bounds->maximum.y, bounds->maximum.z);
    setCorner(&bounds->corners[2], bounds->maximum.x, bounds->maximum.y, bounds->minimum.z);
    setCorner(&bounds->corners[3], bounds->minimum.x, bounds->maximum.y, bounds->minimum.z);
    setCorner(&bounds->corners[7], bounds->minimum.x, bounds->minimum.y, bounds->maximum.z);
    setCorner(&bounds->corners[6], bounds->maximum.x, bounds->minimum.y, bounds->maximum.z);
    setCorner(&bounds->corners[5], bounds->maximum.x, bounds->minimum.y, bounds->minimum.z);
    setCorner(&bounds->corners[4], bounds->minimum.x, bounds->minimum.y, bounds->minimum.z);
    {
        const MapVertex *maximum = &bounds->maximum, *minimum = &bounds->minimum;
        s32 x = maximum->x, y = maximum->y, z = maximum->z;
        s32 lowX = minimum->x, lowY = minimum->y, lowZ = minimum->z;

        x -= lowX;
        y -= lowY;
        z -= lowZ;
        setCorner(&bounds->size, x, y, z);
    }

    for (i = 0; i < 6; i++) {
        MapCollisionFace *result;
        GteVector first, second, normal;

        bounds->faces[i].vertices[0].attribute.vertexCount = 4;
        bounds->faces[i].vertices[1].attribute.materialIndex = 0;
        bounds->faces[i].vertices[2].attribute.mapEntryIndex = -1;
        bounds->faces[i].vertices[3].attribute.raw = -1;
        bounds->faces[i].edges[0].attribute.collisionEnabled = 1;
        for (j = 0; j < 4; j++) {
            MapCollisionFace *face = &bounds->faces[i];
            MapCollisionVector *vertex = &face->vertices[j];
            const ModelVertex *corner = &bounds->corners[vehicleBoundsFaceCorners[i][j]];

            setFaceVector(vertex, corner->x, corner->y, corner->z);
        }
        for (k = 0; k < 4; k++) {
            MapCollisionFace *face = &bounds->faces[i];
            const MapCollisionVector *from = &face->vertices[k];
            const MapCollisionVector *to = &face->vertices[(k + 1) % bounds->faces[i].vertices[0].attribute.vertexCount];
            s32 x = to->x, y = to->y, z = to->z;
            MapCollisionVector *edge;

            x -= from->x;
            y -= from->y;
            z -= from->z;
            edge = &face->edges[k];
            /* The side is stored first and then replaced by its signs. */
            setFaceVector(edge, x, y, z);
            setFaceVector(edge, componentSign(bounds->faces[i].edges[k].x),
                          componentSign(bounds->faces[i].edges[k].y),
                          componentSign(bounds->faces[i].edges[k].z));
        }
        result = &bounds->faces[i];
        {
            GteVector *left = &first, *right, *cross;

            {
                const MapCollisionVector *edge = &result->edges[0];
                setWideVector(left, edge->x, edge->y, edge->z);
            }
            right = &second;
            {
                const MapCollisionVector *edge = &result->edges[1];
                setWideVector(right, edge->x, edge->y, edge->z);
            }
            cross = &normal;
            OuterProduct0(left, right, cross);
            {
                s32 x = cross->component[0], y = cross->component[1], z = cross->component[2];

                result->normal[0] = x;
                result->normal[1] = y;
                result->normal[2] = z;
            }
        }
    }
}
