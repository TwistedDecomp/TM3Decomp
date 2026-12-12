/*
 * setRotationMatrixZ (0x800143B0, 108 B) — writes a right-handed Q12 Z-axis
 * rotation matrix (4096 = 360 deg, +1024 = +90 deg via D_80081C60):
 *   [  cos  -sin     0 ]
 *   [  sin   cos     0 ]
 *   [    0     0  4096 ]
 * Overwrites only m[0..8] via 4 packed word stores (+0x00..+0x0C) and 1
 * halfword store (+0x10); preserves pad (+0x12) and t[0..2] (+0x14..+0x1F)
 * untouched; returns `matrix` in $v0 (verified across 8,192 angles -4095..4096).
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 96 / 108 B (-12 B), 25 differing
 * words (improved from 128 B / 32w), first +0x00 (retail `lui $v1, 0x8008`
 * vs compiled `move $v0, $a1`). Retail uses trapping signed `add`/`neg`,
 * `$t0 = 0x1000`, mid-function `addu $v0, $a1, $zero` at +0x24, and a
 * redundant `andi $a0, $a0, 0xFFFF` at +0x40 after `srl $a0, $a0, 16`.
 */
#include "axis_rotation.h"

Matrix *func_800143B0(s32 angle, Matrix *matrix) {
    EffectMatrix *out = (EffectMatrix *)matrix;
    u32 mask = rotationSignMask(angle);
    u32 pair = rotationPairAbs(angle, mask);
    s32 sine = rotationSignedSin(pair, mask);
    u32 negSine = 0u - (u32)sine;
    u32 cosine = pair >> 16;

    out->rotation.pairs[0] = cosine | ((negSine & 0xFFFFu) << 16);
    out->rotation.pairs[1] = ((u32)sine & 0xFFFFu) << 16;
    out->rotation.pairs[2] = cosine;
    out->rotation.pairs[3] = 0u;
    out->rotation.last = 0x1000;
    return matrix;
}
