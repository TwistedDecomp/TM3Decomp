#include "common.h"

typedef struct {
    u8 sync;
    u8 ready;
} CdInterruptStatus;

extern volatile u8 *D_800867C0;
extern CdInterruptStatus D_800867D8;
extern void (*D_800864F8)(u8, u8 *);
extern void (*D_800864FC)(u8, u8 *);
extern u8 D_800D8208[], D_800D8210[];
extern s32 pollCdInterrupt(void);

void dispatchCdInterruptCallbacks(void) {
    u8 savedBank = *D_800867C0 & 3;
    u8 *ready = &D_800867D8.ready;
    u8 *sync = &D_800867D8.sync;
    s32 pending;

    while ((pending = pollCdInterrupt()) != 0) {
        if ((pending & 4) && D_800864FC) {
            D_800864FC(*ready, D_800D8210);
        }
        if ((pending & 2) && D_800864F8) {
            D_800864F8(*sync, D_800D8208);
        }
    }
    *D_800867C0 = savedBank;
}
