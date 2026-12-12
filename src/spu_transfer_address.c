#include "spu_transfer.h"

u32 SpuSetTransferStartAddr(u32 address) {
    if (address - 0x1010u > 0x7EFE8u) {
        return 0;
    }
    _spu_tsa = _spu_FsetRXXa(-1, address);
    return (u32)_spu_tsa << _spu_mem_mode_plus;
}
