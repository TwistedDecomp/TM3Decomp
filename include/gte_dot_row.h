#ifndef TM3_GTE_DOT_ROW_H
#define TM3_GTE_DOT_ROW_H

/* The operands are word-aligned padded vectors. The second word also sets
 * RT21 from the padding halfword, an observable GTE side effect. */
#define SET_DOT_ROW(xy, zPad) do { \
    __asm__ volatile("ctc2 $0,$2\n\tctc2 $0,$3\n\tctc2 $0,$4"); \
    gte_ldR11R12(xy); \
    gte_ldR13R21(zPad); \
} while (0)

#endif
