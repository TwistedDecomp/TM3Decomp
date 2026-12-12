#include "common.h"
extern u8 D_800D8540[]; extern u8 D_800D8360[];
s32 findPadPortIdentifier(u8 *a0) {
  u8 *t4 = D_800D8540; s32 a3 = 0x10; s32 t2 = 0; u8 *a2 = D_800D8360; u8 *t3 = a2 + 0x1E0; s32 ret;
  do {
    s32 a1 = 0;
    if (a0 == a2) { ret = a3; goto done; }
    { s32 t0 = t2; s32 t1 = a3; u8 *v1 = t4;
      do { u8 *v0 = (u8 *)(t0 + (s32)v1); if (a0 != v0) goto nextinner; ret = t1 | (a1 + 1); goto done; nextinner: a1 += 1; v1 += 0xF0; } while (a1 < 4); }
    a3 += 0x10; a2 += 0xF0; t2 += 0x3C0;
  } while ((s32)a2 < (s32)t3);
  ret = 0xFF;
done:
  return ret;
}
