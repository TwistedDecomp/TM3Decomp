#include "common.h"

extern void CD_vol(void);

s32 CdMix(void) {
    CD_vol();
    return 1;
}
