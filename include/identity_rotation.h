#ifndef TM3_IDENTITY_ROTATION_H
#define TM3_IDENTITY_ROTATION_H

/*
 * Identity rotation, written as six fixed instructions.
 *
 * MIXED-SOURCE EXCEPTION (owner decision, 2026-11-21): approved at the
 * thirteen confirmed retail sites listed in docs/BYTE_MATCH_AUDIT.md. Each
 * function must be verified individually and recorded in
 * docs/mixed_source_audit.csv; it earns no assembly-free C credit. The macro
 * covers this matrix initialization only and does not authorize register
 * pins, instruction rewrites or other assembly.
 *
 * What retail shows. Thirteen functions contain exactly this sequence, with
 * only the pointer register changing ($v0, $v1, $a2, $s0 or $s2):
 *
 *     li   $t0,4096
 *     sw   $zero,4(p)
 *     sw   $zero,12(p)
 *     sw   $t0,0(p)
 *     sw   $t0,8(p)
 *     sh   $t0,16(p)
 *
 * It writes the 3x3 fixed-point identity as four words and a halfword. The
 * order never varies and nothing is ever scheduled into it, the constant is
 * always in $t0 whatever other registers are free, and the surrounding code
 * keeps $t0 clear. Compiled C stores (see setIdentityRotation in
 * effect_matrix.h) use the first free register and are interleaved with their
 * neighbours. That the original was inline assembly is an inference from
 * these facts; the original macro's name and text are unknown.
 */
#define SET_IDENTITY_ROTATION(rotation) \
    __asm__ volatile("li $8,4096\n\tsw $0,4(%0)\n\tsw $0,12(%0)\n\tsw $8,0(%0)\n\tsw $8,8(%0)\n\tsh $8,16(%0)" \
                     : : "r"(rotation) : "$8", "memory")

#endif
