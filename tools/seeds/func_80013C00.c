/*
 * sqrt64Fixed (0x80013C00, 132 B) — 64-bit (high:low) fixed-point square root
 * using PS1 GTE LZCS/LZCR ($30/$31) on `high` to skip leading sign-bit pairs
 * and run ((fractionalBits >> 1) + 32 - leading/2) restoring digit iterations
 * (called via tail-jump from vec32Length with fractionalBits = 0 to compute
 * exact floor(sqrt((high << 32) | low))).
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 152 / 132 B (+20 B), 38 differing
 * words (improved from 264 B / 66w by using gte_ldlzcs/gte_stlzcr), first
 * +0x00 (retail `mtc2 $a0, $30` vs compiled `move $t0, $a0`). Retail uses
 * trapping `sub` at +0x1C and +0x2C and unmasked `sllv`/`srlv`.
 */
#include "vector_length.h"
#include "gte_macros.h"

s32 func_80013C00(u32 high, u32 low, u32 fractionalBits) {
    s32 leading;
    u32 pairs, shift, digits;
    u32 root = 0, remainder = 0;

    gte_ldlzcs(high);
    gte_stlzcr(leading);
    pairs = (u32)(leading >> 1);
    digits = (fractionalBits >> 1) + 32 - pairs;
    shift = pairs << 1;
    high = (high << (shift & 31u)) | (low >> ((32u - shift) & 31u));
    low <<= shift & 31u;
    do {
        u32 trial;
        remainder |= high >> 30;
        high = (high << 2) | (low >> 30);
        low <<= 2;
        root <<= 1;
        trial = (root << 1) + 1;
        if ((s32)remainder >= (s32)trial) {
            remainder -= trial;
            root++;
        }
        remainder <<= 2;
    } while (--digits != 0);
    return root;
}
