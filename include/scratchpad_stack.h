#ifndef TM3_SCRATCHPAD_STACK_H
#define TM3_SCRATCHPAD_STACK_H

/*
 * Scratchpad stack switch, used by main and stepEntityListsAndCollisions.
 *
 * These are the project's approved scratchpad-stack inline assembly sites.
 * Retail saves $sp (into a register in main, or into savedEntityStackPointer in
 * stepEntityListsAndCollisions), points $sp at the top of the 1 KiB scratchpad at 0x1F800400,
 * runs the scratchpad-hosted work, and restores $sp. Stock PsyQ C has no way
 * to assign $sp, and Sony's SetSp() is a library call that retail does not
 * make at either site.
 *
 * Other PlayStation games use macros of this kind. The spelling the TM3
 * programmers used is unknown, so these names are ours. The macros must not be
 * used to justify register pins, instruction rewrites or assembly elsewhere,
 * and a function that uses them does not count as assembly-free C.
 */
#define SCRATCHPAD_STACK_TOP 0x1F800400

/* Save $sp in savedStackPointer, then run on the scratchpad stack. */
#define SWITCH_TO_SCRATCHPAD_STACK(savedStackPointer) \
    { \
        __asm__ volatile("move %0,$29" : "=r"(savedStackPointer) : : "memory"); \
        __asm__ volatile("move $29,%0" : : "r"(SCRATCHPAD_STACK_TOP) : "memory"); \
    }

/* Return to the stack saved by SWITCH_TO_SCRATCHPAD_STACK. */
#define RESTORE_SAVED_STACK(savedStackPointer) \
    __asm__ volatile("move $29,%0" : : "r"(savedStackPointer) : "memory")

#endif
