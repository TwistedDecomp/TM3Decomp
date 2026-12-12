#include "gpu_environment.h"
#include "gpu_queue.h"

extern u32 D_800D6888[], D_800D68B0[];
extern s16 D_80080E54, D_80080E56;
extern u32 _param(u32 query);
extern void _cwc(u32 *packet);

#define CLEAR_EXTENT(size, limit) \
    ((size) < 0 ? 0 : ((size) > (limit) - 1 ? (limit) - 1 : (size)))

typedef union {
    GpuRect rect;
    struct { u32 position, dimensions; } words;
} PackedGpuRect;

static inline u32 clearDrawMode(u32 color) {
    return 0xE1000000 | (*D_80080F58 & 0x7FF) | ((color >> 31) << 10);
}

s32 _clr(PackedGpuRect *packed, u32 color) {
    packed->rect.width = CLEAR_EXTENT(packed->rect.width, D_80080E54);
    packed->rect.height = CLEAR_EXTENT(packed->rect.height, D_80080E56);

    if ((packed->rect.x & 63) || (packed->rect.width & 63)) {
        /* The fill command rounds horizontally. Draw an untextured rectangle at exact pixels. */
        D_800D6888[0] = 0x08000000 | ((u32)D_800D68B0 & 0xFFFFFF);
        D_800D6888[1] = 0xE3000000;
        D_800D6888[2] = 0xE4FFFFFF;
        D_800D6888[3] = 0xE5000000;
        D_800D6888[4] = 0xE6000000;
        D_800D6888[5] = clearDrawMode(color);
        D_800D6888[6] = 0x60000000 | (color & 0xFFFFFF);
        D_800D6888[7] = packed->words.position;
        D_800D6888[8] = packed->words.dimensions;

        D_800D68B0[0] = 0x03FFFFFF;
        D_800D68B0[1] = 0xE3000000 | _param(3);
        D_800D68B0[2] = 0xE4000000 | _param(4);
        D_800D68B0[3] = 0xE5000000 | _param(5);
    } else {
        D_800D6888[0] = 0x05FFFFFF;
        D_800D6888[1] = 0xE6000000;
        D_800D6888[2] = clearDrawMode(color);
        D_800D6888[3] = 0x02000000 | (color & 0xFFFFFF);
        D_800D6888[4] = packed->words.position;
        D_800D6888[5] = packed->words.dimensions;
    }

    _cwc(D_800D6888);
    return 0;
}
