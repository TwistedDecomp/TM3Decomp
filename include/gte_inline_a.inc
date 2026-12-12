# PsyQ INLINE_A.H command forms that include the two COP2 hazard nops.
# Kept separate from include/gte_macros.inc because `make split` (splat)
# regenerates include/gte_macros.inc unconditionally.
.macro nMVMVA sf, mx, v, cv, lm
    nop
    nop
    mvmva \sf, \mx, \v, \cv, \lm
.endm

.macro nSQR sf
    nop
    nop
    sqr \sf
.endm

# GAS folds macro names to lowercase, so nOP alone would shadow nop.
.macro gte_nOP sf
    nop
    nop
    op \sf
.endm

.macro nGPF sf
    nop
    nop
    gpf \sf
.endm

.macro nGPL sf
    nop
    nop
    gpl \sf
.endm
