#include "heap_block.h"
#include "disc_file.h"
#include "movie_overlay.h"

typedef struct {
    u32 entryOffset, relocationOffset;
} MovieOverlayHeader;

void loadAndPlayMovieOverlay(s32 movie, s32 allowSkip) {
    u8 *image;
    MovieOverlayHeader *header;
    u32 *relocations;
    void (*play)(s32, s32);

    image = getAlignedAssetLoadBase();
    readDiscFileWithProgress(&discFiles[DISC_MOVIE_OVERLAY], image, 0);
    header = (MovieOverlayHeader *)image;
    play = (void (*)(s32, s32))(image + header->entryOffset);
    relocations = (u32 *)(image + header->relocationOffset);
    relocateMovieOverlay((u8 *)play, relocations);
    setGameHeapStart((u8 *)relocations);
    resetGameHeap();
    play(movie, allowSkip);
}
