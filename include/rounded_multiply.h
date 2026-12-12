#ifndef TM3_ROUNDED_MULTIPLY_H
#define TM3_ROUNDED_MULTIPLY_H

#include "common.h"

/*
 * multiplyShiftRounded (0x80015684) merges bits from the two product words
 * using 5-bit shift counts and rounds the 32-bit result from the discarded bit.
 * multiplyShiftRounded64 adds a signed 32-bit rounding term to the full 64-bit product,
 * then shifts it arithmetically by (shift & 63). The rounding term is bit
 * ((shift - 1) & 31), sign-extended, so at shifts 0 and 32 it is -2^31.
 */
s32 multiplyShiftRounded(s32 value, s32 scale, u32 shift);
s64 multiplyShiftRounded64(s32 value, s32 scale, u32 shift);

/*
 * Three-component rounded vector scaling, sharing the scalar
 * rounded-multiply kernel above. All eight snapshot inputs before writing and
 * preserve exact behavior when input and output buffers overlap.
 *
 * Accumulate (out[i] += round((s64)vector[i] * scale >> shift)):
 *   addScaledVec16To16 (0x8001477C): 16-bit input -> 16-bit output
 *   addScaledVec32To16 (0x8001482C): 32-bit input -> 16-bit output
 *   addScaledVec16To32 (0x800148DC): 16-bit input -> 32-bit output
 *   addScaledVec32To32 (0x8001498C): 32-bit input -> 32-bit output
 *
 * Replace (out[i] = round((s64)vector[i] * scale >> shift)):
 *   scaleVec16To16     (0x80014A3C): 16-bit input -> 16-bit output
 *   scaleVec32To16     (0x80014AD4): 32-bit input -> 16-bit output
 *   scaleVec16To32     (0x80014B6C): 16-bit input -> 32-bit output
 *   scaleVec32To32     (0x80014C04): 32-bit input -> 32-bit output
 */
void addScaledVec16To16(s16 *out, const s16 *vector, s32 scale, u32 shift);
void addScaledVec32To16(s16 *out, const s32 *vector, s32 scale, u32 shift);
void addScaledVec16To32(s32 *out, const s16 *vector, s32 scale, u32 shift);
void addScaledVec32To32(s32 *out, const s32 *vector, s32 scale, u32 shift);

void scaleVec16To16(s16 *out, const s16 *vector, s32 scale, u32 shift);
void scaleVec32To16(s16 *out, const s32 *vector, s32 scale, u32 shift);
void scaleVec16To32(s32 *out, const s16 *vector, s32 scale, u32 shift);
void scaleVec32To32(s32 *out, const s32 *vector, s32 scale, u32 shift);

/*
 * Three-component rounded Q12 dot products sum signed products modulo 2^64.
 * The result is
 * bits 43..12 plus bit 11, rounding halfway toward +infinity. The signed
 * addition traps if bits 43..12 equal INT_MAX and bit 11 is set.
 *   dotVec32By16 (0x80013A90): 32-bit vector x 16-bit Q12 axis/normal (30 callers)
 *   dotVec32By32 (0x80013B18): 32-bit vector x 32-bit vector (unreferenced in retail)
 */
s32 dotVec32By16(const s32 *vector, const s16 *axis);
s32 dotVec32By32(const s32 *a, const s32 *b);

/*
 * Fixed-point square-root and 32-bit vector-length helpers
 * Square roots share include/restoring_sqrt.h. The two length
 * routines share include/vector_length_mixed.h.
 *   sqrtQ12        (0x80013BA0): floor(sqrt(value * 4096)) via GTE LZCS/LZCR
 *                                for value in [0..0xBFFFFFFF] (values >= 0xC0000000
 *                                have LZCR >= 2 leading 1-bits and shift off high bits,
 *                                e.g. 0xC0000000 -> 0, 0xFFFFFFFF -> 63; 2nd arg unused;
 *                                4 live callers in vehicle_contact_setup.c)
 *   sqrt64Fixed    (0x80013C00): 64-bit (high:low) fixed-point integer sqrt via GTE LZCS/LZCR
 *   vec32Length    (0x80013D08): passes the full squared sum to sqrt64Fixed(hi, lo, 0)
 *                                (all live callers)
 *   vec32LengthQ12 (0x80013C84): rounds (x^2+y^2+z^2) with the same trapping add, then sqrtQ12
 *                                (collapses S < 2048 to 0; jumps 0 -> 64 at S = 2048;
 *                                breaks down once S_q12 >= 0xC0000000 / |v| >= 3,632,374)
 */
s32 sqrtQ12(u32 value, s32 unusedFractionalBits);
s32 sqrt64Fixed(u32 high, u32 low, u32 fractionalBits);
s32 vec32LengthQ12(const s32 *vector);
s32 vec32Length(const s32 *vector);
/* Both normalizers return the length and write three signed Q12 components.
 * A zero length produces a zero direction. The integer length can round down
 * enough for the direction to exceed unit length, e.g. (1,1,0) -> (4096,4096,0).
 * The second form uses vec32LengthQ12, which rounds the squared sum first. */
s32 normalizeVec32To16(const s32 *vector, s16 *direction);
s32 normalizeVec32To16WithQ12Length(const s32 *vector, s16 *direction);
void getVec32DirectionAndLength(const s32 *vector, s16 *direction, s32 *length);

#endif
