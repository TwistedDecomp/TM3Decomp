#include "gte_sqrt.h"
#include "model_vertex_sum.h"

static inline void subtractCenter(GteVector *delta, const ModelVertex *vertex, const GteVector *center) {
    s32 x = vertex->x;
    s32 y = vertex->y;
    s32 z = vertex->z;
    s32 cx = center->component[0];
    s32 cy = center->component[1];
    s32 cz = center->component[2];
    x -= cx;
    y -= cy;
    z -= cz;
    delta->component[0] = x;
    delta->component[1] = y;
    delta->component[2] = z;
}

/* Statement macro. Its block counts as a loop to the compiler, which weights the
 * maximum above the shared counter when callee-saved registers are assigned. */
#define KEEP_LARGER(largest, value) \
    do { \
        if ((largest) < (value)) \
            (largest) = (value); \
    } while (0)

/*
 * Bounding radius of a model part: the centroid of its vertices, then the
 * square root of the largest squared distance from it. Both passes read
 * vertexCount entries from the model's vertex-array base.
 */
s32 computeModelPartRadius(const ModelPart *part, const ModelVertex *modelVertices) {
    GteVector center, squared;
    s32 i;
    s32 maximum, distance;
    GteVector *sum = &center;

    center.component[0] = 0;
    sum->component[1] = 0;
    sum->component[2] = 0;
    for (i = 0; i < part->geometry[MODEL_GEOMETRY].vertexCount; i++)
        addModelVertex(&center, &center, &modelVertices[i]);

    center.component[0] /= part->geometry[MODEL_GEOMETRY].vertexCount;
    center.component[1] /= part->geometry[MODEL_GEOMETRY].vertexCount;
    center.component[2] /= part->geometry[MODEL_GEOMETRY].vertexCount;

    maximum = 0;
    for (i = 0; i < part->geometry[MODEL_GEOMETRY].vertexCount; i++) {
        GteVector *delta = &squared;
        subtractCenter(delta, &modelVertices[i], &center);
        Square0(delta, delta);
        distance = (s32)((u32)squared.component[0] + squared.component[1] + squared.component[2]);
        KEEP_LARGER(maximum, distance);
    }
    return SquareRoot0(maximum);
}
