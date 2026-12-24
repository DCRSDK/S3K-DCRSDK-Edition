/*
 * s3k_audio_mix.h - mixes the YM2612 native stream and the PSG into
 * interleaved stereo int16 at a host rate.
 */
#ifndef S3K_AUDIO_MIX_H
#define S3K_AUDIO_MIX_H

#include <stdint.h>
#include "s3k_ym2612.h"
#include "s3k_psg.h"

#ifndef TOOLS_ANTI_FOLD
#ifdef DCRSDK_MAIN_SOUND
#define TOOLS_ANTI_FOLD 1   /* TONGARA-EXTRAS: the Dreamcast's music tools: a windowed sinc to the host rate, nothing folded (0: the straight-line blend, as before) */
#else
#define TOOLS_ANTI_FOLD 0   /* (the PC game: unchanged) */
#endif
#endif
typedef struct S3kAudioMix {
    S3kYm2612 ym;
    S3kPsg psg;
    unsigned rate;
    uint64_t step;   /* YM samples per host frame, 32.32 fixed point */
    uint64_t pos;    /* fractional position between ym_prev and ym_cur */
    int32_t prev_l, prev_r, cur_l, cur_r;
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
    uint8_t lowpass;      /* TONGARA-EXTRAS: FM MIX: filter the YM2612 at 16 kHz before the host rate */
    double lp_l[2], lp_r[2];   /* TONGARA-EXTRAS: FM MIX: the low-pass's state */
    double tr_l[7], tr_r[7];   /* TONGARA-EXTRAS: FM MIX: the treble as Genesis Plus GX takes it down */
    double ps[7];              /* TONGARA-EXTRAS: FM MIX: the PSG's treble as Genesis Plus GX keeps it */
    uint8_t timed;             /* TONGARA-EXTRAS: FM MIX: run on the master clock (s3k_audio_mix_render_timed) */
    uint8_t untimed_ran;       /* TONGARA-EXTRAS: FM MIX: the untimed path has run its chips */
    uint64_t origin_mc;        /* TONGARA-EXTRAS: FM MIX: timed: new chips' first master clock (0 unless set) */
    uint64_t ym_mc;            /* TONGARA-EXTRAS: FM MIX: timed: the next YM2612 sample's master clock */
    int32_t held_l, held_r;    /* TONGARA-EXTRAS: FM MIX: timed: the YM2612's last sample, waiting for its PSG */
#if TOOLS_ANTI_FOLD
    double fold_l[64], fold_r[64];   /* TONGARA-EXTRAS: the Dreamcast's tools: the chip's last 64 filtered samples, for the sinc */
    uint32_t fold_n;
#endif
#endif
} S3kAudioMix;

void s3k_audio_mix_init(S3kAudioMix *mix, unsigned rate);
void s3k_audio_mix_render(S3kAudioMix *mix, int16_t *stereo, unsigned frames);
#if S3K_TONGARA_EXTRAS && DCRSDK_FM_MIX
/* TONGARA-EXTRAS: FM MIX: render calling 'tick' before each YM2612 sample (src/audio_mix.c). */
typedef void (*S3kAudioMixTick)(void *user, uint32_t fraction);
void s3k_audio_mix_render_ticks(S3kAudioMix *mix, int16_t *stereo, unsigned frames, S3kAudioMixTick tick, void *user);
/* TONGARA-EXTRAS: FM MIX: one host frame ending at master clock 'mc', the chips run on the
 * master clock as the console's: a YM2612 sample every 1,008 master clocks and a PSG tick every
 * 240, both counted from master clock 0. Before each YM2612 sample, 'deliver' is called with
 * its master clock and must give the chips every write made at or before it (YM2612 writes
 * with s3k_audio_mix_ym_write, PSG writes with s3k_audio_mix_psg_write_at and their own time),
 * as Genesis Plus GX applies them. The output is one YM2612 sample later than the untimed
 * path's, so each PSG write can land on its own tick within the sample. */
typedef void (*S3kAudioMixDeliver)(void *user, uint64_t mc);   /* TONGARA-EXTRAS: FM MIX */
void s3k_audio_mix_render_timed(S3kAudioMix *mix, int16_t *stereo, uint64_t mc, S3kAudioMixDeliver deliver, void *user);   /* TONGARA-EXTRAS: FM MIX */
void s3k_audio_mix_psg_write_at(S3kAudioMix *mix, uint8_t value, uint64_t mc);   /* TONGARA-EXTRAS: FM MIX */
#endif
void s3k_audio_mix_ym_write(S3kAudioMix *mix, unsigned part, uint8_t reg, uint8_t value);
uint8_t s3k_audio_mix_ym_status(const S3kAudioMix *mix);
void s3k_audio_mix_psg_write(S3kAudioMix *mix, uint8_t value);

#endif
