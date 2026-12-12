#ifndef TM3_GTE_VECTOR_H
#define TM3_GTE_VECTOR_H

#include "common.h"

/* Pass the first of three components. Dot products read two aligned words from each padded vector. */
s32 gteVecLength(const s32 *vector);
s32 gteVecLengthSq(const s32 *vector);
s32 gteDotVec16(const s16 *left, const s16 *right);
s32 gteDotVec16Q12(const s16 *left, const s16 *right);
void gteCrossVec16Q12(const s16 *left, const s16 *right, s16 *output);
s32 *gteRotateVec16To32(const s16 *input, s32 *output);

s32 gteNormalizeVec16To16(const s16 *input, s16 *output);
s32 gteNormalizeVec32To16(const s32 *input, s16 *output);
s32 gteNormalizeVec32To32(const s32 *input, s32 *output);

#endif
