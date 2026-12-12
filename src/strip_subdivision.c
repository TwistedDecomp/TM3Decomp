#include "gte_vector.h"
#include "psyq_matrix.h"
#include "transform_basis.h"
#include "map_strip.h"
#include "effect_model.h"

u32 stripQuadColor = 0x585858;
u32 *stripOrderingTable;
u8 **stripPacketCursor;
u8 *stripPacketLimit;
const QuadTexture *stripTexture;

static inline void offsetCorner(MapVertex *point, const EffectPosition *at, const MapVertex *offset) {
    s32 x = offset->x, y = offset->y, z = offset->z;
    s32 dx = at->x, dy = at->y, dz = at->z;
    x += dx;
    y += dy;
    z += dz;
    point->x = x;
    point->y = y;
    point->z = z;
}

static inline void buildSide(MapVertex *corners, const EffectPosition *start,
                             const EffectPosition *end, const MapVertex *offset) {
    offsetCorner(&corners[0], start, offset);
    offsetCorner(&corners[1], end, offset);
}

void drawMapStrip(struct Entity *entity, u32 *orderingTable, u8 **packet,
                   u8 *limit, Matrix *view) {
    StripEffect *strip = (StripEffect *)entity;
    MapVertex corners[4], offset, axis;
    MapVertex *points = corners;
    MapVertex *rotated = &offset;
    MapVertex *axisVector = &axis;

    PushMatrix();
    axis.x = -256;
    axisVector->y = 0;
    axisVector->z = 0;
    ApplyMatrixSV(&strip->orientation, axisVector, rotated);
    buildSide(points, &strip->start, &strip->end, rotated);

    axis.x = 256;
    axisVector->y = 0;
    axisVector->z = 0;
    ApplyMatrixSV(&strip->orientation, axisVector, rotated);
    buildSide(points + 2, &strip->start, &strip->end, rotated);
    PopMatrix();

    stripOrderingTable = orderingTable;
    stripPacketCursor = packet;
    stripPacketLimit = limit;
    stripTexture = terrainRenderData->sets[7].frames[0].texture;
    drawSubdividedStrip(points);
}

static inline void copyVertex(MapVertex *out, const MapVertex *in) {
    s32 x = in->x, y = in->y, z = in->z;
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void midpointStrip(MapVertex out[4], const MapVertex in[4]) {
    out[0].x = (in[0].x + in[1].x) / 2;
    out[0].y = (in[0].y + in[1].y) / 2;
    out[0].z = (in[0].z + in[1].z) / 2;
    out[2].x = (in[2].x + in[3].x) / 2;
    out[2].y = (in[2].y + in[3].y) / 2;
    out[2].z = (in[2].z + in[3].z) / 2;
}

void drawSubdividedStrip(MapVertex *corners) {
    TransformVector edge;
    MapVertex half[4];
    MapVertex *leftStart = &half[0];
    MapVertex *leftEnd = &half[1];
    MapVertex *rightStart = &half[2];
    MapVertex *rightEnd = &half[3];

    copyVertex(leftStart, &corners[0]);
    copyVertex(leftEnd, &corners[1]);
    copyVertex(rightStart, &corners[2]);
    copyVertex(rightEnd, &corners[3]);

    POSITION_DELTA(&edge, leftStart, leftEnd);
    if (gteVecLength(&edge.x) / 2 > 512) {
        /* Submit the far half before reusing its midpoints for the near half. */
        midpointStrip(half, corners);
        drawSubdividedStrip(half);
        copyVertex(leftEnd, leftStart);
        copyVertex(rightEnd, rightStart);
        copyVertex(leftStart, &corners[0]);
        copyVertex(rightStart, &corners[2]);
        drawSubdividedStrip(half);
    } else {
        drawTexturedQuad(half, stripQuadColor, stripTexture, stripOrderingTable,
                         stripPacketCursor, 1, stripPacketLimit, 128);
    }
}
