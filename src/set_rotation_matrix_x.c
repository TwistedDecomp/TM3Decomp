#include "axis_rotation_sample.h"

Matrix *setRotationMatrixX(s32 angle, Matrix *matrix) {
    register EffectMatrix *out __asm__("$2");
    register u32 cosine __asm__("$4");
    register s32 sine __asm__("$5");
    register u32 one __asm__("$8");
    register u32 negative __asm__("$9");
    register u32 packed __asm__("$9");
    register u32 shiftedSine __asm__("$10");

    LOAD_AXIS_ROTATION(angle, matrix, out, cosine, sine, one);

    __asm__ volatile("neg %0,%1" : "=r"(negative) : "r"(sine));
    packed = (negative << 16) | cosine;
    shiftedSine = (u32)sine << 16;
    out->rotation.pairs[0] = one;
    out->rotation.pairs[1] = 0u;
    out->rotation.pairs[2] = packed;
    out->rotation.pairs[3] = shiftedSine;
    out->rotation.last = (s16)cosine;
    return &out->transform;
}
