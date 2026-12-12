#include "terrain_background.h"
#include "viewport_layout.h"
#include "battle_state.h"
#include "gpu_environment.h"
#include "controller_legend.h"

extern void SetGeomScreen(s32 distance);
extern void SetGeomOffset(s32 x, s32 y);
extern u16 viewportWidth, viewportHeight;

#define CONFIGURE_DRAW_ENVIRONMENT(env, clear) \
    ((env).clearBackground = (clear), (env).drawToDisplay = 0, (env).textureWindow.x = 0, \
     (env).textureWindow.y = 0, (env).textureWindow.width = 0, (env).textureWindow.height = 0, \
     (env).dither = gBattleState.options.drawDither)

/*
 * Set up both display buffers for the current split-screen layout: the
 * projection distance and centre, each buffer's draw and display areas, and
 * for every player view a clearing draw environment plus a second one that
 * either stops clearing or, in layouts with an alternate area, clears that
 * area to black.
 */
void configureViewportBuffers(RenderBuffer *buffers) {
    DrawEnvironment env;
    const ViewportLayoutTable **tables = viewportLayoutTables;
    s32 layoutTable = gBattleState.viewportCount - 1;
    const ViewportLayout *layout = &tables[layoutTable]->layouts[gBattleState.layoutIndex[layoutTable]];
    s32 buffer, player, x, y;

    SetGeomScreen(layout->distance);
    viewportWidth = layout->width;
    viewportHeight = layout->height;
    if (gBattleState.battleMode == 2)
        SetGeomOffset(viewportWidth / 2, viewportHeight / 2);
    else
        SetGeomOffset(viewportWidth / 2, (viewportHeight * 4) / 5);

    for (buffer = 0; buffer < 2; buffer++) {
        RenderBuffer *target = &buffers[buffer];
        GpuRect *screen;

        /* The second buffer sits to the right of the first in video memory. */
        if (buffer == 0) {
            x = 0;
            y = 0;
        } else {
            x = 320;
            y = 0;
        }
        target->hud.index = buffer;
        SetDefDrawEnv(&env, x, y, 320, 240);
        SetDefDispEnv(&target->hud.display, 320 - x, -y, 320, 240);
        screen = &target->hud.display.screen;
        screen->x = gBattleState.options.screenX;
        screen->y = gBattleState.options.screenY;
        screen->width = 256;
        screen->height = 256;
        CONFIGURE_DRAW_ENVIRONMENT(env, 0);
        SetDrawEnv(&target->hud.drawPacket, &env);

        for (player = 0; player < gBattleState.viewportCount; player++) {
            HudFrame *frame = &target->hud;

            SetDefDrawEnv(&env, layout->placements[player].x + x, layout->placements[player].y + y,
                          viewportWidth, viewportHeight);
            CONFIGURE_DRAW_ENVIRONMENT(env, 1);
            getTerrainBackgroundColor(&env.red, &env.green, &env.blue);
            SetDrawEnv(&frame->players[player].drawPackets[0], &env);
            if (!layout->alternate) {
                env.clearBackground = 0;
            } else {
                SetDefDrawEnv(&env, layout->placements[player].alternateX + x,
                              layout->placements[player].alternateY + y, viewportWidth, viewportHeight);
                env.clearBackground = 1;
                env.red = 0;
                env.green = 0;
                env.blue = 0;
            }
            SetDrawEnv(&frame->players[player].drawPackets[1], &env);
        }
    }
}
