/*
 * Draft for func_80013DC4 (40 B, rotate SVECTOR by current GTE RT matrix into
 * s32[3] via mvmva 1,0,0,3,0 and swc2 $25..$27).
 *
 * Callers (3 binary sites across 2 files: testContactAgainstVehicle at
 * 0x8004ac78 and 0x8004acb8 in src/vehicle_contact_test.c; resolveVehicleCollision
 * at 0x80022dd4 in src/vehicle_pair_collision.c) pass (const s16 *input,
 * s32 *output) after loading the GTE rotation matrix via SetRotMatrix
 * (func_8005BB6C) and discard $v0; retail explicitly returns output via
 * `jr $ra; addu $v0, $a1, $zero`.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8)
 * (identical across PsyQ 4.1-4.6 and all tested -O1/-O2/-Os/scheduling flags):
 *   44 B draft vs 40 B retail: 1 / 10 exact instructions at retail offsets,
 *   13 / 40 identical individual bytes at retail offsets, 10 differing words,
 *   first at +0x00:
 *     retail: lwc2 $0,0($a0); lwc2 $1,4($a0); nop; nop; mvmva 1,0,0,3,0;
 *             swc2 $25..$27, 0/4/8($a1); jr $ra; addu $v0, $a1, $zero
 *     cc1psx: move $v0, $a1; lwc2 $0,0($a0); lwc2 $1,4($a0); nop; nop;
 *             mvmva 1,0,0,3,0; swc2 $25..$27, 0/4/8($v0); jr $ra; nop
 *   (Omitting the return value yields 40 / 40 B with 9 / 10 exact instructions,
 *   37 / 40 bytes, 1 differing word at +0x24: `nop` vs `addu $v0, $a1, $zero`.)
 *
 * PsyQ header / LIBGTE / TM1 evidence:
 *   PsyQ 4.4/4.7 INLINE_C.H gte_ldv0(), gte_rtv0(), and gte_stlvnl() match the
 *   GTE body (ASPSX 2.77 inserts the two hazard NOPs automatically), while
 *   PsyQ INLINE_A.H defines the assembler macro `nMVMVA 1,0,0,3,0` (two NOPs +
 *   mvmva). LIBGTE.LIB (2.60-4.70) ApplyRotMatrix (MTX_005.OBJ, 48 B; also in
 *   TM1 at 0x8015ce9c) uses lw/mtc2 + 1 nop + swc2 $9..$11 (IR1..IR3, clamped)
 *   + move $v0,$a1; jr $ra; nop rather than lwc2 + 2 nops + swc2 $25..$27
 *   (MAC1..MAC3, unclamped 32-bit). TM1's SIPS_600.07 has no game-code
 *   homologue. Classified as `coprocessor instructions` in
 *   docs/open_function_inventory.csv; matching `jr $ra; addu $v0, $a1, $zero`
 *   from C would require an artificial `$2` clobber pin or hand-coded return,
 *   so no macro exception is warranted.
 */
#include "common.h"
#include "gte_macros.h"

s32 *func_80013DC4(const s16 *input, s32 *output) {
    gte_ldv0(input);
    gte_rtv0();
    gte_stlvnl(output);
    return output;
}
