/* The resident player uses GP-relative accesses to its own small globals. */
#define TM3_OPM17
#include "../../overlays/movie/player.c"
#include "../../overlays/movie/streams.c"
#include "../../overlays/movie/state.c"

void loadAndPlayMovieOverlay(s32 movie, s32 allowSkip) {
    setGameHeapStart(getAlignedAssetLoadBase());
    resetGameHeap();
    playMovie(movie, allowSkip);
}
