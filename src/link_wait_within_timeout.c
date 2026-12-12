#include "link_state.h"

s32 linkWaitWithinTimeout(void) {
    return *linkSession.counter - linkSession.start <= linkSession.timeout;
}
