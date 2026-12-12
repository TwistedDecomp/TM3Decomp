#include "pad_bios.h"

extern void StartPAD2(void);
extern void ChangeClearPAD(s32 a);
extern void EnablePAD(void);

s32 StartPAD(void) {
    StartPAD2();
    ChangeClearPAD(0);
    EnablePAD();
    return 1;
}
