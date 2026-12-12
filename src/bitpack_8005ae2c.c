#include "gpu_image.h"

u16 GetTPage(s32 depth, s32 blend, s32 x, s32 y) {
    return ((depth & 3) << 7)
         | ((blend & 3) << 5)
         | ((y & 0x100) >> 4)
         | ((x & 0x3FF) >> 6)
         | ((y & 0x200) << 2);
}
