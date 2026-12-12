#include "disc_callback.h"

extern DiscCallback D_800864F8;

DiscCallback CdSyncCallback(DiscCallback callback) {
    DiscCallback previous = D_800864F8;
    D_800864F8 = callback;
    return previous;
}
