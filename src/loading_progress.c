#include "gpu_packet_init.h"
#include "vblank.h"
#include "rounded_multiply.h"
#include "draw_sync.h"
#include "gpu_draw_mode.h"
#include "gpu_image.h"
#include "disc_file.h"
#include "battle_state.h"

s32 loadingFileSize = 0;
s32 loadedFileBytes = 0;
s32 totalLoadingBytes = 0;

extern void copyLoadingImageToDisplay(void);
extern void DrawPrim(u8 *packet);

typedef struct {
    u32 tag;
    u8 red, green, blue, code;
    s16 x, y, width, height;
} Tile;

void drawLoadingProgress(s32 fileProgress) {
    Tile tile;
    DrawModePacket drawMode;
    s32 progress = multiplyShiftRounded(loadingFileSize, fileProgress, 12);
    u16 page;

    progress = (s32)(((u32)loadedFileBytes + progress) << 8) / totalLoadingBytes;
    progress = (s32)((u32)progress << 4);
    VSync(0);
    copyLoadingImageToDisplay();
    page = GetTPage(0, 2, 0, 0);
    SetDrawTPage(&drawMode, 0, gBattleState.options.drawDither, page);
    DrawPrim((u8 *)&drawMode);
    DrawSync(0);
    SetTile((u8 *)&tile);
    tile.red = 35;
    tile.green = 35;
    tile.blue = 20;
    tile.x = 41;
    tile.y = 168;
    tile.width = (s32)((4096u - progress) * 242 + 2048) >> 12;
    tile.height = 10;
    tile.code |= 2;
    DrawPrim((u8 *)&tile);
    DrawSync(0);
}
