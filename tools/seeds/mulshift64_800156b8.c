/*
 * Seed for func_800156B8 (108 B, 64-bit rounded fixed-point multiply-shift).
 *
 * Reclassified from hand-written assembly to C candidate: retail emits verbatim
 * GCC mulsidi3 + adddi3 + inline ashrdi3 (27 / 27 exact opcodes, `mfhi` before
 * `mflo`). Binary scan confirms 0 direct `jal`/`j` callers and 0 indirect word
 * references in SCUS_942.49 (dead helper immediately following multiplyShiftRounded).
 *
 * Defined-shift source (this file, explicit 5-bit and 6-bit shift masks modeling
 * R3000A `sllv` and inline `ashrdi3` shift counts, including the signed `-2^31`
 * rounding term at shift == 0 and shift == 32):
 *   - Stock PsyQ 4.1-4.6 (-O2 -G 8) + ASPSX 2.77: 112 / 108 B (+4 B), 26w diff
 *     (24 opcode diffs, first diff +0x008 `andi` mask; matches +0x00..+0x04).
 *   - Historical gcc-2.6.3 (-O2 -G 8) + ASPSX 2.77: 112 / 108 B (+4 B), 27w diff
 *     (25 opcode diffs, first diff +0x004).
 *   - Alternative defined form `rounded = (s64)half + product; return rounded >> (shift & 63u);`:
 *     116 B (+8 B) / 28w under PsyQ 4.1-4.5 and gcc-2.6.3; 112 B (+4 B) / 27w under 4.6.
 *
 * Historical unmasked compiler evidence (`(1 << (shift - 1)) + product` >> `shift`):
 *   - Stock PsyQ 4.1-4.5 (-O2 -G 8) + ASPSX 2.77: 108 / 108 B (+0 B), 27 / 27
 *     exact opcodes, 18w diff (first +0x004). In `mips.md`, `mulsidi3_internal`
 *     constrains its output to `"=x"` (`MD_REGS`), so with 1 `MD_REGS` ref and
 *     1 `GR_REGS` ref, `regclass` keeps `product` in `HI/LO`, leaving `$a0/$a1`
 *     free for `1 << (shift - 1)` / `shift - 1` and causing `reload` to spill
 *     `$t0/$t1` instead of `$t2/$t3`.
 *   - Stock PsyQ 4.6 (-O2 -G 8): 104 / 108 B (-4 B), 20w diff (first +0x004).
 *   - Historical gcc-2.6.3 (-O2 -G 8): 108 / 108 B (+0 B), 7w diff (matches +0x00
 *     and all 19 trailing words +0x20..+0x68 bit-for-bit, including `$t0`, `$a3`,
 *     and `$t2/$t3`), because 2.6.3 `mulsidi3` constrains output to `"=d"`
 *     (`GR_REGS`, allocated to `$a0/$a1`), occupying `$a0/$a1` during `shift - 1`
 *     and `1 << (shift - 1)` and forcing `ashrdi3` reload past `$t0` to `$t2/$t3`.
 *   - RTL-guided unmasked tests under stock PsyQ 4.4:
 *       * In-place `product += (1 << (shift - 1));`: gives `product` 2 `GR_REGS`
 *         refs vs 1 `MD_REGS` ref -> allocates `product` to `$a0/$a1`, matches
 *         +0x00..+0x0C (`$t0`, `$a3`) and schedules `mfhi`/`mflo` to +0x18..+0x1C
 *         (104 B, 21w, first +0x010).
 *       * Loop-weighted `do { rounded = half + product; } while (0);`: reaches
 *         108 / 108 B, 23 / 27 exact words (4w diff, 0 opcode diffs, first +0x010),
 *         differing only in `$v0/$v1` <-> `$a0/$a1` swap between `half` and `product`
 *         because `extendsidi2` (`half`, 9 refs / 8 insns) always outranks `product`
 *         (3-4 refs / 9-10 insns) in `local-alloc.c:QTY_CMP_PRI` and `mulsidi3`
 *         suggests `$a0` (`$4`) for `product`.
 *
 * Runtime verification against retail SCUS_942.49 across 117 (value, scale,
 * shift) combinations (shifts 0, 1, 12, 18, 31, 32, 33, 63, UINT_MAX; signed,
 * negative, INT_MAX^2, INT_MIN^2, INT_MIN*INT_MAX): 117 / 117 exact 64-bit
 * matches, explicitly confirming the signed -2^31 rounding term at shift 0 & 32.
 */
#include "rounded_multiply.h"

/* The 64-bit form of the rounded multiply: (value * scale + half) >> shift. */
s64 func_800156B8(s32 value, s32 scale, u32 shift) {
    s64 product = (s64)value * scale;
    s32 half = (s32)(1u << ((shift - 1u) & 31u));

    product += half;
    return product >> (shift & 63u);
}
