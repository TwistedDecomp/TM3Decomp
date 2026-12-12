#include "gte_trig_tables.h"

extern const s16 D_800807B0[];
extern const s16 D_8007F7B0[];

s32 rcos(s32 a) {
    if (a < 0) {
        a = -a;
    }
    a &= 0xFFF;
    if (a <= 0x800) {
        if (a <= 0x400) {
            return rsin_tbl[0x400 - a];
        }
        return -D_800807B0[a];
    }
    if (a <= 0xC00) {
        return -rsin_tbl[0xC00 - a];
    }
    /* a = 0xC01..0xFFF: this biased base reads 0x80080FB2..0x800817AE. */
    return D_8007F7B0[a];
}
