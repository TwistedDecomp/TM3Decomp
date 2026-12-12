/*
 * dotVec32By32 (0x80013B18, 136 B) — rounded Q12 dot product of two 32-bit
 * vectors. Within the checked SCUS_942.49 reference patterns (0 direct jal/j
 * callers, 0 lui+addiu/ori pairs within 12 instructions, 0 aligned 32-bit words
 * equal to 0x80013B18), no caller was found; no gameplay role is attributed.
 *
 * Retail comparison with dotVec32By16 (asm/func_80013A90.s vs func_80013B18.s):
 *   31 / 34 instructions are bit-for-bit identical; only the three `$a1` loads
 *   change from `lh 0/2/4($a1)` to `lw 0/4/8($a1)`. Accumulates three signed
 *   64-bit products modulo 2^64 (on 3 * INT_MIN^2, the 64-bit accumulator
 *   wraps modulo 2^64 to 0xC000000000000000, whose 32-bit rounded return value
 *   is 0), rounds halfway toward +infinity, and traps via `add $v0, $v0, $t0`
 *   (+0x84) when ((sum >> 12) & 0xFFFFFFFF) == 0x7FFFFFFF and bit 11 == 1.
 *
 * Concrete byte-matching lead under stock PsyQ 4.4 (-O2 -G 8 | ASPSX 2.77):
 *   - 64-bit u64 accumulation + union lo/hi extraction (this draft):
 *       148 / 136 B (+12 B), 37 differing words, first +0x00 (retail `lw $t2,
 *       0($a0)` vs compiled `lw $v1, 0($a0)`). Improves on prior roundedQ12
 *       draft (164 B, 41w) and beats explicit separate lo/hi+sltu carry in C
 *       (168 B, 42w). Same four checked-toolchain blockers (PsyQ 4.1-4.6
 *       cc1psx / old-gcc + ASPSX 2.77) as func_80013A90.
 */
#include "vector_length.h"

typedef union {
    u64 whole;
    struct { u32 lo, hi; } words;
} DotAccumulator;

s32 func_80013B18(const s32 *a, const s32 *b) {
    DotAccumulator sum;
    u32 lo;

    sum.whole = vectorProduct(a[0], b[0])
              + vectorProduct(a[1], b[1])
              + vectorProduct(a[2], b[2]);
    lo = sum.words.lo >> 11;
    return (s32)(((lo >> 1) | (sum.words.hi << 20)) + (lo & 1u));
}
