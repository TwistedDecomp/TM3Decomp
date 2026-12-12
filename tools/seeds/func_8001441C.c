/*
 * setRotationMatrixXY (0x8001441C, 228 B) — combined Q12 rotation
 * Ry(yAngle) * Rx(xAngle) (applies X spin first, then Y steering):
 *   [  cosY,   (sinX * sinY) >> 12,  (cosX * sinY) >> 12 ]
 *   [     0,                  cosX,                -sinX ]
 *   [ -sinY,   (sinX * cosY) >> 12,  (cosX * cosY) >> 12 ]
 *
 * Called at 9 direct jal sites (3 each in drawVehicleParts, drawVehicleIceShell,
 * drawVehicleOverlay) to orient front-right (spin, steer), mirrored front-left
 * (-spin, steer + 0x800), and mirrored rear-left (-spin, 0x800) wheels.
 * Note Ry(steer + 180) * Rx(-spin) == Ry(steer) * Rx(+spin) * Ry(180), which
 * flips the single-sided wheel mesh 180 deg around Y for the left side while
 * keeping forward axle spin direction identical to the right side.
 *
 * Observable CPU + GTE behavior (verified across 2,880 paired runs):
 *   - Writes only m[0..8] via 4 packed sw + 1 sh; preserves pad (+0x12) and
 *     translation t[0..2] (+0x14..+0x1F); returns matrix in $v0 (0/9 callers
 *     consume $v0).
 *   - Uses two gte_gpf12() (`gpf 1`) batches without loading IR3 ($11):
 *       IR0 = sinY; IR1/MAC1 = (sinX*sinY)>>12; IR2/MAC2 = (cosX*sinY)>>12;
 *       IR3/MAC3 carry forward from pre-call IR3 through both gpf12 calls;
 *       RGB0..2 ($20..$22) shift twice using MAC1..3>>4 and RGBC.code;
 *       FLAG (c2r31) is overwritten by batch 2 (Color FIFO bits 21..19 and
 *       IR3 bit 22).
 *   - Remaining observable difference: on INT_MIN for xAngle or yAngle,
 *     retail's trapping `add` raises MIPS-I Ov; this unsigned C draft wraps
 *     cleanly to angle 0.
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 228 / 228 B (+0 B), 50 differing
 * words (improved from 63w), first +0x04 (retail `lui $v1, 0x8008` vs
 * compiled `sra $v1, $a0, 0x1f`; +0x00 `move $v0, $a2` matches). Retail uses
 * 8 trapping `add`/`neg` instructions and `lw`+shift table loads.
 */
#include "axis_rotation.h"
#include "gte_macros.h"

Matrix *func_8001441C(s32 xAngle, s32 yAngle, Matrix *matrix) {
    EffectMatrix *out = (EffectMatrix *)matrix;
    u32 xMask = rotationSignMask(xAngle);
    u32 xPair = rotationPairAbs(xAngle, xMask);
    s32 sinX = rotationSignedSin(xPair, xMask);
    s32 cosX = (s16)(xPair >> 16);
    u32 yMask = rotationSignMask(yAngle);
    u32 yPair = rotationPairAbs(yAngle, yMask);
    s32 sinY = rotationSignedSin(yPair, yMask);
    s32 cosY = (s16)(yPair >> 16);
    s32 sinXCosY, cosXCosY, sinXSinY, cosXSinY;
    u32 negSinX = 0u - (u32)sinX;
    u32 negSinY = 0u - (u32)sinY;

    /* Batch 1: IR0 = cosY, IR1 = sinX, IR2 = cosX (IR3 left untouched, matching retail). */
    gte_ldir0(cosY);
    gte_ldir1(sinX);
    gte_ldir2(cosX);
    gte_gpf12();
    gte_stir1(sinXCosY);
    gte_stir2(cosXCosY);

    /* Batch 2: IR0 = sinY, IR1 = sinX, IR2 = cosX (IR3 carries forward from batch 1). */
    gte_ldir0(sinY);
    gte_ldir1(sinX);
    gte_ldir2(cosX);
    gte_gpf12();
    gte_stir1(sinXSinY);
    gte_stir2(cosXSinY);

    out->rotation.pairs[0] = ((u32)cosY & 0xFFFFu) | (((u32)sinXSinY & 0xFFFFu) << 16);
    out->rotation.pairs[1] = (u32)cosXSinY & 0xFFFFu;
    out->rotation.pairs[2] = ((u32)cosX & 0xFFFFu) | ((negSinX & 0xFFFFu) << 16);
    out->rotation.pairs[3] = (negSinY & 0xFFFFu) | (((u32)sinXCosY & 0xFFFFu) << 16);
    out->rotation.last = (s16)cosXCosY;
    return matrix;
}
