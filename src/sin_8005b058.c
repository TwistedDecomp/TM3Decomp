#include "gte_trig_tables.h"

extern const s16 D_8007FFB0[];

s32 sin_1(s32 a) {
    if (a <= 0x800) {
        if (a <= 0x400) {
            return rsin_tbl[a];
        }
        return rsin_tbl[0x800 - a];
    }
    if (a <= 0xC00) {
        return -D_8007FFB0[a];
    }
    return -rsin_tbl[0x1000 - a];
}
