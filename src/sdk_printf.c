#include "common.h"

extern int prnt(s32 stream, const char *format, void *arguments);

/*
 * PsyQ LIBC2's printf wrapper captures the three variable arguments delivered
 * in a1-a3 and presents them, followed by any stack arguments, to prnt as one
 * contiguous word list.  Public callers retain the usual unprototyped or
 * variadic declaration; these named words describe the wrapper's ABI entry.
 */
int PsyqPrintf(const char *format, s32 arg1, s32 arg2, s32 arg3) {
    s32 *arguments = (s32 *)(&format + 1);

    arguments[0] = arg1;
    arguments[1] = arg2;
    arguments[2] = arg3;
    return prnt(1, format, arguments);
}
