#include "battle_state.h"
#include "font_packets.h"
#include "text_render.h"


#define va_start(ap, last) ((ap) = (char *)&(last) + ((sizeof(last) + 3) & ~3))
#define va_arg(ap, type) (*(type *)(((ap) += sizeof(type)) - sizeof(type)))

s32 drawGameText(const char *text, const GameFont *font, s32 x, s32 y,
                  TextFrame *frame, GpuTag *head, s32 flags, ...) {
    char *args;
    s32 red, green, blue;
    s32 shadowRed, shadowGreen, shadowBlue;
    s32 offsetX, offsetY;
    s32 startX = x, startY = y;
    s32 characterIndex = 0;

    va_start(args, flags);

    if ((u32)frame->text.modeCursor < (u32)&frame->text.modeCursor) {
        if (flags & TEXT_COLOR) {
            red = va_arg(args, s32);
            green = va_arg(args, s32);
            blue = va_arg(args, s32);
        }
        if (flags & TEXT_ALIGN_RIGHT) {
            x -= measureGameText(font, text);
        } else if (flags & TEXT_CENTER_X) {
            x -= measureGameText(font, text) / 2;
        }
        if (flags & TEXT_CENTER_Y) {
            y -= font->lineHeight / 2;
        }
        if (flags & TEXT_SHADOW) {
            offsetX = va_arg(args, s32);
            offsetY = va_arg(args, s32);
        }
        if (flags & TEXT_SHADOW_COLOR) {
            shadowRed = va_arg(args, s32);
            shadowGreen = va_arg(args, s32);
            shadowBlue = va_arg(args, s32);
        }
        if (*text) {
            do {
                s32 width;

                if ((u32)frame->text.spriteCursor >=
                    (u32)&frame->text.spriteCursor) {
                    break;
                }
                if (font->proportional) {
                    width = setProportionalGlyphSprite(
                        frame->text.spriteCursor, font,
                        ((const u8 *)text)[characterIndex]);
                } else {
                    width = setFixedGlyphSprite(
                        frame->text.spriteCursor, font,
                        ((const u8 *)text)[characterIndex]);
                }
                if (width < 0) {
                    x -= width;
                } else {
                    frame->text.spriteCursor->x = x;
                    frame->text.spriteCursor->y = y;
                    frame->text.spriteCursor->clut = font->clut;
                    if (flags & TEXT_SEMITRANSPARENT) {
                        frame->text.spriteCursor->code |= 2;
                    } else {
                        frame->text.spriteCursor->code &= ~2;
                    }
                    if (flags & TEXT_COLOR) {
                        frame->text.spriteCursor->red = red;
                        frame->text.spriteCursor->green = green;
                        frame->text.spriteCursor->blue = blue;
                        frame->text.spriteCursor->code &= ~1;
                    } else {
                        frame->text.spriteCursor->code |= 1;
                    }
                    gpuLinkPacket(head, &frame->text.spriteCursor->tag);
                    x += width;
                    frame->text.spriteCursor++;
                }
                characterIndex++;
            } while (((const u8 *)text)[characterIndex]);
        }
        setDrawTPage(frame->text.modeCursor, 0, gBattleState.options.drawDither, font->page);
        gpuLinkPacket(head, (GpuTag *)frame->text.modeCursor);
        frame->text.modeCursor++;
        if (flags & TEXT_SHADOW) {
            s32 recursiveRed;
            s32 recursiveGreen;
            s32 recursiveBlue;

            if (flags & TEXT_SHADOW_COLOR) {
                recursiveRed = shadowRed;
                recursiveGreen = shadowGreen;
                recursiveBlue = shadowBlue;
            } else {
                recursiveRed = recursiveGreen = recursiveBlue = 0;
            }
            drawGameText(
                text, font, startX + offsetX, startY + offsetY, frame, head,
                (flags | TEXT_COLOR) & ~(TEXT_SHADOW | TEXT_SHADOW_COLOR),
                recursiveRed, recursiveGreen, recursiveBlue);
        }
    }
    return x;
}
