#include "spu_transfer.h"

extern u32 _spu_mem_mode;
extern u32 _spu_mem_mode_unit;
extern u32 _spu_mem_mode_unitM;

u32 _spu_FsetRXXa(s32 idx, u32 size) {
    s32 i = idx;
    u16 shifted;

    if (_spu_mem_mode != 0) {
        if ((size % _spu_mem_mode_unit) != 0) {
            size += _spu_mem_mode_unit;
            size &= ~_spu_mem_mode_unitM;
        }
    }
    shifted = size >> _spu_mem_mode_plus;

    switch (i) {
    case -1:
        return shifted & 0xFFFF;
    case -2:
        return size;
    default:
        ((volatile u16 *)_spu_RXX)[i] = shifted;
    }

    return size;
}
