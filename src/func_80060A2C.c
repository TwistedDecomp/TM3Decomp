#include "spu_transfer.h"

extern s32 PsyqPrintf(const char *format, ...);
extern const char D_800892B0[];
extern const char D_800892D0[];
extern const char D_800892E4[];

void writeSpuTransferFifo(const u16 *p, u32 count) {
    const u16 *src = p;
    u16 initialStatus;
    u16 ctrl;
    u32 polls;
    u16 tsa = _spu_tsa;

    initialStatus = _spu_RXX[0x1AE / 2] & 0x7FF;
    _spu_RXX[SPU_TRANSFER_ADDRESS] = tsa;
    _spu_Fw1ts();
    while (count) {
        s32 bytes = count > 64 ? 64 : count;
        s32 offset;

        for (offset = 0; offset < bytes; offset += 2)
            _spu_RXX[0x1A8 / 2] = *src++;
        ctrl = _spu_RXX[SPU_CONTROL];
        _spu_RXX[SPU_CONTROL] = (ctrl & ~SPU_TRANSFER_MODE) | 0x10;
        _spu_Fw1ts();
        polls = 0;
        while (_spu_RXX[0x1AE / 2] & 0x400) {
            if (++polls > 0xF00) {
                PsyqPrintf(D_800892B0, D_800892D0);
                break;
            }
        }
        _spu_Fw1ts();
        count -= bytes;
        _spu_Fw1ts();
    }

    ctrl = _spu_RXX[SPU_CONTROL];
    _spu_RXX[SPU_CONTROL] = ctrl & ~SPU_TRANSFER_MODE;
    polls = 0;
    while ((_spu_RXX[0x1AE / 2] & 0x7FF) != initialStatus) {
        if (++polls > 0xF00) {
            PsyqPrintf(D_800892B0, D_800892E4);
            break;
        }
    }
}
