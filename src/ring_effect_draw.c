#include "psyq_matrix.h"
#include "ring_effect.h"
#include "effect_position.h"

extern void drawGouraudQuad(MapVertex *, const u32 *, u32 *, u8 **, s32, u8 *, s32);

/* Rounded Q12 multiply through the caller's `product` variable. Written as a
 * macro, as the register use in retail shows: the product always passes
 * through the same temporary, and each result is stored before the next
 * multiply starts. */
#define scaleQ12(value, scale) (product = (value) * (scale), (product + 0x800) >> 12)

#define setRingEdge(edge, point, outer, inner, height) \
    ( \
        (edge)[0].x = scaleQ12((point)->x, outer), \
        (edge)[0].y = 0, \
        (edge)[0].z = scaleQ12((point)->z, outer), \
        (edge)[2].x = scaleQ12((point)->x, inner), \
        (edge)[2].y = -(height), \
        (edge)[2].z = scaleQ12((point)->z, inner))

#define drawRingSegment(effect, vertices, colors, orderingTable, cursor, limit) \
    { \
        if ((effect)->texture) \
            drawTexturedQuad(vertices, (colors)[0], (effect)->texture, orderingTable, cursor, 1, limit, 200); \
        else \
            drawGouraudQuad(vertices, colors, orderingTable, cursor, 1, limit, 200); \
    }

#define copyVertexPosition(dst, src) \
    ((dst)->x = (src)->x, (dst)->y = (src)->y, \
     (dst)->z = (src)->z)

/*
 * Draw a ring effect: 32 points on a circle, scaled to the outer extent at
 * ground level and to the inner radius at the effect's height, joined into
 * quads. A textured ring uses its material; an untextured one is Gouraud
 * shaded with the effect colour at all four corners. The centre position is
 * copied to a local that nothing reads, as in retail.
 */
void drawRingEffect(struct Entity *entity, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view) {
    MovingAreaEffect *effect = (MovingAreaEffect *)entity;
    MapVertex vertices[4];
    EffectPosition center;
    s16 *position = entityHeaderFromPayload(entity)->position;
    u32 colors[4];
    Matrix transform;
    s32 outer, inner, i;
    s32 product;
    EffectPosition *origin;

    origin = &center;
    setEffectPosition(origin, position[0], position[1], position[2]);
    outer = effect->extent;
    inner = scaleQ12(effect->radiusScale, outer);
    colors[0] = effect->color;
    colors[1] = effect->color;
    colors[2] = effect->color;
    colors[3] = effect->color;

    PushMatrix();
    CompMatrix(view, &effect->matrix.transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    setRingEdge(vertices, effect->points, outer, inner, effect->height);
    for (i = 1; i < 32; i++) {
        setRingEdge(vertices + 1, &effect->points[i], outer, inner, effect->height);
        drawRingSegment(effect, vertices, colors, orderingTable, cursor, limit);
        copyVertexPosition(&vertices[0], &vertices[1]);
        copyVertexPosition(&vertices[2], &vertices[3]);
    }
    setRingEdge(vertices + 1, effect->points, outer, inner, effect->height);
    drawRingSegment(effect, vertices, colors, orderingTable, cursor, limit);
    PopMatrix();
}
