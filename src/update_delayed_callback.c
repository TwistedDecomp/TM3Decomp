#include "entity_spawn.h"
#include "delayed_callback.h"

void updateDelayedCallback(DelayedCallback *s) {
    s32 c = s->ticksRemaining - 1;
    s->ticksRemaining = c;
    if (c > 0) {
        return;
    }
    switch (s->argumentCount) {
    case 0:
        s->callback();
        break;
    case 1:
        s->callback(s->arguments[0]);
        break;
    case 2:
        s->callback(s->arguments[0], s->arguments[1]);
        break;
    case 3:
        s->callback(s->arguments[0], s->arguments[1], s->arguments[2]);
        break;
    case 4:
        s->callback(s->arguments[0], s->arguments[1], s->arguments[2], s->arguments[3]);
        break;
    case 5:
        s->callback(s->arguments[0], s->arguments[1], s->arguments[2], s->arguments[3], s->arguments[4]);
        break;
    case 6:
        s->callback(s->arguments[0], s->arguments[1], s->arguments[2], s->arguments[3], s->arguments[4], s->arguments[5]);
        break;
    case 7:
        s->callback(s->arguments[0], s->arguments[1], s->arguments[2], s->arguments[3], s->arguments[4], s->arguments[5], s->arguments[6]);
        break;
    case 8:
        s->callback(s->arguments[0], s->arguments[1], s->arguments[2], s->arguments[3], s->arguments[4], s->arguments[5], s->arguments[6], s->arguments[7]);
        break;
    }
    requestEntityRemoval(s);
}
