#include "common.h"

/* Register-entry helper. US 1.0 copies both additions into VectorNormal. */
register u32 partial __asm__("$11");
register u32 second __asm__("$12");
register u32 third __asm__("$13");

u32 sumT3T4T5(void) {
    partial += second;
    return partial + third;
}
