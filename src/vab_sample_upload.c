#include "vblank.h"
#include "structs.h"
#include "spu_voice.h"
#include "field_offset.h"

extern s32 PsyqStrncmp(const s8 *left, const s8 *right, s32 length);
extern const s8 vabRepeatedNibbleTail[], vabZeroTail[];

/* Program and tone records follow ProgAtr and VagAtr in PsyQ LIBSND.H. */
typedef struct {
    u8 toneCount, volume, priority, mode, pan;
    s8 reserved;
    s16 attributes;
    u32 reservedWords[2];
} VabProgram;

typedef struct {
    u8 priority, mode, volume, pan;
    u8 centerNote, fineTune, minNote, maxNote;
    u8 vibratoDepth, vibratoTime, portamentoDepth, portamentoTime;
    u8 pitchBendMin, pitchBendMax, reservedBytes[2];
    u16 adsr1, adsr2;
    s16 program, sample, reservedWords[4];
} VabTone;

typedef struct {
    VabTone tones[16];
} VabProgramTones;

/* The fixed directory is followed by 16 tones per active program. */
typedef struct {
    VabHeader header;
    VabProgram programs[128];
} VabDirectory;

typedef struct {
    u16 reserved;
    u16 lengthUnits[255];  /* The first sample has VAG number 1. */
} VabSampleLengths;

s32 uploadVabSamples(VabHeader *header, s32 firstSample) {
    u8 *bank = (u8 *)header;
    u32 spuAddress;
    s32 i, total = 0;
    VabSampleLengths *lengthTable = (VabSampleLengths *)(bank + sizeof(VabDirectory)
                                     + header->programCount * sizeof(VabProgramTones));
    const u16 *lengthBase = lengthTable->lengthUnits;
    /* The ADPCM payload starts immediately after the 256-halfword length table. */
    u32 sampleAddress = header->programCount * sizeof(VabProgramTones)
                    + sizeof(VabDirectory) + sizeof(VabSampleLengths);

    sampleAddress += (u32)bank;
    {
        s32 count = header->sampleCount;

        i = 0;
        if (count) {
            const u16 *sampleLength = lengthBase;
            do {
                total += *sampleLength++ * 8;
                ++i;
            } while (i < count);
        }
    }
    if (!firstSample) {
        spuAddress = 0x1010;
    } else {
        SoundSample *samples = soundSamples;
        s32 previousIndex = firstSample - 1;
        SoundSample *previous = &samples[previousIndex];
        spuAddress = previous->address + previous->lengthUnits * 8;
    }
    SpuSetTransferStartAddr(spuAddress);
    SpuWrite((u8 *)sampleAddress, total);

    {
        const u16 *length;
        u32 offset;

        offset = 0;
        length = lengthBase;
        for (i = 0; i < header->sampleCount; i++) {
            SoundSample *samples = soundSamples;
            s8 *tail;
            u8 centerNote;

            samples[firstSample].address = spuAddress + offset;
            offset += *length * 8;
            /* TM3 uses the sample index here. In the two base banks the
             * last lookups reach the length table or the ADPCM payload. */
            centerNote = bank[sizeof(VabDirectory) + i * sizeof(VabProgramTones)
                              + FIELD_OFFSET(VabTone, centerNote)];
            samples[firstSample].pitch = centerNote == 48 ? 0x3D5 :
                                         centerNote == 60 ? 0x7AA : 0x51C;
            tail = (s8 *)(sampleAddress + offset - 15);
            /* The second pattern ends at its first NUL, after the 0x07 flag. */
            if (PsyqStrncmp(tail, vabRepeatedNibbleTail, 15) == 0 ||
                PsyqStrncmp(tail, vabZeroTail, 15) == 0)
                samples[firstSample].restartOnVoiceEnd = 0;
            else
                samples[firstSample].restartOnVoiceEnd = 1;
            samples[firstSample].lengthUnits = *length++;
            firstSample++;
        }
    }

    do {
        VSync(0);
    } while (!SpuIsTransferCompleted(0));
    return (s16)header->sampleCount;
}
