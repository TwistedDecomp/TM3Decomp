#include "spu_voice.h"
#include "spu_transfer.h"

extern s32 _spu_inTransfer;

u32 SpuWrite(u8 *data, u32 size) {
    if (size > 0x7EFF0) {
        size = 0x7EFF0;
    }
    _spu_Fw(data, size);
    if (_spu_transferCallback == 0) {
        _spu_inTransfer = 0;
    }
    return size;
}
