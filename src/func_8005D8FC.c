#include "common.h"

typedef struct {
    volatile u8 sync;
    volatile u8 ready;
    volatile u8 end;
} CdInterruptEvents;

extern s32 CD_debug;
extern s32 D_80086508;
extern s32 D_8008650C;
extern s32 D_80086510;
extern u8 D_80086519;
extern char *D_80086520[];
extern s32 D_800865C0[];
extern s32 D_800866C0[];
extern volatile u8 *D_800867C0;
extern volatile u8 *D_800867C4;
extern volatile s8 *D_800867C8;
extern volatile u8 *D_800867CC;
extern CdInterruptEvents D_800867D8;
extern u8 D_800D8208[];
extern u8 D_800D8210[];
extern u8 D_800D8218[];
extern char D_800890B8[];
extern char D_800890C4[];
extern char D_800890E0[];
extern char D_800890F4[];

extern void puts(char *);
extern s32 PsyqPrintf(const char *format, ...);

static inline void copyResult(u8 *destination, const volatile u8 *source) {
    s32 remaining;

    if (destination != 0) {
        remaining = 7;
        for (; remaining != -1; --remaining)
            *destination++ = *source++;
    }
}

/* Read and acknowledge one CD interrupt and preserve its result bytes. */
s32 pollCdInterrupt(void) {
    volatile u8 interrupt;
    volatile u8 result[8];
    s32 count;
    s32 errors = 0;
    s32 i;

    *D_800867C0 = 1;
    interrupt = *D_800867CC & 7;
    if (interrupt == 0)
        return 0;

    while (interrupt != (*D_800867CC & 7))
        interrupt = *D_800867CC & 7;

    for (count = 0; count < 8; ++count) {
        if ((*D_800867C0 & 0x20) == 0)
            break;
        result[count] = *D_800867C4;
    }
    for (i = count; i < 8; ++i)
        result[i] = 0;

    *D_800867C0 = 1;
    *D_800867CC = 7;
    *D_800867C8 = 7;

    if (interrupt != 3 || D_800866C0[D_80086519] != 0) {
        if ((D_80086508 & 0x10) == 0 && (result[0] & 0x10) != 0)
            ++D_80086510;
        D_80086508 = result[0];
        errors = D_80086508 & 0x1D;
        D_8008650C = result[1];
    }

    if (interrupt == 5 && CD_debug > 0) {
        PsyqPrintf(D_800890B8);
        if (CD_debug > 0) {
            PsyqPrintf(D_800890C4,
                          D_80086520[D_80086519], D_80086508, D_8008650C);
        }
    }

    switch (interrupt) {
    case 3:
        if (errors != 0) {
            D_800867D8.sync = 5;
            copyResult(D_800D8208, result);
            return 2;
        }
        if (D_800865C0[D_80086519] != 0) {
            D_800867D8.sync = 3;
            copyResult(D_800D8208, result);
            return 1;
        }
        D_800867D8.sync = 2;
        copyResult(D_800D8208, result);
        return 2;

    case 2:
        D_800867D8.sync = errors != 0 ? 5 : 2;
        copyResult(D_800D8208, result);
        return 2;

    case 1:
        if (errors != 0 && count == 1)
            errors = 0;
        D_800867D8.ready = errors != 0 ? 5 : 1;
        copyResult(D_800D8210, result);
        *D_800867C0 = 0;
        *D_800867CC = 0;
        return 4;

    case 4:
        D_800867D8.ready = D_800867D8.end = 4;
        copyResult(D_800D8218, result);
        copyResult(D_800D8210, result);
        return 4;

    case 5:
        D_800867D8.sync = D_800867D8.ready = 5;
        copyResult(D_800D8208, result);
        copyResult(D_800D8210, result);
        return 6;

    default:
        puts(D_800890E0);
        PsyqPrintf(D_800890F4, interrupt);
        return 0;
    }
}
