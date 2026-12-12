#ifndef TM3_PAD_BIOS_H
#define TM3_PAD_BIOS_H

#include "common.h"

/* LIBAPI PAD member data and interrupt queue callbacks. */
typedef s32 (*PadInterruptCallback)(void);
typedef struct PadInterruptRecord {
    struct PadInterruptRecord *next;
    PadInterruptCallback callbacks[2];
    s32 reserved;
} PadInterruptRecord;

extern PadInterruptRecord patch0;
extern s32 init_pad_flag;
extern volatile u16 *sio;
extern volatile s32 *intc;

void SetInitPadFlag(s32 initialized);
s32 ReadInitPadFlag(void);
s32 SetPatchPad(void);
s32 RemovePatchPad(void);
s32 _Pad1(void);
s32 _IsVSync(void);
s32 StartPAD(void);
void StopPAD(void);
s32 PAD_init(s32 mode, s32 *table, s32 arg2, s32 arg3);
s32 InitPAD(char *port1, s32 size1, char *port2, s32 size2);

#endif
