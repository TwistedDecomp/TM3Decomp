#include "common.h"

extern u8 D_80086519[];

u8 CdLastCom(void) {
    return D_80086519[0];
}
