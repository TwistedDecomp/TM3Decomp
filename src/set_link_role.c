#include "link_state.h"

s32 setLinkRole(s32 mode) {
    s32 previous = linkSession.mode;
    linkSession.mode = mode;
    return previous;
}
