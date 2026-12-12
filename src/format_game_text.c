#include "common.h"

typedef char *va_list;
#define va_start(ap, last) ((ap) = (va_list)&(last) + ((sizeof(last) + 3) & ~3))

extern s32 formatGameString(char *dst, const char *format, va_list ap);

s32 formatGameText(char *dst, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    return formatGameString(dst, format, ap);
}
