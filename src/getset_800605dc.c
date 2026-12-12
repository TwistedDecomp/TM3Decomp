#include "gpu_environment.h"

extern s32 D_800879E0;

s32 SetVideoMode(s32 mode) {
    s32 old = D_800879E0;
    D_800879E0 = mode;
    return old;
}
