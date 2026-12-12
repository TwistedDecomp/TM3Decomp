#include "link_state.h"
#include "libcomb.h"

s32 linkCableDetected(void) {
    s32 v = CombSioStatus() & COMB_DSR;
    return v == 0;
}
