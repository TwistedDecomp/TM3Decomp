#include "common.h"

extern void _SpuInit(s32 v);

void SpuInit(void) {
    _SpuInit(0);
}
