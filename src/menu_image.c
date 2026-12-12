#include "controller_legend.h"
#include "disc_file.h"
#include "draw_sync.h"
#include "gpu_environment.h"
#include "heap_block.h"
#include "tim_image.h"


s32 loadMenuImage(s32 index, const ControllerLegend *legend) {
    DiscFile *file = &discFiles[index];
    TimImage *image = allocateHeapBlock(((file->size + 2047) >> 11) << 11);
    DrawEnvironment environment;
    s32 page;

    if (!image)
        return 0;

    readDiscFileWithProgress(file, image, 0);
    DrawSync(0);
    positionTimImage(image, 0, 0, 0, 0);
    uploadTimImage(image);
    positionTimImage(image, 320, 0, 0, 0);
    uploadTimImage(image);
    freeHeapBlock(image);

    if (legend) {
        for (page = 0; page < 2; page++) {
            RenderBuffer *frame;
            s32 i;
            SetDefDrawEnv(&environment, 320 * page, 0, 320, 240);
            PutDrawEnv(&environment);
            frame = advanceFrameBuffers(renderBuffers);
            for (i = 0; i < 3; i++) {
                gpuLinkPacket(frame->menu.orderingTable, &frame->menu.menuTags[i]);
            }
            drawControllerLegend(frame, legend);
            DrawOTag((u32 *)&frame->menu.orderingTable[0x7FF]);
            DrawSync(0);
        }
    }
    return 1;
}
