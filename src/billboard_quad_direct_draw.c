#include "billboard_quad.h"

void drawBillboardQuadInBucket(void *origin, s32 width, s32 height, u32 color, const QuadTexture *texture,
                   u32 *orderingTable, u8 **cursor, s32 blend, u8 *limit) {
    EffectMatrix matrix;
    MapVertex corners[4];
    s32 flags, cue;
    s32 depth;

    if ((u32)*cursor + 48 >= (u32)limit) {
        return;
    }
    PushMatrix();
    RotTrans(origin, (GteVector *)matrix.transform.t, &flags);
    prepareBillboard(&matrix, corners, width, height);
    depth = RotTransPers4(&corners[0], &corners[1], &corners[2], &corners[3],
                          &((TexturedQuad *)*cursor)->vertex[0].screen, &((TexturedQuad *)*cursor)->vertex[1].screen,
                          &((TexturedQuad *)*cursor)->vertex[2].screen, &((TexturedQuad *)*cursor)->vertex[3].screen,
                          &cue, &flags);
    if (depth >= 9) {
        submitBillboard(orderingTable, cursor, color, texture, blend);
    }
    PopMatrix();
}
