#include "interrupt_callbacks.h"

extern s32 D_800864FC;
extern s32 D_800864F8;
extern s32 D_8008650C;
extern s32 D_80086508;
extern void dispatchCdInterruptCallbacks(void);

/* PsyQ LIBCD CD_initintr. */
void CD_initintr(void) {
    D_800864FC = 0;
    D_800864F8 = 0;
    D_8008650C = 0;
    D_80086508 = 0;
    ResetCallback();
    InterruptCallback(2, dispatchCdInterruptCallbacks);
}
