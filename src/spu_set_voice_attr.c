#include "spu_transfer.h"
#include "spu_voice.h"
#include "spu_pitch.h"

extern u16 _spu_voice_centerNote[24];

static inline u32 volumeSweepBits(s16 mode) {
    switch (mode) {
    case SPU_VOICE_LINEARIncN: return 0x8000;
    case SPU_VOICE_LINEARIncR: return 0x9000;
    case SPU_VOICE_LINEARDecN: return 0xA000;
    case SPU_VOICE_LINEARDecR: return 0xB000;
    case SPU_VOICE_EXPIncN: return 0xC000;
    case SPU_VOICE_EXPIncR: return 0xD000;
    case SPU_VOICE_EXPDec: return 0xE000;
    }
    return 0;
}

void SpuSetVoiceAttr(SpuVoiceAttr *arg) {
    SpuVoiceAttr *attributes = arg;
    s32 voice = 0;
    u32 mask = attributes->mask;
    s32 all = mask == 0;
    u32 value, sweep, mode;
    u16 envelope;
    u16 *centerNote = _spu_voice_centerNote;

    for (; voice < 24; ++voice, ++centerNote) {
        s32 base;

        if (!(attributes->voices & (1u << voice)))
            continue;
        base = voice * 8;
        if (all || (mask & SPU_VOICE_PITCH))
            _spu_RXX[base + 2] = attributes->pitch;
        if (all || (mask & SPU_VOICE_SAMPLE_NOTE))
            *centerNote = attributes->sampleNote;
        if (all || (mask & SPU_VOICE_NOTE)) {
            u16 center = *centerNote;
            u16 note = attributes->note;
            u16 pitch = _spu_note2pitch(center >> 8, center & 0xFF, note >> 8, note & 0xFF);
            _spu_RXX[base + 2] = pitch;
        }
        if (all || (mask & SPU_VOICE_VOLL)) {
            value = attributes->volumeLeft & 0x7FFF;
            sweep = 0;

            if (all || (mask & SPU_VOICE_VOLMODEL)) {
                sweep = volumeSweepBits(attributes->volumeMode[0]);
            }
            if (sweep) {
                if (attributes->volumeLeft >= 128)
                    value = 127;
                else if (attributes->volumeLeft < 0)
                    value = 0;
            }
            _spu_RXX[base] = value | sweep;
        }
        if (all || (mask & SPU_VOICE_VOLR)) {
            value = attributes->volumeRight & 0x7FFF;
            sweep = 0;

            if (all || (mask & SPU_VOICE_VOLMODER)) {
                sweep = volumeSweepBits(attributes->volumeMode[1]);
            }
            if (sweep) {
                if (attributes->volumeRight >= 128)
                    value = 127;
                else if (attributes->volumeRight < 0)
                    value = 0;
            }
            _spu_RXX[base + 1] = value | sweep;
        }

        if (all || (mask & SPU_VOICE_WDSA))
            _spu_FsetRXXa(base | 3, attributes->address);
        if (all || (mask & SPU_VOICE_LSAX))
            _spu_FsetRXXa(base | 7, attributes->loopAddress);
        if (all || (mask & SPU_VOICE_ADSR_ADSR1))
            _spu_RXX[base + 4] = attributes->adsr1;
        if (all || (mask & SPU_VOICE_ADSR_ADSR2))
            _spu_RXX[base + 5] = attributes->adsr2;

        if (all || (mask & SPU_VOICE_ADSR_AR)) {
            value = attributes->attack;
            if (value >= 128)
                value = 127;
            mode = 0;
            if (all || (mask & SPU_VOICE_ADSR_AMODE)) {
                if (attributes->attackMode == SPU_VOICE_EXPIncN)
                    mode = 0x80;
            }
            envelope = _spu_RXX[base + 4];
            _spu_RXX[base + 4] = (envelope & 0xFF) | ((value | mode) << 8);
        }
        if (all || (mask & SPU_VOICE_ADSR_DR)) {
            value = attributes->decay;
            if (value >= 16)
                value = 15;
            envelope = _spu_RXX[base + 4];
            _spu_RXX[base + 4] = (envelope & 0xFF0F) | (value << 4);
        }
        if (all || (mask & SPU_VOICE_ADSR_SR)) {
            value = attributes->sustain;
            if (value >= 128)
                value = 127;
            mode = 0x100;

            if (all || (mask & SPU_VOICE_ADSR_SMODE)) {
                switch (attributes->sustainMode) {
                case SPU_VOICE_LINEARIncN: mode = 0; break;
                case SPU_VOICE_EXPIncN: mode = 0x200; break;
                case SPU_VOICE_EXPDec: mode = 0x300; break;
                }
            }
            envelope = _spu_RXX[base + 5];
            _spu_RXX[base + 5] = (envelope & 0x3F) | ((value | mode) << 6);
        }
        if (all || (mask & SPU_VOICE_ADSR_RR)) {
            value = attributes->release;
            if (value >= 32)
                value = 31;
            mode = 0;
            if (all || (mask & SPU_VOICE_ADSR_RMODE)) {
                switch (attributes->releaseMode) {
                case SPU_VOICE_LINEARDecN: mode = 0; break;
                case SPU_VOICE_EXPDec: mode = 0x20; break;
                }
            }
            envelope = _spu_RXX[base + 5];
            _spu_RXX[base + 5] = (envelope & 0xFFC0) | (value | mode);
        }
        if (all || (mask & SPU_VOICE_ADSR_SL)) {
            value = attributes->sustainLevel;
            if (value >= 16)
                value = 15;
            envelope = _spu_RXX[base + 4];
            _spu_RXX[base + 4] = (envelope & 0xFFF0) | value;
        }
    }

    waitForSpuWrite(2, 1);
}
