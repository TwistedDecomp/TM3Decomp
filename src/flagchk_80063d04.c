#include "common.h"

extern s32 _padModeMtap;
extern u8 *_padInfoDir;

s32 PadChkMtap(s32 a) {
    if (_padModeMtap != 0) {
        s32 i = a >> 4;

        return *(_padInfoDir + i * 240 + 0xE8) == 8;
    }
    return 0;
}
