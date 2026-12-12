#include "common.h"

extern void EnterCriticalSection(void);
extern void StartCARD2(void);
extern void ChangeClearPAD(s32 a);
extern void ExitCriticalSection(void);

void StartCARD(void) {
    EnterCriticalSection();
    StartCARD2();
    ChangeClearPAD(0);
    ExitCriticalSection();
}
