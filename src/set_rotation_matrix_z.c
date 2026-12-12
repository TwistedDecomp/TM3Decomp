#include "axis_rotation_sample.h"

Matrix *setRotationMatrixZ(s32 angle, Matrix *matrix) {
    register EffectMatrix *out __asm__("$2");
    register u32 cosine __asm__("$4");
    register s32 sine __asm__("$5");
    register u32 one __asm__("$8");
    register u32 negative __asm__("$10");
    register u32 packed __asm__("$10");
    register u32 shiftedSine __asm__("$5");

    LOAD_AXIS_ROTATION(angle, matrix, out, cosine, sine, one);

    __asm__("andi %0,%0,65535" : "=r"(cosine) : "0"(cosine));
    __asm__ volatile("neg %0,%1" : "=r"(negative) : "r"(sine));
    packed = (negative << 16) | cosine;
    shiftedSine = (u32)sine << 16;
    out->rotation.pairs[0] = packed;
    out->rotation.pairs[1] = shiftedSine;
    out->rotation.pairs[2] = cosine;
    out->rotation.pairs[3] = 0u;
    out->rotation.last = one;
    return &out->transform;
}
