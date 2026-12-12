#include "common.h"

extern s32 CD_debug;

s32 CdSetDebug(s32 a) {
    s32 old = CD_debug;
    CD_debug = a;
    return old;
}
