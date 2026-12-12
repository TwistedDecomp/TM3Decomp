#include "interrupt_callbacks.h"
#include "spu_transfer.h"
#include "spu_voice.h"

typedef struct {
    s32 mode;
    struct { s16 left, right; } depth;
    s32 delay, feedback;
} SpuReverbSettings;

extern struct {
    u32 mask;
    SpuReverbSettings settings;
} _spu_rev_attr;

extern u16 _spu_voice_centerNote[24];
extern s32 _spu_rev_startaddr[];
extern s32 _spu_rev_flag;
extern s32 _spu_rev_reserve_wa;
extern s32 _spu_rev_offsetaddr;
extern s32 _spu_AllocBlockNum;
extern s32 _spu_AllocLastNum;
extern s8 *_spu_memList;
extern s32 _spu_keystat;
extern volatile s32 _spu_RQmask, _spu_RQvoice;
extern s32 _spu_env;

void _SpuInit(s32 mode) {
    SpuReverbSettings *reverb;
    s32 voice;

    ResetCallback();
    _spu_init(mode);
    if (mode == 0) {
        for (voice = 0; voice < 24; voice++) {
            _spu_voice_centerNote[voice] = 0xC000;
        }
    }
    SpuStart();

    reverb = &_spu_rev_attr.settings;
    _spu_rev_flag = 0;
    _spu_rev_reserve_wa = 0;
    reverb->mode = 0;
    reverb->depth.left = 0;
    reverb->depth.right = 0;
    reverb->delay = 0;
    reverb->feedback = 0;
    _spu_rev_offsetaddr = _spu_rev_startaddr[0];
    _spu_FsetRXX(0xD1, _spu_rev_offsetaddr, 0);

    _spu_AllocBlockNum = 0;
    _spu_AllocLastNum = 0;
    _spu_memList = 0;
    _spu_trans_mode = 0;
    _spu_transMode = 0;
    _spu_keystat = 0;
    _spu_RQmask = 0;
    _spu_RQvoice = 0;
    _spu_env = 0;
}
