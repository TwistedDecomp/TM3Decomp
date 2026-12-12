#include "heap_block.h"

u8 *getAlignedAssetLoadBase(void) {
    alignAddressToWord(&assetLoadBase);
    return assetLoadBase;
}
