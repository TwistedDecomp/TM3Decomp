/*
 * func_80014144 (0x80014144, 416 B) — three-angle Q12 rotation matrix helper
 * matching Rx(xAngle) * Ry(yAngle) * Rz(zAngle) in 8 of 9 entries, with a
 * retail register-clobber anomaly in matrix[0][1]:
 *   At 0x80014258 (`mfc2 $a1, $10`), batch 3 overwrites $a1 (which previously
 *   held cosY) with cosZSinXSinY before batch 4 loads IR1 from $a1 at
 *   0x80014264 (`mtc2 $a1, $9`), so m[1] computes -((sinZ * cosZSinXSinY)>>12)
 *   instead of -((sinZ * cosY)>>12).
 *
 * Reachability: 0 matches under the checked SCUS_942.49 reference scans
 * (direct jal/j, lui+addiu/ori pairs within 12 insns, aligned 32-bit words);
 * no gameplay role is attributed and the retail symbol name is retained.
 *
 * Observable CPU + GTE behavior (verified across 5,832 paired runs):
 *   - Writes only m[0..8] via 4 packed sw + 1 sh; preserves pad (+0x12) and
 *     translation t[0..2] (+0x14..+0x1F); returns matrix in $v0.
 *   - Uses four gte_gpf12() (`gpf 1`) batches, loading all four IR0..IR3 on
 *     every batch (no pre-call IR3 dependency; 4 shifts overwrite all RGB0..2
 *     using RGBC.code):
 *       IR0 = sinZ; IR1/MAC1 = (sinZ*cosZSinXSinY)>>12;
 *       IR2/MAC2 = (sinZ*sinXSinY)>>12; IR3/MAC3 = (sinZ*cosXSinY)>>12;
 *       RGB0..2 = batch 2/3/4 clamped colors + RGBC.code; FLAG = batch 4 flags.
 *   - Remaining observable difference: on INT_MIN for xAngle, yAngle, or
 *     zAngle, retail's trapping `add` raises MIPS-I Ov; this unsigned C draft
 *     wraps cleanly to angle 0.
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 412 / 416 B (-4 B), 96 differing
 * words (improved from 524 B / 130w; zero stack frame), first +0x04 (retail
 * `lui $v1, 0x8008` vs compiled `sra $t3, $a2, 0x1f`; +0x00 `move $v0, $a3`
 * matches). Retail uses 15 trapping `add`/`sub`/`neg` instructions and
 * explicit `$at` register allocation.
 */
#include "axis_rotation.h"
#include "gte_macros.h"

Matrix *func_80014144(s32 xAngle, s32 yAngle, s32 zAngle, Matrix *matrix) {
    EffectMatrix *out = (EffectMatrix *)matrix;
    u32 zMask = rotationSignMask(zAngle);
    u32 zPair = rotationPairAbs(zAngle, zMask);
    u32 yMask = rotationSignMask(yAngle);
    u32 yPair = rotationPairAbs(yAngle, yMask);
    u32 xMask = rotationSignMask(xAngle);
    u32 xPair = rotationPairAbs(xAngle, xMask);
    s32 sinZ = rotationSignedSin(zPair, zMask);
    s32 cosZ = (s16)(zPair >> 16);
    s32 sinY = rotationSignedSin(yPair, yMask);
    s32 cosY = (s16)(yPair >> 16);
    s32 sinX = rotationSignedSin(xPair, xMask);
    s32 cosX = (s16)(xPair >> 16);
    s32 cosXSinY, cosXSinZ, cosXCosZ;
    s32 sinXSinY, sinXSinZ, sinXCosZ;
    s32 cosZCosY, cosZSinXSinY, cosZCosXSinY;
    s32 sinZClobbered, sinZSinXSinY, sinZCosXSinY;
    s32 m12;

    /* Batch 1: cosX * (sinY, sinZ, cosZ) */
    gte_ldir0(cosX);
    gte_ldir1(sinY);
    gte_ldir2(sinZ);
    gte_ldir3(cosZ);
    gte_gpf12();
    out->rotation.last = (s16)((cosY * cosX) >> 12);
    gte_stir1(cosXSinY);
    gte_stir2(cosXSinZ);
    gte_stir3(cosXCosZ);

    /* Batch 2: sinX * (sinY, sinZ, cosZ) */
    gte_ldir0(sinX);
    gte_ldir1(sinY);
    gte_ldir2(sinZ);
    gte_ldir3(cosZ);
    gte_gpf12();
    m12 = (s32)(0u - (u32)((cosY * sinX) >> 12));
    gte_stir1(sinXSinY);
    gte_stir2(sinXSinZ);
    gte_stir3(sinXCosZ);

    /* Batch 3: cosZ * (cosY, sinXSinY, cosXSinY) */
    gte_ldir0(cosZ);
    gte_ldir1(cosY);
    gte_ldir2(sinXSinY);
    gte_ldir3(cosXSinY);
    gte_gpf12();
    gte_stir1(cosZCosY);
    gte_stir2(cosZSinXSinY);
    gte_stir3(cosZCosXSinY);

    /*
     * Batch 4: preserves retail's $a1 clobber from batch 3 (IR1 receives
     * cosZSinXSinY rather than cosY), reproducing both matrix[0][1] and
     * all post-call GTE registers/FLAG.
     */
    gte_ldir0(sinZ);
    gte_ldir1(cosZSinXSinY);
    gte_ldir2(sinXSinY);
    gte_ldir3(cosXSinY);
    gte_gpf12();
    out->rotation.pairs[1] = ((u32)sinY & 0xFFFFu) | (((u32)(cosZSinXSinY + cosXSinZ) & 0xFFFFu) << 16);
    gte_stir1(sinZClobbered);
    out->rotation.pairs[0] = ((u32)cosZCosY & 0xFFFFu) | (((0u - (u32)sinZClobbered) & 0xFFFFu) << 16);
    gte_stir2(sinZSinXSinY);
    gte_stir3(sinZCosXSinY);

    out->rotation.pairs[2] = ((u32)(cosXCosZ - sinZSinXSinY) & 0xFFFFu) | (((u32)m12 & 0xFFFFu) << 16);
    out->rotation.pairs[3] = ((u32)(sinXSinZ - cosZCosXSinY) & 0xFFFFu) | (((u32)(sinXCosZ + sinZCosXSinY) & 0xFFFFu) << 16);
    return matrix;
}
