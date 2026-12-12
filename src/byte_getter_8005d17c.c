#include "common.h"

extern u8 D_80086518[];

u8 CdMode(void) {
    return D_80086518[0];
}
