#include "common.h"

s32 PsyqBcmp(u8 *a, u8 *b, s32 n) {
    while (*a++ == *b) {
        if (--n <= 0) {
            return 0;
        }
        b++;
    }
    a--;
    return *(volatile u8 *)a - *b;
}
