#include "spu_transfer.h"

void _spu_FsetRXX(s32 offset, u32 value, s32 mode) {
    if (mode == 0) {
        ((u16 *)_spu_RXX)[offset] = value;
    } else {
        ((u16 *)_spu_RXX)[offset] = value >> _spu_mem_mode_plus;
    }
}
