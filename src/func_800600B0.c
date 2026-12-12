#include "interrupt_state.h"

extern volatile u16 *D_80087968;
extern volatile u32 *D_8008796C;
extern void HookEntryInt(void *context);
extern void ExitCriticalSection(void);

void *restoreInterruptState(void) {
    InterruptState *state = &D_800868D8;
    if (state->installed)
        return 0;

    HookEntryInt(&state->savedReturnAddress);
    state->installed = 1;
    *D_80087968 = state->savedMask;
    *D_8008796C = state->savedDmaControl;
    ExitCriticalSection();
    return state;
}
