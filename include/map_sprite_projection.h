#ifndef TM3_MAP_SPRITE_PROJECTION_H
#define TM3_MAP_SPRITE_PROJECTION_H

#include "effect_matrix.h"
#include "gte_macros.h"
#include "psyq_matrix.h"
#include "textured_quad.h"

enum MapSpriteSpace { MAP_SPRITE_WORLD, MAP_SPRITE_BILLBOARD };

/* World corners already include the sprite position. Billboard corners are
 * local to a translated identity matrix. The caller restores the saved
 * matrix after submitting a billboard. */
#define PROJECT_MAP_SPRITE(space, origin, corners, packet, cursor, buildCorners) { \
    Matrix matrix; \
    if ((space) == MAP_SPRITE_BILLBOARD) \
        PushMatrix(); \
    buildCorners; \
    if ((space) == MAP_SPRITE_BILLBOARD) { \
        s32 flags; \
        setIdentityRotationMatrix(&matrix); \
        RotTrans((const TransformAxis *)(origin), (GteVector *)matrix.t, &flags); \
        SetRotMatrix(&matrix); \
        SetTransMatrix(&matrix); \
    } \
    (packet) = (TexturedQuad *)*(cursor); \
    gte_ldv3_contiguous(corners); \
    gte_rtpt(); \
}

#define SET_MAP_BILLBOARD_CORNERS(c, sprite, widthDivisor, heightDivisor) { \
    (c)[0].x = (c)[2].x = -(sprite)->width / (widthDivisor); \
    (c)[1].x = (c)[3].x = (sprite)->width / (widthDivisor); \
    (c)[0].y = (c)[1].y = -(sprite)->height / (heightDivisor); \
    (c)[0].z = (c)[1].z = (c)[2].z = (c)[3].z = 0; \
    (c)[2].y = (c)[3].y = 0; \
}

#endif
