#include "heap_block.h"
#include "asset_slot.h"
#include "disc_file.h"

CarTextureOrigin carTextureOrigins[16] = {
    { 640, 0 }, { 832, 0 },
    { 640, 64 }, { 832, 64 },
    { 640, 128 }, { 832, 128 },
    { 640, 192 }, { 832, 192 },
    { 256, 256 }, { 448, 256 },
    { 256, 320 }, { 448, 320 },
    { 256, 384 }, { 448, 384 },
    { 256, 448 }, { 448, 448 },
};

/* Initial address immediately after the zeroed BSS. */
extern u8 D_800D8CC8[];
u8 *assetLoadBase __attribute__((section(".data"))) = D_800D8CC8;

#ifndef TM3_OPM17
/* BCD minute, second and sector, track byte and exact file size from Disc 1. */
DiscFile discFiles[DISC_FILE_COUNT] = {
    { { 0x00, 0x06, 0x44, 0 }, 83248 }, /* MOVIE_R.MOD */
    { { 0x00, 0x07, 0x10, 0 }, 153620 }, /* TITLE.TIM */
    { { 0x00, 0x08, 0x11, 0 }, 153620 }, /* LEGAL.TIM */
    { { 0x00, 0x09, 0x12, 0 }, 375648 }, /* TM3.VAB */
    { { 0x00, 0x11, 0x46, 0 }, 286352 }, /* TM3LIGHT.VAB */
    { { 0x00, 0x13, 0x37, 0 }, 564060 }, /* MENU/MENU.DAT */
    { { 0x00, 0x17, 0x13, 0 }, 153620 }, /* MENU/CREDIT1.TIM */
    { { 0x00, 0x18, 0x14, 0 }, 153620 }, /* MENU/CREDIT2.TIM */
    { { 0x00, 0x19, 0x15, 0 }, 153620 }, /* MENU/CREDIT3.TIM */
    { { 0x00, 0x20, 0x16, 0 }, 153620 }, /* MENU/CREDIT4.TIM */
    { { 0x00, 0x21, 0x17, 0 }, 153620 }, /* MENU/CREDIT5.TIM */
    { { 0x00, 0x22, 0x18, 0 }, 153620 }, /* MENU/CREDIT6.TIM */
    { { 0x00, 0x23, 0x19, 0 }, 153620 }, /* MENU/CREDIT7.TIM */
    { { 0x00, 0x24, 0x20, 0 }, 153620 }, /* MENU/CREDIT8.TIM */
    { { 0x00, 0x25, 0x21, 0 }, 153620 }, /* MENU/CREDIT9.TIM */
    { { 0x00, 0x26, 0x22, 0 }, 153620 }, /* MENU/CREDIT10.TIM */
    { { 0x00, 0x27, 0x23, 0 }, 153620 }, /* MENU/CREDIT11.TIM */
    { { 0x00, 0x28, 0x24, 0 }, 153620 }, /* MENU/CREDIT12.TIM */
    { { 0x00, 0x29, 0x25, 0 }, 153620 }, /* MENU/CREDIT13.TIM */
    { { 0x00, 0x30, 0x26, 0 }, 153620 }, /* MENU/CREDIT14.TIM */
    { { 0x00, 0x31, 0x27, 0 }, 153620 }, /* MENU/CREDIT15.TIM */
    { { 0x00, 0x32, 0x28, 0 }, 153620 }, /* MENU/IAUGER.TIM */
    { { 0x00, 0x33, 0x29, 0 }, 153620 }, /* MENU/IAXEL.TIM */
    { { 0x00, 0x34, 0x30, 0 }, 153620 }, /* MENU/ICLUBKID.TIM */
    { { 0x00, 0x35, 0x31, 0 }, 153620 }, /* MENU/IFIRE.TIM */
    { { 0x00, 0x36, 0x32, 0 }, 153620 }, /* MENU/IFPOWER.TIM */
    { { 0x00, 0x37, 0x33, 0 }, 153620 }, /* MENU/IGRIMM.TIM */
    { { 0x00, 0x38, 0x34, 0 }, 153620 }, /* MENU/IHAMMER.TIM */
    { { 0x00, 0x39, 0x35, 0 }, 153620 }, /* MENU/IMINION.TIM */
    { { 0x00, 0x40, 0x36, 0 }, 153620 }, /* MENU/IOUTLAW.TIM */
    { { 0x00, 0x41, 0x37, 0 }, 153620 }, /* MENU/IRDKILL.TIM */
    { { 0x00, 0x42, 0x38, 0 }, 153620 }, /* MENU/ISPECTRE.TIM */
    { { 0x00, 0x43, 0x39, 0 }, 153620 }, /* MENU/ISWEET.TIM */
    { { 0x00, 0x44, 0x40, 0 }, 153620 }, /* MENU/ITHUMPER.TIM */
    { { 0x00, 0x45, 0x41, 0 }, 153620 }, /* MENU/IWARTHOG.TIM */
    { { 0x00, 0x46, 0x42, 0 }, 153620 }, /* MENU/IFPOWER2.TIM */
    { { 0x00, 0x47, 0x44, 0 }, 46832 }, /* CARS/AUGER.CAR */
    { { 0x00, 0x47, 0x67, 0 }, 50044 }, /* CARS/AXEL.CAR */
    { { 0x00, 0x48, 0x17, 0 }, 56444 }, /* CARS/CLUBKID.CAR */
    { { 0x00, 0x48, 0x45, 0 }, 54248 }, /* CARS/FIRE.CAR */
    { { 0x00, 0x48, 0x72, 0 }, 56648 }, /* CARS/FPOWER.CAR */
    { { 0x00, 0x49, 0x25, 0 }, 59428 }, /* CARS/GRIMM.CAR */
    { { 0x00, 0x49, 0x55, 0 }, 54984 }, /* CARS/HAMMER.CAR */
    { { 0x00, 0x50, 0x07, 0 }, 58248 }, /* CARS/MINION.CAR */
    { { 0x00, 0x50, 0x36, 0 }, 54856 }, /* CARS/OUTLAW.CAR */
    { { 0x00, 0x50, 0x63, 0 }, 46360 }, /* CARS/RDKILL.CAR */
    { { 0x00, 0x51, 0x11, 0 }, 56644 }, /* CARS/SPECTRE.CAR */
    { { 0x00, 0x51, 0x39, 0 }, 59144 }, /* CARS/SWEET.CAR */
    { { 0x00, 0x51, 0x68, 0 }, 50120 }, /* CARS/THUMPER.CAR */
    { { 0x00, 0x52, 0x18, 0 }, 55632 }, /* CARS/WARTHOG.CAR */
    { { 0x00, 0x52, 0x46, 0 }, 45068 }, /* CARS/DARKSIDE.CAR */
    { { 0x00, 0x52, 0x69, 0 }, 69408 }, /* CARS/PRIMEVAL.CAR */
    { { 0x01, 0x16, 0x04, 0 }, 475436 }, /* WORLDS/HOLLYWD.IMG */
    { { 0x01, 0x41, 0x66, 0 }, 456236 }, /* WORLDS/WASH.IMG */
    { { 0x00, 0x56, 0x19, 0 }, 434220 }, /* WORLDS/HANGAR18.IMG */
    { { 0x01, 0x29, 0x71, 0 }, 435756 }, /* WORLDS/NPOLE.IMG */
    { { 0x01, 0x23, 0x30, 0 }, 479276 }, /* WORLDS/LONDON.IMG */
    { { 0x01, 0x36, 0x18, 0 }, 443948 }, /* WORLDS/TOKYO.IMG */
    { { 0x01, 0x10, 0x01, 0 }, 417836 }, /* WORLDS/EGYPT.IMG */
    { { 0x01, 0x03, 0x23, 0 }, 475436 }, /* WORLDS/BLIMP.IMG */
    { { 0x01, 0x44, 0x64, 0 }, 268560 }, /* WORLDS/MENU.IMG */
    { { 0x01, 0x49, 0x62, 0 }, 348972 }, /* WORLDS/CKSHOUSE.IMG */
    { { 0x01, 0x53, 0x41, 0 }, 267820 }, /* WORLDS/WAREHOUS.IMG */
    { { 0x01, 0x12, 0x56, 0 }, 507432 }, /* WORLDS/HOLLYWD.TER */
    { { 0x01, 0x39, 0x10, 0 }, 421152 }, /* WORLDS/WASH.TER */
    { { 0x00, 0x53, 0x29, 0 }, 440072 }, /* WORLDS/HANGAR18.TER */
    { { 0x01, 0x26, 0x40, 0 }, 522844 }, /* WORLDS/NPOLE.TER */
    { { 0x01, 0x19, 0x12, 0 }, 650476 }, /* WORLDS/LONDON.TER */
    { { 0x01, 0x32, 0x59, 0 }, 529684 }, /* WORLDS/TOKYO.TER */
    { { 0x01, 0x06, 0x31, 0 }, 552268 }, /* WORLDS/EGYPT.TER */
    { { 0x00, 0x59, 0x07, 0 }, 645772 }, /* WORLDS/BLIMP.TER */
    { { 0x01, 0x46, 0x46, 0 }, 152476 }, /* WORLDS/MENU.TER */
    { { 0x01, 0x47, 0x46, 0 }, 339152 }, /* WORLDS/CKSHOUSE.TER */
    { { 0x01, 0x52, 0x08, 0 }, 220964 }, /* WORLDS/WAREHOUS.TER */
    { { 0x01, 0x55, 0x23, 0 }, 1638400 }, /* MOVIES/989STUDI.STR */
    { { 0x02, 0x05, 0x73, 0 }, 36601856 }, /* MOVIES/INTRO.STR */
    { { 0x06, 0x04, 0x20, 0 }, 11673600 }, /* MOVIES/AUGER.STR */
    { { 0x07, 0x20, 0x20, 0 }, 12713984 }, /* MOVIES/AXEL.STR */
    { { 0x08, 0x43, 0x03, 0 }, 12632064 }, /* MOVIES/CLUBKID.STR */
    { { 0x10, 0x05, 0x21, 0 }, 11517952 }, /* MOVIES/FIRE.STR */
    { { 0x11, 0x20, 0x20, 0 }, 11698176 }, /* MOVIES/FPOWER.STR */
    { { 0x12, 0x36, 0x32, 0 }, 6275072 }, /* MOVIES/GRIMM.STR */
    { { 0x13, 0x17, 0x21, 0 }, 12582912 }, /* MOVIES/HAMMER.STR */
    { { 0x14, 0x39, 0x15, 0 }, 12271616 }, /* MOVIES/MINION.STR */
    { { 0x15, 0x59, 0x07, 0 }, 10975232 }, /* MOVIES/OUTLAW.STR */
    { { 0x17, 0x10, 0x41, 0 }, 13582336 }, /* MOVIES/RDKILL.STR */
    { { 0x18, 0x38, 0x73, 0 }, 10878976 }, /* MOVIES/SPECTRE.STR */
    { { 0x19, 0x49, 0x60, 0 }, 11206656 }, /* MOVIES/SWEET.STR */
    { { 0x21, 0x02, 0x57, 0 }, 11452416 }, /* MOVIES/THUMPER.STR */
    { { 0x22, 0x17, 0x24, 0 }, 12058624 }, /* MOVIES/WARTHOG.STR */
};
#endif
