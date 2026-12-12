/*
 * dotVec32By16 (0x80013A90, 136 B) — rounded Q12 dot product of a 32-bit
 * vector and a 16-bit Q12 axis/normal (30 direct jal callers in SCUS_942.49,
 * including contact collision, suspension springs, wheel friction, drive load,
 * vehicle pair collision, projectiles, and map segment projection).
 *
 * Retail behavior (asm/func_80013A90.s):
 *   - Forms three signed 64-bit products (s64)a[i] * (s32)b[i] and accumulates
 *     their exact 64-bit two's-complement sum (lo/hi with sltu carry), so large
 *     opposite-sign components cancel in full 64-bit precision before rounding.
 *   - Extracts bits [43:12] and adds bit 11 (round-half-toward-+infinity:
 *     +2048 -> +1, -2048 -> 0, -2049 -> -1, -6144 -> -1).
 *   - Delay slot uses trapping signed `add $v0, $v0, $t0` (+0x84), which raises
 *     a MIPS-I overflow exception when bits [43:12] equal 0x7FFFFFFF and bit 11 == 1
 *     (this C draft wraps to 0x80000000 on that rare trap case and matches
 *     retail on every non-trapping case).
 *
 * Concrete byte-matching lead under stock PsyQ 4.4 (-O2 -G 8 | ASPSX 2.77):
 *   - 64-bit u64 accumulation + union lo/hi extraction (this draft):
 *       148 / 136 B (+12 B), 37 differing words, first +0x00 (retail `lw $t2,
 *       0($a0)` vs compiled `lh $v1, 0($a1)`). Improves on prior roundedQ12
 *       draft (164 B, 41w) and beats explicit separate lo/hi+sltu carry in C
 *       (168 B, 42w) because GCC already lowers u64 adddi3 to addu/sltu/addu.
 *   - Checked-toolchain blockers (PsyQ 4.1-4.6 cc1psx / old-gcc + ASPSX 2.77):
 *     trapping `add` at +0x84, reversed-order & reversed-endianness
 *     `mflo $v1; mfhi $v0` + `mflo $t6; mfhi $t7`, runtime variable shift
 *     computation of constant 12 (`32-12`, `12-1`, `srlv`/`sllv`), and
 *     zero-nop 2-cycle `mfhi -> mult` pipelining.
 */
#include "vector_length.h"

typedef union {
    u64 whole;
    struct { u32 lo, hi; } words;
} DotAccumulator;

s32 func_80013A90(const s32 *a, const s16 *b) {
    DotAccumulator sum;
    u32 lo;

    sum.whole = vectorProduct(a[0], b[0])
              + vectorProduct(a[1], b[1])
              + vectorProduct(a[2], b[2]);
    lo = sum.words.lo >> 11;
    return (s32)(((lo >> 1) | (sum.words.hi << 20)) + (lo & 1u));
}
