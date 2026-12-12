#include "spu_transfer.h"

u32 _spu_Fw(u8 *data, u32 bytes) {
    if (_spu_transMode != 0) {
        writeSpuTransferFifo((const u16 *)data, bytes);
        return bytes;
    }

    _spu_t(SPU_SET_ADDRESS, (u32)_spu_tsa << _spu_mem_mode_plus);
    _spu_t(SPU_PREPARE_WRITE);
    _spu_t(SPU_START_DMA, (u32)data, bytes);
    return bytes;
}
