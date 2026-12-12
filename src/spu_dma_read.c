#include "spu_transfer.h"

void _spu_Fr_(void *destination, u16 spuAddress, u32 blocks) {
    _spu_RXX[SPU_TRANSFER_ADDRESS] = spuAddress;
    _spu_Fw1ts();
    _spu_RXX[SPU_CONTROL] |= SPU_TRANSFER_MODE;
    _spu_Fw1ts();
    selectSpuDmaReadTiming();
    *D_80087A74 = (u32)destination;
    *D_80087A78 = (blocks << 16) | 16;
    D_80087AC0 = 1;
    *D_80087A7C = 0x01000200;
}
