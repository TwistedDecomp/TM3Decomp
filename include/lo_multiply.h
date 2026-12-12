#ifndef TM3_LO_MULTIPLY_H
#define TM3_LO_MULTIPLY_H

/*
 * Asynchronous HI/LO square multiply and deferred LO read for
 * checkEntityGridCollisions (0x8004A82C).
 *
 * MIXED-SOURCE EXCEPTION (owner decision, 2026-12-08): approved at the
 * confirmed retail collision-grid site (0x8004A82C). Verified individually and
 * recorded in docs/mixed_source_audit.csv; it earns no assembly-free C or
 * C+GTE credit. The macros cover only this multiply/LO-read overlap and do not
 * authorize register pins, instruction rewrites or other assembly.
 *
 * What retail shows. Retail starts `mult $v0, $v0` before loading the GTE
 * `sqr 0` inputs and checking both negative-radius guards, then reads
 * `mflo $v1` immediately after the three `mfc2` MAC reads and before the two
 * `addu` distance sums. Stock PsyQ 4.4 either emits `mflo` before `mtc2` or
 * reloads `mflo $t0` immediately before `slt` after both additions. The same
 * multiply, GTE square, MAC read and `mflo $v1` ordering appears in TM3,
 * 3Xtreme and TM4. The original macro spelling is unknown, so these names are
 * ours.
 */
#define START_SQUARE_LO(value) \
    __asm__ volatile("mult %0, %0" : : "r"(value))

#define READ_LO(result) \
    __asm__ volatile("mflo %0" : "=r"(result))

#endif
