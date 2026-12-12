#include "frame_sync.h"
#include "ordering_table.h"
#include "controller_legend.h"
#include "battle_state.h"
#include "map_settings.h"

HudFrame *activeDrawFrame = 0;
HudFrame *activeDisplayFrame = 0;
s32 activeViewportOffset = 0;
s32 viewTilePacketBudget = 0;
s32 dynamicRenderDistance = 0;
s32 minRenderDistance = 0;
s32 maxRenderDistance = 0;
s32 frameSkipState = FRAME_DRAW;
s32 orderingTableBucketCount = 0;

extern DisplayEnv *PutDispEnv(DisplayEnv *display);
extern void SwEnterCriticalSection(void);
extern void SwExitCriticalSection(void);

void initializeFrameBuffers(RenderBuffer *buffers) {
    s32 views = gBattleState.viewportCount;
    s32 i;
    s32 lower, upper;
    MapSettings *settings;

    if (views > 0) {
        s32 difference = views - 2;
        s32 active = (difference & (difference >> 31)) + 2;
        orderingTableBucketCount = 0x800 / active;
        viewTilePacketBudget = 0x898 / active;
        if (views == 1) {
            settings = activeMapSettings;
            lower = settings->single.low;
            upper = settings->single.high;
        } else {
            settings = activeMapSettings;
            lower = settings->split.low;
            upper = settings->split.high;
        }
        minRenderDistance = lower;
        maxRenderDistance = upper;
    } else {
        MapSettings *params = activeMapSettings;
        s32 low, high;
        orderingTableBucketCount = 0x800;
        viewTilePacketBudget = 0x898;
        low = params->single.low;
        high = params->single.high;
        minRenderDistance = low;
        maxRenderDistance = high;
    }

    dynamicRenderDistance = maxRenderDistance;
    configureViewportBuffers(buffers);
    for (i = 0; i < 2; i++) {
        HudFrame *frame = &buffers[i].hud;
        initializeHudFrame(frame);
        frame->text.spriteCursor = frame->text.sprites;
        frame->text.modeCursor = frame->text.modes;
        ClearOTagR(frame->orderingTable.words, 0x800);
    }

    activeDrawFrame = &buffers[0].hud;
    activeDisplayFrame = &buffers[0].hud;
    activeViewportOffset = 0;
    frameSkipState = FRAME_DRAW;
}

RenderBuffer *advanceFrameBuffers(RenderBuffer *buffers) {
    if (frameSkipState != FRAME_SKIP_ACTIVE) {
        HudFrame *frame;
        s32 limit = gBattleState.viewportCount;
        s32 end = activeViewportOffset + 2;

        activeViewportOffset = end;
        if (end >= limit) {
            s32 next = activeDisplayFrame->index ^ 1;
            activeViewportOffset = 0;
            activeDisplayFrame = &buffers[next].hud;
        }
        frame = &buffers[activeDrawFrame->index ^ 1].hud;
        activeDrawFrame = frame;
        frame->text.spriteCursor = frame->text.sprites;
        frame->text.modeCursor = frame->text.modes;
        ClearOTagR(frame->orderingTable.words, 0x800);
        if (frameSkipState != FRAME_SKIP_ACTIVE) {
            goto updated;
        }
    }
    frameSkipState = FRAME_DRAW;
updated:
    if (frameSkipState == FRAME_SKIP_REQUESTED) {
        frameSkipState = FRAME_SKIP_ACTIVE;
    }
    return (RenderBuffer *)activeDrawFrame;
}

HudFrame *getActiveDrawFrame(void) {
    return activeDrawFrame;
}

HudFrame *getActiveDisplayFrame(void) {
    return activeDisplayFrame;
}

s32 isViewportInActivePair(s32 viewport) {
    s32 result = 0;
    if (viewport >= activeViewportOffset) {
        result = viewport < activeViewportOffset + 2;
    }
    return result;
}

void presentAndSyncFrame(void) {
    u32 ticks;

    ticks = 3;
    if (gBattleState.battleMode != 2) {
        ticks = 2;
    }

    while (drawSyncComplete == 0 || (u32)elapsedVerticalBlanks < ticks) {
    }

    if (activeViewportOffset == 0) {
        PutDispEnv(&activeDisplayFrame->display);
    }
    SwEnterCriticalSection();

    if (frameSkipState == FRAME_DRAW) {
        drawSyncComplete = 0;
    }

    if (ticks < (u32)elapsedVerticalBlanks) {
        elapsedVerticalBlanks = 1;
        ticks = 1;
    } else {
        elapsedVerticalBlanks = 0;
        ticks = 0;
    }

    SwExitCriticalSection();

    if (ticks != 0) {
        BattleState *state = &gBattleState;
        if (state->options.skipDisplayFrames != 0 && state->playbackMode == 3 && frameSkipState == FRAME_DRAW) {
            frameSkipState = FRAME_SKIP_REQUESTED;
        }
        dynamicRenderDistance -= 0x14;
        if (minRenderDistance >= dynamicRenderDistance) {
            dynamicRenderDistance = minRenderDistance;
        }
    } else {
        dynamicRenderDistance += 0x14;
        if (dynamicRenderDistance >= maxRenderDistance) {
            dynamicRenderDistance = maxRenderDistance;
        }
    }

    if (frameSkipState != FRAME_SKIP_ACTIVE) {
        DrawOTag(&activeDrawFrame->orderingTable.words[0x7FF]);
    }
}
