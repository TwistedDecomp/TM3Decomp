#include "kernel_events.h"
#include "interrupt_callbacks.h"
#include "spu_transfer.h"
#include "spu_voice.h"

extern InterruptHandler _spu_IRQCallback;
extern s32 EnterCriticalSection(void);
extern void ExitCriticalSection(void);

void SpuQuit(void) {
    if (_spu_isCalled == 1) {
        _spu_isCalled = 0;
        EnterCriticalSection();
        _spu_transferCallback = 0;
        _spu_IRQCallback = 0;
        _SpuDataCallback(0);
        CloseEvent(_spu_EVdma);
        DisableEvent(_spu_EVdma);
        ExitCriticalSection();
    }
}
