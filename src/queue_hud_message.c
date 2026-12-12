#include "hud_message_queue.h"

typedef char *va_list;
#define va_start(ap, last) ((ap) = (va_list)&(last) + ((sizeof(last) + 3) & ~3))

void queueHudMessage(s32 player, const char *format, ...) {
    va_list ap;
    va_start(ap, format);
    appendHudMessage(player, format, ap);
}
