#include "spu_transfer.h"

u32 _spu_Fr(void *destination, u32 bytes) {
    _spu_t(SPU_SET_ADDRESS, (u32)_spu_tsa << _spu_mem_mode_plus);
    _spu_t(SPU_PREPARE_READ);
    _spu_t(SPU_START_DMA, (u32)destination, bytes);
    return bytes;
}
