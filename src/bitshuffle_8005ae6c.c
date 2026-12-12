#include "gpu_image.h"

u16 GetClut(s32 x, s32 y) {
    return ((u32)y << 6) | ((x >> 4) & 0x3f);
}
