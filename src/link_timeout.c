#include "libcomb.h"
#include "vblank.h"
#include "link_state.h"

/* Each supported argument occupies one word in the PsyQ variadic argument area. */
#define NEXT_WORD(cursor, type) (*(type *)((cursor += sizeof(s32)) - sizeof(s32)))

s32 configureLinkWait(s32 mode, ...) {
    char *argument = (char *)&mode + sizeof(mode);

    if (mode == LINK_WAIT_COUNTER) {
        goto customCounter;
    }
    if (mode == LINK_WAIT_VBLANK) {
        goto defaultCounter;
    }
    if (mode == LINK_WAIT_CALLBACK) {
        goto customCallback;
    }
    goto install;

defaultCounter:
    linkSession.timeoutCallback = linkWaitWithinTimeout;
    linkSession.counter = &Vcount;
    linkSession.timeout = NEXT_WORD(argument, s32);
    goto install;

customCounter:
    linkSession.timeoutCallback = linkWaitWithinTimeout;
    linkSession.counter = NEXT_WORD(argument, volatile s32 *);
    linkSession.timeout = NEXT_WORD(argument, s32);
    goto install;

customCallback:
    linkSession.timeoutCallback = NEXT_WORD(argument, LinkCallback);

install:
    return CombWaitCallback((u32)linkSession.timeoutCallback);
}
