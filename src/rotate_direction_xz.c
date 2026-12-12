#include "effect_position.h"

extern s32 rcos(s32 angle);
extern s32 rsin(s32 angle);

void rotateDirectionXZ(EffectPosition *direction, s32 angle) {
    s32 s, c;
    s32 x, z;
    s = rcos(angle);
    c = rsin(angle);
    x = direction->x;
    z = direction->z;
    direction->x = (x * s - z * c + 0x800) >> 12;
    direction->z = (x * c + z * s + 0x800) >> 12;
}
