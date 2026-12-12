#include "map_collision.h"
#include "vector_projection.h"

#include "battle_state.h"
#include "battle_vehicle.h"
#include "player_view.h"

void updateVehicleCameraBasis(PlayerView *dst, BattleVehicle *src, s32 reverseView) {
    s32 lo;
    s32 hi;
    s32 groundY;
    s32 tilt;
    s32 range;

    dst->up.x = src->matrix.m[1];
    dst->up.y = src->matrix.m[4];
    dst->up.z = src->matrix.m[7];
    if (reverseView == 0) {
        dst->right.x = src->matrix.m[0];
        dst->right.y = src->matrix.m[3];
        dst->right.z = src->matrix.m[6];
        dst->forward.x = src->matrix.m[2];
        dst->forward.y = src->matrix.m[5];
        dst->forward.z = src->matrix.m[8];
    } else {
        dst->right.x = -src->matrix.m[0];
        dst->right.y = -src->matrix.m[3];
        dst->right.z = -src->matrix.m[6];
        dst->forward.x = -src->matrix.m[2];
        dst->forward.y = -src->matrix.m[5];
        dst->forward.z = -src->matrix.m[8];
    }

    {
        TransformVector *dp = &dst->position;
        s16 *forward = &dst->forward.x;
        s32 *sp;
        s32 x, y, z;

        sp = (s32 *)&src->position;

        x = src->position.x;
        y = sp[1];
        z = sp[2];
        dst->position.x = x;
        dp->y = y;
        dp->z = z;
        addScaledVec16To32((s32 *)dp, forward, -0x60, 0xC);
    }

    if (gBattleState.viewportCount == 2) {
        lo = 0x28;
        hi = 0x40;
    } else {
        lo = 0x40;
        hi = 0x60;
    }

    groundY = traceMapGroundHeight(dst->position.x, dst->position.y, dst->position.z);
    range = hi - lo;
    tilt = (0x1000 - src->matrix.m[4]) / 2;
    groundY = groundY - (lo + ((range * tilt + 0x800) >> 12));
    if (groundY < dst->position.y) {
        dst->position.y = groundY;
    }
}
