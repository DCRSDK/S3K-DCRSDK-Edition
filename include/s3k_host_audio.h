/* Host audio glue (not game logic): runs the translated sound driver
 * (src/smps.c) against the project's YM2612/PSG cores (src/audio_mix.c) and
 * produces interleaved stereo int16 PCM, one video frame at a time. */
#ifndef S3K_HOST_AUDIO_H
#define S3K_HOST_AUDIO_H
#include "s3k_smps.h"
#include "s3k_audio_mix.h"
#include "dcrsdk_extras.h"                         /* TONGARA-EXTRAS */
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
/* TONGARA-EXTRAS: FM MIX (src/dcrsdk_fm_mix.c). A driver's chip writes with the Z80
 * time they were made at, so each can be heard at its place in the frame. */
typedef struct { uint32_t at; uint8_t chip, reg, value; } DcrsdkChipWrite;   /* chip 0, 1: YM2612 parts; 2: PSG */
typedef struct {
    const S3kSmps *driver;
    S3kAudioMix *mix;
    unsigned count;
    DcrsdkChipWrite write[2048];
} DcrsdkChipWrites;
#endif
typedef struct {
    S3kSmps driver;
    S3kAudioMix mix;
    unsigned rate;
    double cycles_per_sample,carry,cycle_carry;
    /* DCRSDK Edition: a separate native driver/chip bank for effects. Music
     * never sees those requests, so its voices and DAC timing remain intact. */
    S3kSmps sfx_driver;
    S3kAudioMix sfx_mix;
    uint8_t sfx_ram[0x2000];
    uint8_t expanded_sfx;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    /* TONGARA-EXTRAS: FM MIX. 'driver' is the console's own, always run as the
     * console runs it. SEPARATE plays this music copy and the effects driver. */
    S3kSmps music_driver;
    S3kAudioMix music_mix;
    uint8_t music_ram[0x2000];
    DcrsdkChipWrites console_writes, music_writes, effect_writes;
    /* TONGARA-EXTRAS: TOGETHER plays 'driver' without the 68000's holds; this silent copy
     * of it is held as HARDWARE holds it, only to say when its handler begins (the 68000's
     * view of its requests), so the game's timing never depends on the setting. */
    S3kSmps timing_driver;
    uint8_t timing_ram[0x2000];
    uint8_t fm_mix;                                /* the setting the drivers are set up for, 0xff for none */
#endif
} S3kHostAudio;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
S3kResult dcrsdk_fm_mix_frame(S3kHostAudio *a, int16_t *out, unsigned *frames);   /* TONGARA-EXTRAS */
#endif
S3kResult s3k_host_audio_init(S3kHostAudio *a,S3kMemory *memory,uint8_t *z80_ram,unsigned rate);
/* One 60 Hz frame: DAC loop and chips advance sample by sample, then the
 * driver's V-int runs. Writes rate/60 (rounded with carry) frames to out
 * (capacity >= rate/60+1) and returns the count in *frames. */
S3kResult s3k_host_audio_frame(S3kHostAudio *a,int16_t *out,unsigned *frames);
#endif
