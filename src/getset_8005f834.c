#include "cd_read.h"

extern DiscCallback cdReadCallback;

DiscCallback CdReadCallback(DiscCallback callback) {
    DiscCallback previous = cdReadCallback;
    cdReadCallback = callback;
    return previous;
}
