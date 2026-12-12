#include "disc_file.h"
#include "gpu_image.h"
#include "common.h"

typedef struct {
    s32 first;
    s32 middle;
    s32 last;
} ImageOffsets;

static inline void loadImage(ImageOffsets *pack, s32 offset) {
    uploadVramImage((VramImageHeader *)(offset + (s32)pack));
}

static inline void loadLeadingImages(ImageOffsets *pack) {
    loadImage(pack, pack->first);
    if (pack->middle != pack->last) {
        loadImage(pack, pack->middle);
    }
}

s32 prepareWorldImagePack(void *data, s32 fileSize) {
    ImageOffsets *pack = (ImageOffsets *)data;

    loadLeadingImages(pack);
    loadImage(pack, pack->last);
    return 0;
}
