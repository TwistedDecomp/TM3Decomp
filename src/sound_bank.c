#include "spu_voice.h"
#include "structs.h"

enum {
    SAMPLE_VOICE_ATTRIBUTES = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA,
    SAMPLE_ENVELOPE_ATTRIBUTES = SPU_VOICE_ADSR_AMODE | SPU_VOICE_ADSR_SMODE | SPU_VOICE_ADSR_RMODE |
                                 SPU_VOICE_ADSR_AR | SPU_VOICE_ADSR_DR | SPU_VOICE_ADSR_SR |
                                 SPU_VOICE_ADSR_RR | SPU_VOICE_ADSR_SL
};

s32 sampleVolumeScale = 16;
s32 loadedSampleCount = 0;
s32 baseBankSampleCount = 0;

void startSampleVoice(s32 sample, s32 position, s32 voice, s32 pitch,
                      s32 volumeLeft, s32 volumeRight) {
    SpuVoiceAttr attributes;
    SoundSample *entry;
    SoundSample *samples;
    s32 offset;
    /* On PS1 a restarted sound can pass -1 here. SLLV uses its low five bits. */
    u32 voices = 1u << voice;

    SpuSetKey(0, voices);
    samples = soundSamples;
    entry = &samples[sample];
    attributes.mask = SAMPLE_VOICE_ATTRIBUTES;
    attributes.voices = voices;
    attributes.pitch = pitch;
    offset = (s32)((u32)entry->lengthUnits * position + 0x800) >> 12;
    attributes.address = entry->address + offset * 8;
    attributes.volumeLeft = (s32)((u32)volumeLeft * sampleVolumeScale) / 16;
    attributes.volumeRight = (s32)((u32)volumeRight * sampleVolumeScale) / 16;
    SpuSetKeyOnWithAttr(&attributes);
}

void startStereoSampleVoices(s32 sample, s32 pair, s32 pitch, s32 left0, s32 right0,
                   s32 left1, s32 right1) {
    SpuVoiceAttr attributes;
    u32 firstVoice, secondVoice, voices;

    if (sample >= loadedSampleCount)
        return;

    firstVoice = 1u << (pair * 2);
    secondVoice = 1u << (pair * 2 + 1);
    voices = firstVoice | secondVoice;
    SpuSetKey(0, voices);

    attributes.mask = SAMPLE_VOICE_ATTRIBUTES;
    attributes.voices = firstVoice;
    attributes.pitch = pitch;
    attributes.address = soundSamples[sample].address;
    attributes.volumeLeft = (s32)((u32)left0 * sampleVolumeScale) / 16;
    attributes.volumeRight = (s32)((u32)right0 * sampleVolumeScale) / 16;
    SpuSetVoiceAttr(&attributes);

    attributes.voices = secondVoice;
    attributes.address = soundSamples[sample + 1].address;
    attributes.volumeLeft = (s32)((u32)left1 * sampleVolumeScale) / 16;
    attributes.volumeRight = (s32)((u32)right1 * sampleVolumeScale) / 16;
    SpuSetVoiceAttr(&attributes);
    SpuSetKey(1, voices);
}

void setSampleVoiceVolume(s32 voice, s32 left, s32 right) {
    s32 volumeScale = sampleVolumeScale;
    SpuSetVoiceVolume(voice, (s16)(left * volumeScale / 16), (s16)(right * volumeScale / 16));
}

void setSampleVolumeScale(s32 volumeScale) {
    sampleVolumeScale = volumeScale;
}

void resetToBaseSoundBank(void) {
    loadedSampleCount = baseBankSampleCount;
}

s32 appendSoundBank(u8 *bank) {
    s32 previous = loadedSampleCount;

    if (bank) {
        loadedSampleCount += (s16)uploadVabSamples((VabHeader *)bank, previous);
    }
    return previous;
}

s32 initializeSoundBank(u8 *bank) {
    SpuVoiceAttr cfg;

    SpuInit();
    SpuSetCommonMasterVolume(0x3FFF, 0x3FFF);
    SpuSetCommonCDMix(1);
    SpuSetTransferMode(0);

    if (bank != 0) {
        loadedSampleCount = (s16)uploadVabSamples((VabHeader *)bank, 0);
    } else {
        loadedSampleCount = 0;
    }
    cfg.mask = SAMPLE_VOICE_ATTRIBUTES | SAMPLE_ENVELOPE_ATTRIBUTES;
    cfg.voices = 0xFFFFFF;
    cfg.volumeLeft = 0x1FFF;
    cfg.volumeRight = 0x1FFF;
    cfg.pitch = 0xF00;
    cfg.attackMode = SPU_VOICE_LINEARIncN;
    cfg.sustainMode = SPU_VOICE_LINEARIncN;
    cfg.releaseMode = SPU_VOICE_LINEARDecN;
    cfg.address = 0;
    cfg.attack = 0;
    cfg.decay = 0;
    cfg.sustain = 0;
    cfg.release = 0;
    cfg.sustainLevel = 0xF;

    baseBankSampleCount = loadedSampleCount;
    SpuSetVoiceAttr(&cfg);
    return loadedSampleCount;
}
