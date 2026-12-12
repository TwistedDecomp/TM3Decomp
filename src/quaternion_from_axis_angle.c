#include "pivot_rotation.h"

extern s32 rsin(s32 a);
extern s32 rcos(s32 a);

void quaternionFromAxisAngle(const s16 *axis, s32 angle, Quaternion *out) {
    s32 halfAngle = angle / 2;
    s32 sine = rsin(halfAngle);
    s32 x = axis[0] * sine;
    s32 y = axis[1] * sine;
    s32 z = axis[2] * sine;
    out->x = (x + 0x800) >> 12;
    out->y = (y + 0x800) >> 12;
    out->z = (z + 0x800) >> 12;
    out->w = rcos(halfAngle);
}
