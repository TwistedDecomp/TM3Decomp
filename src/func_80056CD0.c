#include "pad_bios.h"

/* The linked symbol names the callback pair inside the interrupt record. */
extern PadInterruptCallback D_800D683C[2];
extern s32 D_800D6844;

extern s32 EnterCriticalSection(void);
extern void ExitCriticalSection(void);
extern s32 SysDeqIntRP(s32, void *);
extern s32 SysEnqIntRP(s32, void *);

s32 SetPatchPad(void) {
    PadInterruptCallback *callbacks;
    PadInterruptRecord *record;

    EnterCriticalSection();
    callbacks = D_800D683C;
    record = (PadInterruptRecord *)((unsigned long)callbacks - sizeof(record->next));
    callbacks[0] = _Pad1;
    callbacks[1] = _IsVSync;
    patch0.next = 0;
    D_800D6844 = 0;
    SysDeqIntRP(1, record);
    SysEnqIntRP(1, record);
    ExitCriticalSection();
    return 1;
}
