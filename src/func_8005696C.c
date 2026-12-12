#include "common.h"

s32 PsyqStrncmp(const s8 *a, const s8 *b, s32 n) {
    s32 ca;
    s32 cb;
    s8 da;
    s8 db;
    s32 ret;

    if (a == 0 || b == 0) {
        ret = 0;
        if (a != b) {
            ret = -1;
            if (a != 0) {
                ret = 1;
            }
        }
        return ret;
    }

    n--;
    ret = 0;
    if (n >= 0) {
        do {
            ca = *a;
            cb = *b;
            b++;
            if (ca != cb) goto diff;
            a++;
            if (ca == 0) goto zero;
            n--;
        } while (n >= 0);
    diff:
        if (n < 0) goto zero;
        da = *a;
        db = *(b - 1);
        return da - db;
    zero:
        ret = 0;
    }
    return ret;
}
