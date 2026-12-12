#include "interrupt_state.h"

/* A second linker symbol marks the saved stack pointer inside the state. */
extern InterruptStack D_80086914;
extern volatile u16 *D_80087968;
extern volatile u16 *D_80087964;
extern volatile u32 *D_8008796C;

extern void clearInterruptStateWords(s32 *words, s32 count);
extern s32 setjmp(s32 *context);
extern void trapIntr(void);
extern void HookEntryInt(void *context);
extern void _96_remove(InterruptDriver *callbacks);
extern void ExitCriticalSection(void);

void *startIntr(void) {
    InterruptStack *stack;
    InterruptState *state;
    volatile u16 *istat;
    volatile u16 *imask;

    if (D_800868D8.installed) {
        return 0;
    }

    istat = D_80087964;
    imask = D_80087968;
    *imask = 0;
    *istat = *imask;
    *D_8008796C = 0x33333333;
    clearInterruptStateWords((s32 *)&D_800868D8, sizeof(InterruptState) / sizeof(u32));
    if (setjmp(&D_800868D8.savedReturnAddress) != 0) {
        trapIntr();
    }

    stack = &D_80086914;
    stack->savedStackPointer = stack->stack + sizeof(stack->stack);
    state = (InterruptState *)((unsigned long)stack -
                               (unsigned long)&((InterruptState *)0)->stackContext);
    HookEntryInt(&state->savedReturnAddress);
    state->installed = 1;
    D_80087960->setVBlank = startIntrVSync();
    D_80087960->setDma = startIntrDMA();
    _96_remove(D_80087960);
    ExitCriticalSection();
    return state;
}
