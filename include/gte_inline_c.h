#ifndef TM3_GTE_INLINE_C_H
#define TM3_GTE_INLINE_C_H

#include "gte_macros.h"

/* PsyQ INLINE_C.H interface used by drawTerrainBackground. The regular build
 * assembles the processed commands directly. compare_background_sdk.py builds
 * the same source with Sony's header and processes its object with DMPSX. */
#define gte_ldv3c          gte_ldv3_contiguous
#define gte_stsxy3_ft4     gte_stsxy3_ft
#define gte_stsxy3_g4      gte_stsxy3_ft
#define gte_stsxy3_f4      gte_stsxy3_f

/* The SDK store forms take pointers. stszotz shifts SZ3 into ordering-table
 * units using a CPU register, which gives this renderer mixed-source credit. */
#undef gte_stopz
#define gte_stopz          gte_stopz_p
#undef gte_stszotz
#define gte_stszotz(r0) \
    __asm__ volatile("mfc2 $12, $19\n\tnop\n\tsra $12, $12, 2\n\tsw $12, 0(%0)" \
                     : : "r"(r0) : "$12", "memory")

/* INLINE_C.H supplies two explicit waits for both commands. */
#undef gte_avsz3
#define gte_avsz3() __asm__ volatile("nop\n\tnop\n\tcop2 0x158002d")
#undef gte_nclip
#define gte_nclip() __asm__ volatile("nop\n\tnop\n\tcop2 0x1400006")

#endif
