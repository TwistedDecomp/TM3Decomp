#include "psyq_matrix.h"
#include "battle_state.h"
#include "gte_rotation.h"
#include "effect_matrix.h"
#include "entity_storage.h"
#include "textured_quad_effect.h"
#include "identity_rotation.h"

/*
 * Mixed source: the identity rotation uses the approved six-instruction
 * macro from identity_rotation.h. All drawing and state logic remains C.
 */
void drawTexturedQuadEffect(QuadEffect *quad, u32 *orderingTable, u8 **cursor, u8 *limit) {
    EffectMatrix matrix;
    MapVertex center, corners[4];
    s32 flags;
    s32 left, right, top, bottom;
    MapVertex *centerPosition;
    const s16 *world;

    if (quad->mode == 2) {
        drawTexturedQuad(quad->corners, quad->color, quad->texture, orderingTable,
                         cursor, quad->blend, limit, 0);
        return;
    }

    left = -quad->width / 2;
    corners[0].x = corners[2].x = left;
    right = quad->width / 2;
    corners[1].x = corners[3].x = right;
    top = -quad->height / 2;
    corners[0].y = corners[1].y = top;
    bottom = quad->height / 2;
    corners[3].z = 0;
    corners[2].z = 0;
    corners[1].z = 0;
    corners[0].z = 0;
    corners[2].y = corners[3].y = bottom;

    PushMatrix();
    centerPosition = &center;
    world = entityHeaderFromPayload(quad)->position;
    {
        s32 x = world[0], y = world[1], z = world[2];
        centerPosition->x = x;
        centerPosition->y = y;
        centerPosition->z = z;
    }
    RotTrans(centerPosition, (GteVector *)matrix.transform.t, &flags);
    SET_IDENTITY_ROTATION(&matrix);
    if (gBattleState.requestingPlayer == 0 && quad->mode == 1) {
        updateTexturedQuadPhase(quad, centerPosition);
        RotMatrixZ(quad->phase, &matrix.transform);
    }
    SetRotMatrix(&matrix.transform);
    SetTransMatrix(&matrix.transform);
    drawTexturedQuad(corners, quad->color, quad->texture, orderingTable,
                     cursor, quad->blend, limit, 0);
    PopMatrix();
}
