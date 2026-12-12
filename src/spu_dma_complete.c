#include "kernel_events.h"
#include "spu_voice.h"
#include "spu_transfer.h"

extern void DeliverEvent(u32 eventClass, u32 specifier);

void _spu_FiDMA(void) {
    volatile u16 *registers;
    u32 polls;

    if (D_80087AC0 == 0) {
        _spu_Fw1ts();
    }

    registers = _spu_RXX;
    registers[SPU_CONTROL] &= ~SPU_TRANSFER_MODE;
    polls = 0;
    while (registers[SPU_CONTROL] & SPU_TRANSFER_MODE) {
        if (++polls > 0xF00) {
            break;
        }
    }

    if (_spu_transferCallback) {
        _spu_transferCallback();
    } else {
        DeliverEvent(HwSPU, EvSpCOMP);
    }
}
