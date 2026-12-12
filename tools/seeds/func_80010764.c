/*
 * Readable C + GTE reconstruction draft for func_80010764 (0x80010764, 952 B).
 *
 * Reachability & provenance:
 *   Unreferenced dead prototype in SCUS_942.49 (0 direct jal/j callers, 0 lui+
 *   addiu/ori address formations in .text, 0 data/table references). Live
 *   overlay rendering in src/vehicle_draw.c dispatches instead to the C+GTE
 *   replacement drawVehicleOverlay (src/vehicle_overlay_draw.c).
 *
 * Distinguishing branches vs func_80010000 (932 B) and func_800103A4 (960 B):
 *   1. Packet-buffer room check reserves `faceCount * 36 + 12` bytes
 *      (sizeof(POLY_G4) + sizeof(DR_MODE)), matching drawVehicleOverlay's
 *      intended overlay budget (`36 * n + 8`), though the unfinished body still
 *      emits POLY_FT3/POLY_FT4 packets (32/40 B) and never writes POLY_G4 or
 *      DR_MODE.
 *   2. Applies branchless `shade = min(shade, 0x7F)` (`diff = s - 0x7F;
 *      s = (diff & (diff >> 31)) + 0x7F`) after packing $t2, matching
 *      drawVehicleOverlay and func_800103A4.
 *   All 192 instructions after the special/translucent check are byte-identical
 *   (modulo branch/jump targets) to func_80010000 and func_800103A4.
 *
 * Retail hand-written assembly evidence:
 *   Same as func_80010000 plus trapping `addi` (+0x090, +0x09C) in the shade
 *   clamp, explicit $at allocation (+0x0A0, +0x0B0), leaf $ra save in a 0x50
 *   frame, and 25 out-of-line tail instructions placed AFTER `jr $ra; addiu
 *   $sp, 0x50`. Historical commit 532d81da wrapped raw assembly with rewritten
 *   epilogues; not used here.
 */
#include "vehicle_prototype_draw.h"

void func_80010764(s8 *order, u32 *entry, u8 **cursor, u8 *limit,
                   RenderVehicle *vehicle, s32 level) {
    PartList *list = vehicle->base.model.lists[level];
    u8 *out = *cursor;
    s32 difference, shade;

    if ((s32)((u32)out + list->faceCount * 36 + 12) >= (s32)limit) {
        *cursor = out;
        return;
    }
    difference = (s32)vehicle->base.renderShade - 127;
    shade = (difference & (difference >> 31)) + 127;
    drawPrototypeGeometry(order, entry, cursor, vehicle, level, shade);
}
