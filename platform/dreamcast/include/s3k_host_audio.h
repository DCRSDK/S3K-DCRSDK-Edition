/* Host audio glue (not game logic): runs the translated sound driver
 * (src/smps.c) against the project's YM2612/PSG cores (src/audio_mix.c) and
 * produces interleaved stereo int16 PCM, one video frame at a time. */
#ifndef S3K_HOST_AUDIO_H
#define S3K_HOST_AUDIO_H
#include "s3k_smps.h"
#include "s3k_audio_mix.h"
#include "dcrsdk_extras.h"                         /* TONGARA-EXTRAS */
#if S3K_TONGARA_EXTRAS && (DCRSDK_FM_MIX || DC_LIVE_SEPARATE)
/* TONGARA-EXTRAS: FM MIX (src/dcrsdk_fm_mix.c), main's, for the live effects' engine (DC_LIVE_SEPARATE).
 * A driver's chip writes with the Z80 time they were made at, so each can be heard at its place in the frame. */
typedef struct { uint32_t at; uint8_t chip, reg, value; } DcrsdkChipWrite;   /* chip 0, 1: YM2612 parts; 2: PSG */
typedef struct {
    const S3kSmps *driver;
    S3kAudioMix *mix;
    unsigned count;
    DcrsdkChipWrite write[2048];
} DcrsdkChipWrites;
#endif
#if S3K_DC_MAIN_SOUND
typedef struct { uint64_t at; uint8_t chip, reg, value; } S3kLiveWrite;   /* TONGARA-EXTRAS: a write at its Z80 time */
#define S3K_LIVE_WRITES 2048u
#endif
typedef struct {
    S3kSmps driver;
    S3kAudioMix mix;
    unsigned rate;
    double cycles_per_sample,carry,cycle_carry;
#if S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: live effects as main's SEPARATE plays them (src/dcrsdk_fm_mix.c): an effects
     * driver of their own, on a chip of its own, running on through its handler, every write at
     * its own time and heard on the chips' own clocks (s3k_audio_mix_render_timed). It is given
     * only the effects with no recording (s3k_host_audio_live_request), and the stop and pause. */
    S3kSmps live;
    S3kAudioMix live_mix;
    uint8_t live_ram[0x2000];
    S3kLiveWrite live_w[S3K_LIVE_WRITES];
    unsigned live_count, live_next;
    uint8_t live_music_seen;
    uint8_t live_quiet;         /* TONGARA-EXTRAS: frames it has been silent (its filters settle, then it idles) */
    uint64_t live_acc;          /* TONGARA-EXTRAS: its cycles per sample, carried as the console's (46 fractional bits) */
#endif
#if S3K_TONGARA_EXTRAS && (DCRSDK_FM_MIX || DC_LIVE_SEPARATE)
    /* TONGARA-EXTRAS: main's (src/dcrsdk_fm_mix.c): its effects driver on a chip of its own, and FM MIX's.
     * 'driver' is the console's own, always run as the console runs it. SEPARATE plays this music copy
     * and the effects driver; the live effects' engine (DC_LIVE_SEPARATE) the effects driver only. */
    S3kSmps sfx_driver;
    S3kAudioMix sfx_mix;
    uint8_t sfx_ram[0x2000];
    uint8_t expanded_sfx;
    S3kSmps music_driver;
    S3kAudioMix music_mix;
    uint8_t music_ram[0x2000];
    DcrsdkChipWrites console_writes, music_writes, effect_writes;
    /* TOGETHER plays 'driver' without the 68000's holds; this silent copy of it is held as HARDWARE
     * holds it, only to say when its handler begins (the 68000's view of its requests). */
    S3kSmps timing_driver;
    uint8_t timing_ram[0x2000];
    uint8_t fm_mix;                                /* the setting the drivers are set up for, 0xff for none */
#endif
} S3kHostAudio;
#if S3K_TONGARA_EXTRAS && (DCRSDK_FM_MIX || DC_LIVE_SEPARATE)
S3kResult dcrsdk_fm_mix_frame(S3kHostAudio *a, int16_t *out, unsigned *frames);   /* TONGARA-EXTRAS */
void dcrsdk_fm_mix_restart(void);   /* TONGARA-EXTRAS: Dreamcast: the sound started again */
#if DC_SFX_WORKER
/* TONGARA-EXTRAS: the live effects' samples on a thread of their own (src/dcrsdk_fm_mix.c, sfx_hand_off): the oldest
   frame given, worked out (0: none waiting); the samples given and not yet made; the frames waiting. The port sets
   the two hooks: wake the thread, and wait until it has done every frame given. */
int dcrsdk_fm_mix_render(S3kHostAudio *a, int16_t *out, unsigned *frames);
unsigned dcrsdk_fm_mix_queued(void);
unsigned dcrsdk_fm_mix_jobs(void);
extern void (*dcrsdk_sfx_wake)(void), (*dcrsdk_sfx_drain)(void), (*dcrsdk_sfx_catch_up)(unsigned most);
#endif
#endif
S3kResult s3k_host_audio_init(S3kHostAudio *a,S3kMemory *memory,uint8_t *z80_ram,unsigned rate);
/* One 60 Hz frame: DAC loop and chips advance sample by sample, then the
 * driver's V-int runs. Writes rate/60 (rounded with carry) frames to out
 * (capacity >= rate/60+1) and returns the count in *frames. */
S3kResult s3k_host_audio_frame(S3kHostAudio *a,int16_t *out,unsigned *frames);
#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: an effect with no recording, for the live effects driver ('slot' its mailbox byte). */
void s3k_host_audio_live_request(S3kHostAudio *a,unsigned slot,uint8_t value);
#endif
#endif
