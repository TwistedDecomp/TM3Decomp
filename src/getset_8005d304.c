#include "disc_callback.h"

extern DiscCallback D_800864FC;

DiscCallback CdReadyCallback(DiscCallback callback) {
    DiscCallback previous = D_800864FC;
    D_800864FC = callback;
    return previous;
}
