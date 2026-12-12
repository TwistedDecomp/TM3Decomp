#include "psyq_memory.h"
#include "common.h"

extern s32 PsyqStrlen(const s8 *text);

/* PsyQ LIBC2 strcat rejects strings that share a terminator. */
s8 *PsyqStrcat(s8 *dst, const s8 *src) {
    if (!dst) {
        return 0;
    }
    if (src) {
        s8 *dstEnd = dst + PsyqStrlen(dst);
        if (dstEnd != src + PsyqStrlen(src)) {
            s8 *start = dst;
            s32 c;
            while (*dst++) {
            }
            dst--;
            do {
                c = *(u8 *)src++;
                *dst++ = c;
            } while (c);
            return start;
        }
    }
    return 0;
}
