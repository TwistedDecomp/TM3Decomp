#include "axis_rotation_sample.h"

Matrix *setRotationMatrixY(s32 angle, Matrix *matrix) {
    register EffectMatrix *out __asm__("$2");
    register u32 cosine __asm__("$4");
    register s32 sine __asm__("$5");
    register u32 one __asm__("$8");
    register u32 negative __asm__("$10");
    register u32 positive __asm__("$9");

    LOAD_AXIS_ROTATION(angle, matrix, out, cosine, sine, one);

    positive = (u16)sine;
    __asm__ volatile("neg %0,%1" : "=r"(negative) : "r"(sine));
    out->rotation.pairs[0] = cosine;
    out->rotation.pairs[1] = positive;
    out->rotation.pairs[2] = one;
    out->rotation.pairs[3] = negative & 0xFFFFu;
    out->rotation.last = (s16)cosine;
    return &out->transform;
}
