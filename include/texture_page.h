#ifndef TM3_TEXTURE_PAGE_H
#define TM3_TEXTURE_PAGE_H

#include "common.h"

static inline s32 texturePageX(u16 page) {
    return ((u32)page << 6) & 0x7C0;
}

static inline s32 texturePageY(u32 page) {
    return ((page << 4) & 0x100) + ((page >> 2) & 0x200);
}

#define MAKE_TEXTURE_PAGE(format, blend, x, y) \
    ((((format) & 3) << 7) | (((blend) & 3) << 5) | (((y) & 0x100) >> 4) | \
     (((x) & 0x3FF) >> 6) | (((y) & 0x200) << 2))

#endif
