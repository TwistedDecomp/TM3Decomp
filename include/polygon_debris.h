#ifndef TM3_POLYGON_DEBRIS_H
#define TM3_POLYGON_DEBRIS_H

#include "entity_storage.h"
#include "debris_motion.h"
#include "textured_quad.h"

typedef struct {
    DebrisMotion motion;
    s32 radius;
    MapVertex corners[4];
    union {
        TexturedTriangle flatTriangle;
        GouraudTexturedTriangle shadedTriangle;
        TexturedQuad flat;
        GouraudTexturedQuad shaded;
    } packet;
} PolygonDebris;

#endif
