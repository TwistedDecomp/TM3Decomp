#ifndef TM3_MOVIE_PLAYER_H
#define TM3_MOVIE_PLAYER_H

#include "cd_control.h"
#include "cd_read.h"
#include "disc_file.h"
#include "gpu_environment.h"
#include "heap_block.h"
#include "input_slot.h"
#include "psyq_memory.h"
#include "vblank.h"

enum { MOVIE_COUNT = 16, MOVIE_FIRST_DISC_FILE = DISC_FILE_COUNT - MOVIE_COUNT };

typedef struct {
    u32 *vlcBuffers[2];
    s32 vlcIndex;
    u16 *sliceBuffers[2];
    s32 sliceIndex;
    GpuRect frames[2];
    s32 frameIndex;
    GpuRect slice;
    s32 frameDone;
} MovieDecode;

typedef struct {
    u32 endFrame;
    s32 startFrame;
} MovieStream;

typedef struct {
    u16 id, type, secCount, nSectors;
    u32 frameCount, frameSize;
    u16 width, height;
    u32 dummy1, dummy2;
    CdlLOC loc;
} StHEADER;

extern MovieDecode decode;
extern DisplayEnv movieDisplay;
extern GpuRect completedSlice;
extern u32 *ringBuffer, *vlcBuffer0, *vlcBuffer1;
extern u16 *sliceBuffer0, *sliceBuffer1;
extern s32 movieExit, frameWidth, frameHeight, StCdIntrFlag;
extern u32 endFrame;
extern MovieStream movieStreams[MOVIE_COUNT];

void playMovie(s32 index, s32 allowSkip);
void initMovieDecode(MovieDecode *state, s32 x0, s32 y0, s32 x1, s32 y1);
void startMovieStream(DiscFile *file, void (*callback)(void), s32 first);
void uploadMovieSlice(void);
u32 *getMovieFrame(MovieDecode *state);
void decodeMovieFrame(MovieDecode *state);
void waitMovieFrame(MovieDecode *state, s32 mode);

void DecDCTReset(s32 mode);
s32 DecDCToutCallback(void (*callback)(void));
void DecDCTin(u32 *buffer, s32 mode);
void DecDCTout(u32 *buffer, s32 words);
s32 DecDCTvlc(u32 *stream, u32 *buffer);
void StSetRing(u32 *buffer, u32 sectors);
void StUnSetRing(void);
void StSetStream(u32 mode, u32 start, u32 end, void (*first)(void), void (*second)(void));
u32 StGetNext(u32 **stream, u32 **header);
u32 StFreeRing(u32 *stream);
void StCdInterrupt(void);
#endif
