/*
 * vec32Length (0x80013D08, 92 B) — exact 3D integer vector length
 * floor(sqrt(v[0]^2 + v[1]^2 + v[2]^2)) via full 64-bit squared sum passed to
 * sqrt64Fixed (func_80013C00) with fractionalBits = 0.
 *
 * All live vector-length / normalization callers in SCUS_942.49 use this path
 * (4 direct jal callers: func_800146A4 [15 callers incl. wheel friction,
 * contact springs, contact setup, map collision] and 3 direct calls in
 * applyContactFriction).
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 140 / 92 B (+48 B), 35 differing
 * words (improved from 144 B / 36w; 132 B / 33w under PsyQ 4.6), first +0x00
 * (retail `lw $t1, 0($a0)` vs compiled `addiu $sp, $sp, -32`). Checked
 * PsyQ 4.1-4.6 compilers cannot emit retail's frameless tail call
 * (`j func_80013C00`) or reversed/odd-even `mflo $a1; mfhi $a0` /
 * `mflo $t3; mfhi $t4`.
 */
#include "vector_length.h"

typedef union {
    u64 whole;
    struct { u32 lo, hi; } words;
} SquareSum;

s32 func_80013D08(const s32 *v) {
    SquareSum sum;

    sum.whole = vectorProduct(v[0], v[0])
              + vectorProduct(v[1], v[1])
              + vectorProduct(v[2], v[2]);
    return func_80013C00(sum.words.hi, sum.words.lo, 0);
}
