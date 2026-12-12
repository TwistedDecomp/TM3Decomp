#include "ordering_table.h"
#include "gpu_driver.h"
#include "gpu_tag.h"

extern u8 D_80080E52;
extern u32 D_80080F10[5], D_80080EFC[5];
extern const char D_80088BEC[];

u32 *ClearOTag(u32 *ot, s32 count) {
    if (D_80080E52 >= 2) {
        D_80080E4C(D_80088BEC, (u32)ot, count);
    }
    while (--count) {
        GpuTag *tag = (GpuTag *)ot;
        tag->length = 0;
        tag->address = (u32)(ot + 1);
        ot++;
    }
    D_80080F10[0] = (4u << 24) | ((u32)D_80080EFC & 0xFFFFFF);
    *ot = (u32)D_80080F10 & 0xFFFFFF;
    return ot;
}
