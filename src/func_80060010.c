#include "interrupt_state.h"

extern volatile u16 *D_80087968;
extern volatile u16 *D_80087964;
extern s32 *D_8008796C;
extern void EnterCriticalSection(void);
extern void ResetEntryInt(void);

void *stopIntr(void) {
    InterruptState *state;
    volatile u16 *imask;
    volatile u16 *istat;

    if (D_800868D8.installed == 0) {
        return 0;
    }
    EnterCriticalSection();
    state = &D_800868D8;
    imask = D_80087968;
    istat = D_80087964;
    state->savedMask = *imask;
    state->savedDmaControl = *D_8008796C;
    *imask = 0;
    *istat = *imask;
    *D_8008796C = *D_8008796C & 0x77777777;
    ResetEntryInt();
    state->installed = 0;
    return state;
}
