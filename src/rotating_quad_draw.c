#include "psyq_matrix.h"
#include "gte_rotation.h"
#include "rotating_quad.h"
#include "identity_rotation.h"

/*
 * Draw a rotating quad: transform its position, build a rotation about Z from
 * its angle and draw the four corners with the current animation frame.
 *
 * Mixed source: the identity rotation is the fixed six-instruction sequence
 * from identity_rotation.h. Everything else is C.
 */
void drawRotatingQuad(RotatingQuad *quad, u32 *orderingTable, u8 **cursor, u8 *limit) {
    EffectMatrix matrix;
    MapVertex center;
    s32 flags;
    const QuadTexture *texture;
    MapVertex *out;
    s16 *position;
    s32 x, y, z;

    PushMatrix();
    position = entityHeaderFromPayload(quad)->position;
    x = position[0];
    y = position[1];
    z = position[2];
    out = &center;
    out->x = x;
    out->y = y;
    out->z = z;
    RotTrans(out, (GteVector *)matrix.transform.t, &flags);

    texture = quad->textures->frames[quad->frame].texture;
    SET_IDENTITY_ROTATION(&matrix);
    RotMatrixZ(quad->angle, &matrix.transform);
    SetRotMatrix(&matrix.transform);
    SetTransMatrix(&matrix.transform);
    drawTexturedQuad(quad->corners, 0x808080, texture, orderingTable, cursor, 1, limit, 200);
    PopMatrix();
}
