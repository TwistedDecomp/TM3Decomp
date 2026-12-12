/*
 * Draft placeholder for func_8001E47C (0x8001E47C, 32 B) — NOT a standalone
 * C-callable function.
 *
 * Retail control flow (asm/func_8001E470.s:20-29):
 *   Reached exclusively via `j func_8001E47C` from func_8001E430 (VectorNormalS
 *   analog) and direct fallthrough from func_8001E470 (VectorNormalSS analog),
 *   with zero external callers in SCUS_942.49. Saves caller $ra in $a3, calls
 *   internal core func_8001E49C with ($t0, $t1, $t2) live, stores 16-bit
 *   results to 0/2/4($a1), and returns via `jr $a3; nop` with squared length
 *   in $v0.
 *
 * Preserved as a buildable C representation alongside the other four inventory
 * labels in tools/seeds/vector_normalize.h. Stock 4.4 -O2 -G 8 | ASPSX 2.77
 * emits 280 / 32 B (70w diff, first +0x00) because C cannot express the
 * fallthrough entry or `$t0..$t2` / `$a3` internal register ABI.
 */
#include "vector_normalize.h"

s32 func_8001E47C(s16 x, s16 y, s16 z, TransformAxis *output) {
    TransformVector unit;
    u32 squaredLength = normalizeComponents(x, y, z, &unit);

    output->x = unit.x;
    output->y = unit.y;
    output->z = unit.z;
    return squaredLength;
}
