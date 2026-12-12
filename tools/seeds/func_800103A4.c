/*
 * Readable C + GTE reconstruction draft for func_800103A4 (0x800103A4, 960 B).
 *
 * Reachability & provenance:
 *   Unreferenced dead prototype in SCUS_942.49 (0 direct jal/j callers, 0 lui+
 *   addiu/ori address formations in .text, 0 data/table references). Live ice-
 *   shell rendering in src/vehicle_draw.c dispatches instead to the C+GTE
 *   replacement drawVehicleIceShell (src/vehicle_ice_draw.c).
 *
 * Distinguishing branches vs func_80010000 (932 B) and func_80010764 (952 B):
 *   1. Packet-buffer room check reserves `faceCount * 76 + 12` bytes
 *      (sizeof(POLY_FT4) + sizeof(POLY_G4) + sizeof(DR_MODE)), matching
 *      drawVehicleIceShell's intended dual-pass budget (`76 * n + 8`), though
 *      the unfinished body only emits POLY_FT3/POLY_FT4 packets (no POLY_G4 or
 *      DR_MODE is ever written).
 *   2. Applies branchless `shade = min(shade, 0x7F)` (`diff = s - 0x7F;
 *      s = (diff & (diff >> 31)) + 0x7F`) after packing $t2, matching
 *      drawVehicleIceShell and func_80010764.
 *   All 192 instructions after the special/translucent check are byte-identical
 *   (modulo branch/jump targets) to func_80010000 and func_80010764.
 *
 * Retail hand-written assembly evidence:
 *   Same as func_80010000 plus trapping `sub` (+0x058) and trapping `addi`
 *   (+0x098, +0x0A4) in the room check and shade clamp, explicit $at allocation
 *   (+0x0A8, +0x0B8), leaf $ra save in a 0x50 frame, and 25 out-of-line tail
 *   instructions placed AFTER `jr $ra; addiu $sp, 0x50`. Historical commit
 *   532d81da wrapped raw assembly with rewritten epilogues; not used here.
 */
#include "vehicle_prototype_draw.h"

void func_800103A4(s8 *order, u32 *entry, u8 **cursor, u8 *limit,
                   RenderVehicle *vehicle, s32 level) {
    PartList *list = vehicle->base.model.lists[level];
    u8 *out = *cursor;
    s32 difference, shade;

    if ((s32)((u32)out + list->faceCount * 76 + 12) >= (s32)limit) {
        *cursor = out;
        return;
    }
    difference = (s32)vehicle->base.renderShade - 127;
    shade = (difference & (difference >> 31)) + 127;
    drawPrototypeGeometry(order, entry, cursor, vehicle, level, shade);
}
