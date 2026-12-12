#ifndef TM3_MODEL_VERTEX_SUM_H
#define TM3_MODEL_VERTEX_SUM_H

#include "gte_square.h"
#include "model_parts.h"

static inline void addModelVertex(GteVector *result, const GteVector *sum, const ModelVertex *vertex) {
    s32 vx = vertex->x, vy = vertex->y, vz = vertex->z;
    s32 x = sum->component[0], y = sum->component[1], z = sum->component[2];

    x += vx;
    y += vy;
    z += vz;
    result->component[0] = x;
    result->component[1] = y;
    result->component[2] = z;
}

#endif
