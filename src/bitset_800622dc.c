#include "spu_transfer.h"

void SpuSetCommonCDMix(s32 enabled) {
    if (enabled == 0) {
        ((u16 *)_spu_RXX)[SPU_CONTROL] &= ~1;
    } else {
        ((u16 *)_spu_RXX)[SPU_CONTROL] |= 1;
    }
}
