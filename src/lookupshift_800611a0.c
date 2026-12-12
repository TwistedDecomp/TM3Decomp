#include "spu_transfer.h"

s32 _spu_FgetRXXa(s32 index, s32 mode) {
    u16 value = _spu_RXX[index];
    if (mode == -1)
        return value;
    return (u32)value << _spu_mem_mode_plus;
}
