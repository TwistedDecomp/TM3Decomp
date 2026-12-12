/*
 * Readable C + GTE reconstruction draft for func_80010000 (0x80010000, 932 B).
 *
 * Reachability & provenance:
 *   Unreferenced dead prototype in SCUS_942.49 (0 direct jal/j callers, 0 lui+
 *   addiu/ori address formations in .text, 0 function-pointer table hits). The
 *   sole data word equal to 0x80010000 (0x80087B1C, D_80087B18+4) is SN Systems
 *   LIBSN.LIB SNMAIN's __text section-boundary symbol, and asm/header.s holds
 *   the PS-X EXE t_addr load address; neither calls func_80010000. Live vehicle
 *   rendering in src/vehicle_draw.c dispatches instead to the C+GTE replacement
 *   drawVehicleParts (src/vehicle_parts_draw.c).
 *
 * Family relationship (0x80010000 / 0x800103A4 / 0x80010764):
 *   All three routines share an identical 19-instruction prologue and an
 *   identical 192-instruction body + out-of-line tail, differing only in:
 *     1. Packet-buffer room check:
 *          func_80010000: faceCount * 40         (sizeof(POLY_FT4))
 *          func_800103A4: faceCount * 76 + 12    (POLY_FT4 + POLY_G4 + DR_MODE)
 *          func_80010764: faceCount * 36 + 12    (POLY_G4 + DR_MODE)
 *     2. Shade clamp on vehicle->shade ($t8):
 *          func_80010000: none (unclamped)
 *          func_800103A4 & func_80010764: branchless min(shade, 0x7F)
 *
 * Retail hand-written assembly features & prototype quirks preserved in notes:
 *   - Uses trapping MIPS add/addi (+0x050, +0x0D4, +0x184, +0x1B4, +0x1E4,
 *     +0x1EC, +0x2F4, +0x2F8, +0x304), explicit $at register usage (+0x08C,
 *     +0x09C), manual load-delay nops, zero-op `addiu $s2, $s2, 0`, leaf $ra
 *     save in a 0x50 frame, and out-of-line cold tails (.L80010340 POLY_FT3,
 *     .L80010388 double-sided bypass) placed AFTER `jr $ra; addiu $sp, 0x50`.
 *   - Packs $t2 = (s<<16)|(s<<8)|s | (special ? 0x02000000 : 0), then clobbers
 *     $t2 with `lb $t2, 0x17($s2)` and ORs raw scalar $t8 into face word 0.
 *   - Scratchpad matrix selector (0x1E-stride unpadded 30 B matrices; unaligned
 *     lw at +0x12/+0x16/+0x1A and screen cache at unaligned 0x1F8000D2) omits
 *     branches to the merge label after cases 0..3, so all kind >= 0 fall
 *     through to 0x1F800096.
 *   - Historical note: archived commit 532d81da wrapped the raw disassembly in
 *     whole-function __asm__ with rewritten epilogues; not used here.
 */
#include "vehicle_prototype_draw.h"

void func_80010000(s8 *order, u32 *entry, u8 **cursor, u8 *limit,
                   RenderVehicle *vehicle, s32 level) {
    PartList *list = vehicle->base.model.lists[level];
    u8 *out = *cursor;

    if ((s32)((u32)out + list->faceCount * 40) >= (s32)limit) {
        *cursor = out;
        return;
    }
    drawPrototypeGeometry(order, entry, cursor, vehicle, level, vehicle->base.renderShade);
}
