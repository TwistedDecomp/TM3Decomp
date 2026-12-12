/*
 * sqrtQ12 (0x80013BA0, 96 B) — fixed-point Q12 square root
 * floor(sqrt(value * 4096)) for value in [0..0xBFFFFFFF] using PS1 GTE
 * LZCS/LZCR ($30/$31) to skip leading sign-bit pairs and run (22 - leading/2)
 * restoring digit iterations (values >= 0xC0000000 have LZCR >= 2 leading 1s
 * and shift off top bits: 0xC0000000 -> 0, 0xFFFFFFFF -> 63; 2nd argument
 * unused; 4 live callers in vehicle_contact_setup.c + tail-call from
 * vec32LengthQ12).
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 104 / 96 B (+8 B), 26 differing
 * words (improved from 212 B / 53w by using gte_ldlzcs/gte_stlzcr), first
 * +0x00 (retail `mtc2 $a0, $30` vs compiled `move $a3, $zero`). Retail uses
 * trapping `sub $a1, $a1, $t3` at +0x18 and unmasked `sllv`.
 */
#include "vector_length.h"
#include "gte_macros.h"

s32 func_80013BA0(u32 value, s32 unusedFractionalBits) {
    s32 leading;
    u32 pairs, digits;
    u32 root = 0, remainder = 0;

    gte_ldlzcs(value);
    gte_stlzcr(leading);
    pairs = (u32)(leading >> 1);
    digits = 22 - pairs;
    value <<= (pairs << 1) & 31u;
    do {
        u32 trial;
        remainder |= value >> 30;
        value <<= 2;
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
