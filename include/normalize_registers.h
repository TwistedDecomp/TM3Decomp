#ifndef TM3_NORMALIZE_REGISTERS_H
#define TM3_NORMALIZE_REGISTERS_H
#include "common.h"

/* Private MSC02-derived ABI. The core consumes and replaces these registers,
 * preserves the output pointer in a1 and the caller's return address in a3,
 * and returns the squared length in v0. */
register s32 x __asm__("$8");
register s32 y __asm__("$9");
register s32 z __asm__("$10");
#endif
