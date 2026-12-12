#include "common.h"

typedef s32 word_type;

typedef union {
    struct {
        s32 low;
        s32 high;
    } s;
    s64 ll;
} DIunion;

extern s64 __udivmoddi4(s64 n, s64 d, u64 *rp);

static inline s64 negdi2(s64 u) {
    DIunion w;
    DIunion uu;

    uu.ll = u;

    w.s.low = -uu.s.low;
    w.s.high = -uu.s.high - ((u32) w.s.low > 0);

    return w.ll;
}

s64 __divdi3(s64 u, s64 v) {
    word_type c = 0;
    DIunion uu, vv;
    s64 w;

    uu.ll = u;
    vv.ll = v;

    if (uu.s.high < 0)
        c = ~c,
        uu.ll = negdi2(uu.ll);
    if (vv.s.high < 0)
        c = ~c,
        vv.ll = negdi2(vv.ll);

    w = __udivmoddi4(uu.ll, vv.ll, (u64 *) 0);
    if (c)
        w = negdi2(w);

    return w;
}
