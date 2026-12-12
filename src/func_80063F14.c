// @STATE: TRUE MATCH (cont.190h) — REAL PsyQ 4.4 cc1psx + '-O2 -G 8 -mno-split-addresses'; switch table compiler-emitted, linked at the ROM slot (yaml .rodata @0x79CA0 = jtbl_800894A0).
#include "pad_alignment.h"

/* CARVED cont.168. External jump table jtbl_800894A0 (INDEXED-lw form). cc1 emits an
 * inline `$L10: .word` table accessed via `lw $2,$L10($2)`; the target uses the external
 * table with no inline copy. Extended the maspsx --external-jtbl lever (previously la-form
 * only, cont.129 updateDelayedCallback) to also rewrite the `lw $rD,$LN($rI)` access -> external
 * SYM and drop the inline table; gas then expands to lui %hi/addu/lw %lo = target form.
 * Manual full-build proof MATCHED first (object cdiff lies for jtbl placement), then the
 * lever reproduced it. Recipe: MASPSX_func_80063F14 = --external-jtbl=jtbl_800894A0
 * (default CFLAGS, no -mdebuga). Full make check MATCH; corpus_guard 865/865.
 */

u8 PadInfoAct(s32 socket, s32 index, s32 field) {
    PadPort *port = _padFuncPort2Info(socket);
    if (index < 0) {
        return port->actuatorCount;
    }
    if (index < port->actuatorCount) {
        Actuator *actuator = &port->actuators[index];
        switch (field - 1) {
        case 0: return actuator->function;
        case 1: return actuator->subtype;
        case 2: return actuator->size;
        case 3: return actuator->current;
        case 4: return actuator->sign;
        }
    }
    return 0;
}
