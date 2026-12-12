#include "psyq_memory.h"
#include "common.h"

u8 *PsyqBzero(u8 *p, s32 n) {
    u8 *orig;
    if (p == 0) return 0;
    if (n <= 0) return 0;
    orig = p;
    do {
        *p = 0;
        n--;
        p++;
    } while (n > 0);
    return orig;
}
