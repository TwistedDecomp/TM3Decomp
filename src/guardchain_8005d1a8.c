#include "common.h"

extern void CD_initintr(void);
extern s32 CD_init(void);
extern s32 CD_initvol(void);

/* PsyQ LIBCD CdReset. */
s32 CdReset(s32 mode) {
    if (mode == 2) {
        CD_initintr();
        goto success;
    }
    if (CD_init() != 0) {
        return 0;
    }
    if (mode == 1 && CD_initvol() != 0) {
        return 0;
    }

success:
    return 1;
}
