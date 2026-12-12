extern void puts(char *);
#include "common.h"
#include "vblank.h"

typedef struct {
    volatile u8 sync;
    volatile u8 ready;
    volatile u8 end;
} CdInterruptEvents;

extern s32 PsyqPrintf(const char *format, ...);
extern void CD_flush(void);

extern s32 D_800D8220;
extern s32 D_800D8224;
extern char *D_800D8228;
extern char *D_80086520[];
extern char *D_800865A0[];
extern u8 D_80086519;
extern CdInterruptEvents D_800867D8;
extern char D_80089194[];
extern char D_8008908C[];
extern char D_8008909C[];
extern volatile u32 *D_80086804;

static inline s32 dataTimedOut(char **commands, char **events, s32 limit,
                               CdInterruptEvents *state) {
    if (VSync(-1) > D_800D8220 || D_800D8224++ > limit) {
        puts(D_8008908C);
        PsyqPrintf(D_8008909C, D_800D8228,
                      commands[D_80086519], events[state->sync],
                      events[state->ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

s32 CD_datasync(s32 mode) {
    s32 savedMode = mode;
    s32 limit;
    char **commands;
    char **events;
    CdInterruptEvents *state;

    D_800D8220 = VSync(-1) + 0x3C0;
    D_800D8224 = 0;
    D_800D8228 = D_80089194;
    limit = 0x3C0000;
    commands = D_80086520;
    state = &D_800867D8;
    events = D_800865A0;

    do {
        if (dataTimedOut(commands, events, limit, state) != 0)
            return -1;
        if ((*D_80086804 & 0x1000000) == 0)
            return 0;
    } while (savedMode == 0);

    return 1;
}
