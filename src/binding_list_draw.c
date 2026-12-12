#include "game_random.h"
#include "font_data.h"
#include "menu_battle_settings.h"
#include "font_packets.h"
#include "controller_lookup.h"
#include "input_slot.h"
#include "menu_primitives.h"
#include "menu_label_draw.h"
#include "player_menu.h"
#include "text_render.h"

/* Small data defined in player_menu.c, whose functions surround this one. */
s32 menuPlayerIndex;
s32 bindingCaptureActive;
s32 selectedBindingAction = 0;
extern const char unboundButtonText[];
extern const char *bindingActionLabels[BIND_ACTION_COUNT];


/*
 * Draw the twelve controller actions in two columns of six, each followed by
 * the button bound to it. When an action has several buttons, the one shown
 * changes every ten frames.
 */
void drawControllerBindings(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    InputSlot *slot;
    InputSlot *inputs;
    InputSlot *table;
    s32 player;
    const u16 *bindings;
    s32 action;

    inputs = controllerInputSlots;
    player = menuPlayerIndex;
    slot = &inputs[player];
    if (slot->disconnectedFrames)
        return;
    bindings = menuBattleSettings.participants[player].settings.bindings[slot->bindingProfile].buttons;
    table = inputs;
    for (action = 0; action < BIND_ACTION_COUNT; ++action) {
        u16 button;
        s32 column, x, y;
        /* Two scratch terms: first the label offsets, then the two font heights. */
        s32 first, second;
        s32 row = 0;
        const char *label;
        GameFont *font;

        {
            s32 bit, count = 0;
            u16 buttons = bindings[action];
            for (bit = 0; bit < 16; ++bit) {
                if ((buttons >> bit) & 1)
                    ++count;
            }
            button = 0;
            if (count) {
                s32 selected = ((u32)getBattleFrameNumber() / 10) % count + 1;
                count = 0;
                buttons = bindings[action];
                for (bit = 0; bit < 16; ++bit) {
                    if ((buttons >> bit) & 1)
                        ++count;
                    if (count == selected) {
                        button = 1 << bit;
                        break;
                    }
                }
            }
        }

        column = action / 6;
        x = column * 160;
        if (column == 0)
            x += 16;
        row = column * 6;
        row = action - row;
        {
            s32 height = hudSmallFont.height;
            s32 difference = height - controllerIconFont.height;

            /* Row spacing uses the taller of the action and button fonts. */
            height -= difference & (difference >> 31);
            y = 64 + row * (height + 4);
        }
        drawMenuLabel(bindingActionLabels[action], x, y, action, selectedBindingAction, bindingCaptureActive ? 0xFFFF : 0x840,
                      1, &hudSmallFont, (RenderBuffer *)renderBuffer);

        label = getControllerButtonLabel(button, table[menuPlayerIndex].bindingProfile);
        font = label ? &controllerIconFont : &menuTextFont.font;
        second = 160 - (font->width + 16) / 2;
        if (!column)
            first = x - 32;
        else
            first = x - 16;
        x = first + second;
        first = font->height;
        second = hudSmallFont.height;
        y -= (first - second) / 2;
        if (label)
            drawGameText(label, font, x, y, (TextFrame *)renderBuffer, &((MenuBuffer *)renderBuffer)->head, 0);
        else
            drawGameText(unboundButtonText, font, x, y, (TextFrame *)renderBuffer, &((MenuBuffer *)renderBuffer)->head, 0x12, 128,
                          128, 0, 1, 1);
    }
}
