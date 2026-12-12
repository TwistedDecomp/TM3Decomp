#include "effect_matrix.h"

void setIdentityRotationMatrix(Matrix *destination) {
    EffectMatrix *matrix = (EffectMatrix *)destination;
    register u32 one __asm__("$8") = 4096;

    matrix->rotation.pairs[0] = one;
    matrix->rotation.pairs[1] = 0;
    matrix->rotation.pairs[2] = one;
    matrix->rotation.pairs[3] = 0;
    matrix->rotation.last = one;
}
