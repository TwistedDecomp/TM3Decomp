#ifndef TM3_SPU_VOICE_H
#define TM3_SPU_VOICE_H

#include "common.h"

enum {
    SPU_VOICE_VOLL = 1u << 0,
    SPU_VOICE_VOLR = 1u << 1,
    SPU_VOICE_VOLMODEL = 1u << 2,
    SPU_VOICE_VOLMODER = 1u << 3,
    SPU_VOICE_PITCH = 1u << 4,
    SPU_VOICE_NOTE = 1u << 5,
    SPU_VOICE_SAMPLE_NOTE = 1u << 6,
    SPU_VOICE_WDSA = 1u << 7,
    SPU_VOICE_ADSR_AMODE = 1u << 8,
    SPU_VOICE_ADSR_SMODE = 1u << 9,
    SPU_VOICE_ADSR_RMODE = 1u << 10,
    SPU_VOICE_ADSR_AR = 1u << 11,
    SPU_VOICE_ADSR_DR = 1u << 12,
    SPU_VOICE_ADSR_SR = 1u << 13,
    SPU_VOICE_ADSR_RR = 1u << 14,
    SPU_VOICE_ADSR_SL = 1u << 15,
    SPU_VOICE_LSAX = 1u << 16,
    SPU_VOICE_ADSR_ADSR1 = 1u << 17,
    SPU_VOICE_ADSR_ADSR2 = 1u << 18
};

enum {
    SPU_VOICE_DIRECT, SPU_VOICE_LINEARIncN, SPU_VOICE_LINEARIncR, SPU_VOICE_LINEARDecN,
    SPU_VOICE_LINEARDecR, SPU_VOICE_EXPIncN, SPU_VOICE_EXPIncR, SPU_VOICE_EXPDec
};

typedef struct {
    u32 voices, mask;
    s16 volumeLeft, volumeRight;
    s16 volumeMode[2], currentVolume[2];
    u16 pitch, note, sampleNote;
    s16 envelope;
    u32 address, loopAddress;
    s32 attackMode, sustainMode, releaseMode;
    u16 attack, decay, sustain, release, sustainLevel, adsr1, adsr2;
} SpuVoiceAttr;

typedef struct {
    u32 form, version, id, fileSize;
    u16 reserved, programCount, toneCount, sampleCount;
    u8 masterVolume, pan, attributes[2];
    u32 reserved1;
} VabHeader;

enum {
    SPU_OFF,
    SPU_ON,
    SPU_OFF_ENV_ON,
    SPU_ON_ENV_OFF
};

enum { SPU_VOICE_COUNT = 24, SPU_ALL_VOICES = 0xFFFFFF };
void setSampleVoicePitchAndVolume(s32 voice, s32 pitch, s32 left, s32 right);
void stopAllSampleVoices(void);
void stopSampleVoice(s32 voice);
void shutDownSampleVoices(void);
void setCdMixVolume(s32 volume);
void silenceSampleVoices(void);
void setSampleVoicesToMinimumVolume(void);
void setSampleVolumeScale(s32 volumeScale);
void setSampleVoicePitch(s32 voice, u32 pitch);
void setSampleVoiceVolume(s32 voice, s32 left, s32 right);

s32 sampleDefaultPitch(s32 sample);
s32 sampleLengthUnits(s32 sample);
void startSampleAtPitch(s32 sample, s32 voice, s32 pitch, s32 left, s32 right);
void startSampleAtDefaultPitch(s32 sample, s32 voice, s32 left, s32 right);
void startStereoSampleAtDefaultPitch(s32 sample, s32 pair, s32 left0, s32 right0,
                                     s32 left1, s32 right1);
s32 sampleRestartsOnVoiceEnd(s32 sample);
s32 uploadVabSamples(VabHeader *bank, s32 firstSample);
s32 appendSoundBank(u8 *bank);
s32 initializeSoundBank(u8 *bank);

void startSampleVoice(s32 sample, s32 position, s32 voice, s32 pitch,
                      s32 volumeLeft, s32 volumeRight);

void startStereoSampleVoices(s32 sample, s32 pair, s32 pitch, s32 left0, s32 right0,
                             s32 left1, s32 right1);

typedef void (*SpuTransferCallback)(void);
extern SpuTransferCallback volatile _spu_transferCallback;
void _spu_FiDMA(void);

void SpuInit(void);
void SpuStart(void);
void SpuSetVoiceVolume(s32 voice, s16 left, s16 right);
void SpuSetVoicePitch(s32 voice, u16 pitch);
void SpuSetCommonMasterVolume(s16 left, s16 right);
void SpuSetCommonCDVolume(s16 left, s16 right);
void SpuSetCommonCDMix(s32 enabled);
s32 SpuSetTransferMode(s32 requestedMode);
s32 SpuIsTransferCompleted(s32 mode);
u32 SpuWrite(u8 *data, u32 size);
u32 SpuSetTransferStartAddr(u32 address);
void SpuSetKey(s32 on, u32 voices);
void SpuSetVoiceAttr(SpuVoiceAttr *attributes);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attributes);
void SpuGetAllKeysStatus(u8 *status);

#endif
