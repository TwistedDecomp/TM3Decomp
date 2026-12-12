#ifndef TM3_FORMAT_SPEC_H
#define TM3_FORMAT_SPEC_H

#include "common.h"

/* The twelve-byte defaults store the sign beside the option bits. */
typedef struct {
    u32 leftAlign : 1;
    u32 showPlus : 1;
    u32 alternate : 1;
    u32 zeroPad : 1;
    u32 hasPrecision : 1;
    u32 shortArgument : 1;
    u32 longArgument : 1;
    u32 capitalL : 1;
    u8 sign;
    s32 width, precision;
} FormatSpec;

extern const FormatSpec defaultFormatSpec;

#endif
