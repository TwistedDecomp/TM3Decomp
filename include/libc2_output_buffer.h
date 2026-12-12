#ifndef TM3_LIBC2_OUTPUT_BUFFER_H
#define TM3_LIBC2_OUTPUT_BUFFER_H

#include "common.h"

/* Static storage in LIBC2's PUTCHAR member, shared by its three routines. */
extern s32 column, bcnt;
extern u8 pbuf[32];
extern s32 write(s32 fd, void *buffer, s32 bytes);

#endif
