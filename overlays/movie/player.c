#include "player.h"

enum {
    RING_BYTES = 256 * 2048,
    VLC_BUFFER_BYTES = 0x28000,
    SLICE_WIDTH_WORDS = 24,
    FRAME_LINES = 240,
    SLICE_BUFFER_BYTES = SLICE_WIDTH_WORDS * FRAME_LINES * sizeof(u16),
    FRAME_TIMEOUT = 300
};

void playMovie(s32 index, s32 allowSkip) {
    s32 displayPage = 0;

    endFrame = movieStreams[index].endFrame;
    startMovieStream(&discFiles[MOVIE_FIRST_DISC_FILE + index], uploadMovieSlice, movieStreams[index].startFrame);
    decodeMovieFrame(&decode);
    movieExit = 0;
    do {
        SetDefDispEnv(&movieDisplay, 0, displayPage * FRAME_LINES, 480, FRAME_LINES);
        movieDisplay.isrgb24 = 1;
        movieDisplay.display.width = movieDisplay.display.width * 2 / 3;
        PutDispEnv(&movieDisplay);
        SetDispMask(1);
        if (allowSkip) {
            pollControllerInputs(controllerInputSlots, CONTROLLER_SLOTS);
            if (controllerInputSlots[0].buttons & 0x40)
                movieExit = 1;
        }
        DecDCTin(decode.vlcBuffers[decode.vlcIndex], 3);
        DecDCTout((u32 *)decode.sliceBuffers[decode.sliceIndex], decode.slice.width * decode.slice.height / 2);
        decodeMovieFrame(&decode);
        waitMovieFrame(&decode, 0);
        VSync(0);
        displayPage = !decode.frameIndex;
    } while (!movieExit);

    DecDCToutCallback(0);
    StUnSetRing();
    freeHeapBlock(ringBuffer);
    freeHeapBlock(vlcBuffer0);
    freeHeapBlock(vlcBuffer1);
    freeHeapBlock(sliceBuffer0);
    freeHeapBlock(sliceBuffer1);
}

void initMovieDecode(MovieDecode *state, s32 x0, s32 y0, s32 x1, s32 y1) {
    state->vlcBuffers[0] = vlcBuffer0;
    state->vlcBuffers[1] = vlcBuffer1;
    state->vlcIndex = 0;
    state->sliceBuffers[0] = sliceBuffer0;
    state->sliceBuffers[1] = sliceBuffer1;
    state->sliceIndex = 0;
    state->frames[0].x = x0;
    state->frames[0].y = y0;
    state->frames[1].x = x1;
    state->frames[1].y = y1;
    state->frameIndex = 0;
    state->slice.x = x0;
    state->slice.y = y0;
    state->slice.width = SLICE_WIDTH_WORDS;
    state->frameDone = 0;
}

void startMovieStream(DiscFile *file, void (*callback)(void), s32 first) {
    u8 mode;

    ringBuffer = allocateHeapBlock(RING_BYTES);
    memset(ringBuffer, 0, RING_BYTES);
    vlcBuffer0 = allocateHeapBlock(VLC_BUFFER_BYTES);
    memset(vlcBuffer0, 0, VLC_BUFFER_BYTES);
    vlcBuffer1 = allocateHeapBlock(VLC_BUFFER_BYTES);
    memset(vlcBuffer1, 0, VLC_BUFFER_BYTES);
    sliceBuffer0 = allocateHeapBlock(SLICE_BUFFER_BYTES);
    memset(sliceBuffer0, 0, SLICE_BUFFER_BYTES);
    sliceBuffer1 = allocateHeapBlock(SLICE_BUFFER_BYTES);
    memset(sliceBuffer1, 0, SLICE_BUFFER_BYTES);

    initMovieDecode(&decode, 0, 0, 0, FRAME_LINES);
    DecDCTReset(0);
    DecDCToutCallback(callback);
    StSetRing(ringBuffer, 256);
    StSetStream(1, first, -1, 0, 0);
    mode = CdlModeSpeed;
    do {
        while (!CdControl(CdlSetloc, (u8 *)&file->location, 0)) {}
        while (!CdControl(CdlSetmode, &mode, 0)) {}
        VSync(3);
    } while (!CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT));
}

void uploadMovieSlice(void) {
    s32 finished;

    if (StCdIntrFlag) {
        StCdInterrupt();
        StCdIntrFlag = 0;
    }
    finished = decode.sliceIndex;
    completedSlice = decode.slice;
    decode.sliceIndex = !decode.sliceIndex;
    decode.slice.x += decode.slice.width;
    if (decode.slice.x < decode.frames[decode.frameIndex].x + decode.frames[decode.frameIndex].width) {
        DecDCTout((u32 *)decode.sliceBuffers[decode.sliceIndex], decode.slice.width * decode.slice.height / 2);
    } else {
        decode.frameDone = 1;
        decode.frameIndex = !decode.frameIndex;
        decode.slice.x = decode.frames[decode.frameIndex].x;
        decode.slice.y = decode.frames[decode.frameIndex].y;
    }
    LoadImage(&completedSlice, (u32 *)decode.sliceBuffers[finished]);
}

u32 *getMovieFrame(MovieDecode *state) {
    GpuRect clear;
    u32 *stream;
    StHEADER *header;
    s32 ticks = VSync(-1);

    while (StGetNext(&stream, (u32 **)&header)) {
        if (VSync(-1) - ticks > FRAME_TIMEOUT)
            return 0;
    }
    if (header->frameCount >= endFrame)
        movieExit = 1;
    if (frameWidth != header->width || frameHeight != header->height) {
        clear.x = 0;
        clear.y = 0;
        clear.width = 480;
        clear.height = 480;
        ClearImage(&clear, 0, 0, 0);
        frameWidth = header->width;
        frameHeight = header->height;
    }
    state->frames[0].width = state->frames[1].width = frameWidth * 3 / 2;
    state->slice.height = state->frames[0].height = state->frames[1].height = frameHeight;
    return stream;
}

void decodeMovieFrame(MovieDecode *state) {
    u32 *stream = getMovieFrame(state);
    if (stream) {
        state->vlcIndex = !state->vlcIndex;
        DecDCTvlc(stream, state->vlcBuffers[state->vlcIndex]);
        StFreeRing(stream);
    }
}

/* The SDK movie sample also calls strSync with its unused mode set to zero. */
void waitMovieFrame(MovieDecode *state, s32 mode) {
    s32 start = VSync(-1);
    while (!state->frameDone) {
        if (VSync(-1) - start > FRAME_TIMEOUT) {
            state->frameIndex = !state->frameIndex;
            state->slice.x = state->frames[state->frameIndex].x;
            state->slice.y = state->frames[state->frameIndex].y;
            break;
        }
    }
    state->frameDone = 0;
}
