#include "common.h"

extern void _addque2(s32 a, s32 b, s32 c, s32 d);

void _addque(s32 a, s32 b, s32 c) {
    _addque2(a, b, 0, c);
}
