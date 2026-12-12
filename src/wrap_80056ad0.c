#include "common.h"

extern void StopCARD2(void);
extern void _ExitCard(void);

void StopCARD(void) {
    StopCARD2();
    _ExitCard();
}
