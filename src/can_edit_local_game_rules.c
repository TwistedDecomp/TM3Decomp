#include "link_state.h"

s32 canEditLocalGameRules(void) {
    return getLinkRole() != LINK_CLIENT;
}
