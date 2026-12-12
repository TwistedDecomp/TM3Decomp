#include "common.h"

extern u8 D_80086508[];

int CdStatus(void) {
    return D_80086508[0];
}
