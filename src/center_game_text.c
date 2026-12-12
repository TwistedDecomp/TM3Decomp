#include "font_packets.h"


s32 centerGameText(s32 *offset, const GameFont *font, const char *text, s32 width) {
    s32 measured = measureGameText(font, text);

    *offset = (width - measured) / 2;
    return measured;
}
