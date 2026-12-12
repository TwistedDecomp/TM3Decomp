#include "common.h"

extern s32 *D_80080F58[];

s32 _status(void) {
    return D_80080F58[0][0];
}
