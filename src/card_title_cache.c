#include "card_title.h"

/* drawCardSaveTitle encodes up to 32 double-byte characters and copies the terminating zero. */
s8 cachedWideCardTitle[CARD_TITLE_BYTES + 1] __attribute__((section(".data"))) = { 0 };
