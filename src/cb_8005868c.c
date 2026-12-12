#include "common.h"

extern s32 get_ofs(s32 a, s32 b);

void SetDrawOffset(u8 *out, s16 *xy) {
    out[3] = 2;
    *(s32 *)(out + 4) = get_ofs(xy[0], xy[1]);
    *(s32 *)(out + 8) = 0;
}
