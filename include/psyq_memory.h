#ifndef TM3_PSYQ_MEMORY_H
#define TM3_PSYQ_MEMORY_H

#include "common.h"

void *memcpy(void *destination, const void *source, u32 size);
void *memset(void *destination, s32 value, u32 size);

s8 *PsyqStrcat(s8 *destination, const s8 *source);
u8 *PsyqBzero(u8 *destination, s32 count);

#endif
