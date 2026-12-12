#ifndef TM3_VIEWPORT_LAYOUT_H
#define TM3_VIEWPORT_LAYOUT_H

#include "gpu_image.h"

typedef struct {
    u16 x, y;
    GpuRect layoutRect;
    s16 alternateX, alternateY;
} ViewportPlacement;

typedef struct {
    u16 distance;
    u8 packetCount, alternate;
    u16 width, height;
    ViewportPlacement placements[4];
} ViewportLayout;

typedef struct {
    s32 count;
    ViewportLayout layouts[0];
} ViewportLayoutTable;

extern const ViewportLayoutTable *viewportLayoutTables[];

#endif
