#ifndef TM3_LIBCOMB_H
#define TM3_LIBCOMB_H

#include "common.h"

/* Public interface and command selectors from PsyQ 4.3 LIBCOMB.H. */
void AddCOMB(void);
void DelCOMB(void);
void ChangeClearSIO(s32 mode);
s32 _comb_control(u32 command, u32 option, u32 value);

#define COMB_DSR 0x80
#define CombSioStatus()        _comb_control(0, 0, 0)
#define CombControlStatus()    _comb_control(0, 1, 0)
#define CombSetControl(bits)   _comb_control(1, 1, (bits))
#define CombReset()            _comb_control(2, 0, 0)
#define CombSetBPS(rate)       _comb_control(1, 3, (rate))
#define CombSetPacketSize(n)   _comb_control(1, 4, (n))
#define CombSetRTS(state)      _comb_control(3, 0, (state))
#define CombCTS()              _comb_control(3, 1, 0)
#define CombWaitCallback(fn)   _comb_control(4, 0, (fn))
#define CombResetVBLANK()      _comb_control(5, 0, 0)

#endif
