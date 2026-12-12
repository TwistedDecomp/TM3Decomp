#include "common.h"

s32 get_ofs(s32 a, s32 b) {
    b &= 0x7FF;
    b <<= 11;
    a &= 0x7FF;
    a |= 0xE5000000;
    return b | a;
}
