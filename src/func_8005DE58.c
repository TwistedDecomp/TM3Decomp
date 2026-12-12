extern void puts(char *);
#include "common.h"
#include "vblank.h"

typedef void (*DiscCallback)(u8 status, u8 *result);
typedef struct {
    volatile u8 sync;
    volatile u8 ready;
    volatile u8 end;
} CdInterruptEvents;

extern char *D_80086520[];
extern char *D_800865A0[];
extern u8 D_80086519;
extern CdInterruptEvents D_800867D8;
extern volatile u8 *D_800867C0;
extern DiscCallback D_800864F8;
extern DiscCallback D_800864FC;
extern u8 D_800D8208[];
extern u8 D_800D8210[];
extern s32 D_800D8220;
extern s32 D_800D8224;
extern char *D_800D8228;
extern char D_8008908C[];
extern char D_8008909C[];
extern char D_80089114[];

extern s32 PsyqPrintf(const char *format, ...);
extern void CD_flush(void);
extern s32 CheckCallback(void);
extern s32 pollCdInterrupt(void);

static inline s32 countPoll(void) {
    s32 count = D_800D8224;
    s32 old = count++;
    D_800D8224 = count;
    return old;
}

static inline s32 timedOut(char **commands, char **events, CdInterruptEvents *interrupts) {
    if (VSync(-1) > D_800D8220 || countPoll() > 0x3C0000) {
        puts(D_8008908C);
        PsyqPrintf(D_8008909C, D_800D8228,
                      commands[D_80086519], events[interrupts->sync],
                      events[interrupts->ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

static inline void copyResult(u8 *destination, const volatile u8 *source) {
    s32 remaining;
    if (destination != 0) {
        remaining = 7;
        for (; remaining != -1; --remaining)
            *destination++ = *source++;
    }
}

static inline void dispatchInterrupts(u8 *sync, u8 *ready) {
    s32 bank = *D_800867C0 & 3;
    s32 pending;
    while ((pending = pollCdInterrupt()) != 0) {
        if ((pending & 4) != 0 && D_800864FC != 0)
            D_800864FC(*ready, D_800D8210);
        if ((pending & 2) != 0 && D_800864F8 != 0)
            D_800864F8(*sync, D_800D8208);
    }
    *D_800867C0 = bank;
}

s32 CD_sync(s32 mode, u8 *result) {
    u8 *sync;
    u8 *ready;
    char **commands;
    char **events;
    s32 complete;

    D_800D8220 = VSync(-1) + 0x3C0;
    commands = D_80086520;
    events = D_800865A0;
    sync = (u8 *)&D_800867D8;
    ready = (u8 *)&((CdInterruptEvents *)sync)->ready;
    complete = 2;
    D_800D8224 = 0;
    D_800D8228 = D_80089114;

    do {
        s32 status;
        if (timedOut(commands, events, (CdInterruptEvents *)sync) != 0)
            return -1;
        if (CheckCallback() != 0)
            dispatchInterrupts(sync, ready);
        status = ((CdInterruptEvents *)sync)->sync & 0xFF;
        if (status == complete || status == 5) {
            ((CdInterruptEvents *)sync)->sync = complete;
            copyResult(result, D_800D8208);
            return status;
        }
    } while (mode == 0);
    return 0;
}
