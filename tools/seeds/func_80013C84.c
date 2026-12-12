/*
 * vec32LengthQ12 (0x80013C84, 132 B) — Q12-rounded 3D vector length:
 * computes the exact 64-bit squared sum S = v[0]^2 + v[1]^2 + v[2]^2, rounds
 * S >> 12 (halfway toward +infinity, with trapping `add` in the delay slot at
 * +0x80), and tail-calls sqrtQ12 (func_80013BA0(S_q12, 12)) = floor(sqrt(S_q12 * 4096)).
 *
 * Precision behavior vs vec32Length (0x80013D08):
 *   - Collapses every vector with S < 2048 (|v| < 45.25, e.g. slip (30,20,0)) to 0.
 *   - Jumps discontinuously from 0 -> 64 at S = 2048 (e.g. (32,32,0), +42% over 45).
 *   - Quantizes all outputs to floor(64 * sqrt(k)); traps on Ov when
 *     bits [43:12] of S equal 0x7FFFFFFF with bit 11 == 1, breaks down via LZCR once
 *     S_q12 >= 0xC0000000 (|v| >= 3,632,374), and wraps to 0 at |v| = 4,194,304.
 *   - Only caller in SCUS_942.49 is func_80014710 (which has 0 checked callers).
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 156 / 132 B (+24 B), 39 differing
 * words (improved from 172 B / 43w; 148 B / 37w under PsyQ 4.6), first +0x00
 * (retail `lw $t1, 0($a0)` vs compiled `addiu $sp, $sp, -32`). Retail uses a
 * frameless tail call (`j func_80013BA0`), trapping `add` at +0x80, runtime
 * constant-12 `srlv`/`sllv`, and reversed `mflo; mfhi`.
 */
#include "vector_length.h"

typedef union {
    u64 whole;
    struct { u32 lo, hi; } words;
} SquareSum;

s32 func_80013C84(const s32 *v) {
    SquareSum sum;
    u32 lo;

    sum.whole = vectorProduct(v[0], v[0])
              + vectorProduct(v[1], v[1])
              + vectorProduct(v[2], v[2]);
    lo = sum.words.lo >> 11;
    return func_80013BA0(((lo >> 1) | (sum.words.hi << 20)) + (lo & 1u), 12);
}
