#include "kernel_events.h"
#include "interrupt_callbacks.h"
#include "spu_transfer.h"
#include "spu_voice.h"

extern s32 EnterCriticalSection(void);
extern void ExitCriticalSection(void);

void SpuStart(void) {
    if (_spu_isCalled == 0) {
        _spu_isCalled = 1;
        EnterCriticalSection();
        _SpuDataCallback(_spu_FiDMA);
        _spu_EVdma = OpenEvent(HwSPU, EvSpCOMP, EvMdNOINTR, 0);
        EnableEvent(_spu_EVdma);
        ExitCriticalSection();
    }
}
