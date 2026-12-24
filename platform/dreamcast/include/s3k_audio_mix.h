/*
 * s3k_audio_mix.h - mixes the YM2612 native stream and the PSG into
 * interleaved stereo int16 at a host rate.
 */
#ifndef S3K_AUDIO_MIX_H
#define S3K_AUDIO_MIX_H

#include <stdint.h>
#include "s3k_ym2612.h"
#include "s3k_psg.h"
/* TONGARA-EXTRAS: Dreamcast: the filters' number type. 0: double, as SEPARATE's mixer on the PC, so the live
 * sound is the PC's to the bit. 1: single precision (not the PC's sums). */
#ifndef S3K_DC_MIX_FLOAT
#define S3K_DC_MIX_FLOAT 0
#endif
#if S3K_DC_MIX_FLOAT
typedef float s3k_mix_real;
#else
typedef double s3k_mix_real;
#endif

#ifndef DC_BLOCK32
#define DC_BLOCK32 1   /* TONGARA-EXTRAS: the DC blocker's sums in 32-bit halves, the same to the bit (0: in 64 bits, as before) */
#endif
#ifndef DC_ANTI_FOLD
#define DC_ANTI_FOLD 1   /* TONGARA-EXTRAS: the live sound taken to the host rate by a windowed sinc, nothing folded (0: the straight-line blend, as before) */
#endif
#ifndef DC_FIR_WHOLE
#define DC_FIR_WHOLE 1   /* TONGARA-EXTRAS: the treble filter summed in whole numbers where that is sure to truncate as its double sum (0: the double sum always) */
#endif
#ifndef DC_SIDE_STILL
#define DC_SIDE_STILL 1   /* TONGARA-EXTRAS: a side whose input is one value and whose filters are settled on it (a hard-panned sound's other side): its samples given once, its sinc sums by the row's weight total (0: every sample worked out) */
#endif
#ifndef DC_FLAT_FIRST
#define DC_FLAT_FIRST 1   /* TONGARA-EXTRAS: a flat PSG window's sum given again from the last two kept (0: every window summed) */
#endif
#ifndef DC_HOST_TIGHT
#define DC_HOST_TIGHT 1   /* TONGARA-EXTRAS: the host samples a side at a time, each sample's taps found once for both, the sure sums' rounding in 32-bit halves (0: both sides per sample, as before) */
#endif
#ifndef DC_HOST_ASM
#define DC_HOST_ASM 1   /* TONGARA-EXTRAS: Dreamcast: the tight host loop's common samples in SH4 assembly (0: all in C) */
#endif
#ifndef DC_SIDE_ASM
#define DC_SIDE_ASM 1   /* TONGARA-EXTRAS: Dreamcast: the side low-pass in SH4 assembly, the FPU in double mode once a run (0: the C loop) */
#endif
#ifndef DC_SIDE_MAC
#define DC_SIDE_MAC 1   /* TONGARA-EXTRAS: the treble's 7-tap sum by the SH4's multiply-accumulate over a buffer, the same sums (0: by 64-bit multiplies, as before) */
#endif
#ifndef DC_FOLD_INT
#define DC_FOLD_INT 1   /* TONGARA-EXTRAS: the sinc's history kept as the whole numbers it is, next to the block's samples (0: as doubles, copied each block) */
#endif
#ifndef DC_TWIN_SIDES
#define DC_TWIN_SIDES 1   /* TONGARA-EXTRAS: a side's filters and output worked out once when both sides' input and state are the same (0: each side, as before) */
#endif
#ifndef DC_HOST32
#define DC_HOST32 1   /* TONGARA-EXTRAS: the host samples' times and the sinc's rounding in 32-bit sums, the same results (0: in 64 bits, as before) */
#endif
#ifndef DC_FOLD_WHOLE
#define DC_FOLD_WHOLE 1   /* TONGARA-EXTRAS: the sinc summed in whole numbers where that is sure to round as its double sums (0: the double sums always) */
#endif
typedef struct S3kAudioMix {
    S3kYm2612 ym;
    S3kPsg psg;
    unsigned rate;
    uint64_t step;   /* YM samples per host frame, 32.32 fixed point */
    uint64_t pos;    /* fractional position between ym_prev and ym_cur */
    int32_t prev_l, prev_r, cur_l, cur_r;
    uint8_t lowpass;      /* TONGARA-EXTRAS: FM MIX: filter the YM2612 at 16 kHz before the host rate */
    double lp_l[2], lp_r[2];
#if S3K_DC_MAIN_SOUND
    s3k_mix_real tr_l[7], tr_r[7];   /* TONGARA-EXTRAS: main's: the treble as Genesis Plus GX takes it down */
    s3k_mix_real ps[7];              /* TONGARA-EXTRAS: main's: the PSG's treble as Genesis Plus GX keeps it */
    s3k_mix_real mlp_l[2], mlp_r[2]; /* TONGARA-EXTRAS: main's 16 kHz low-pass */
    int64_t dc_out[2];         /* TONGARA-EXTRAS: main's: Genesis Plus GX's DC blocker */
    int32_t dc_in[2];
    uint8_t timed;             /* TONGARA-EXTRAS: main's timed mix (FM MIX's s3k_audio_mix_render_timed) has started */
    uint64_t origin_mc;        /* TONGARA-EXTRAS: timed: new chips' first master clock */
    uint8_t paused;            /* TONGARA-EXTRAS: timed: not run for a while (silent): the grid taken up again from the next sample */
    uint64_t ym_mc;            /* TONGARA-EXTRAS: timed: the next YM2612 sample's master clock */
    int32_t held_l, held_r;    /* TONGARA-EXTRAS: timed: the YM2612's last sample, waiting for its PSG */
#if DC_ANTI_FOLD
#if DC_FOLD_INT
    int32_t fold_l[48], fold_r[48];        /* TONGARA-EXTRAS: anti-fold: the filters' last 48 samples, for the sinc */
    uint32_t fold_most[2]; uint8_t fold_chips[2];   /* TONGARA-EXTRAS: the last two blocks' largest samples, and how many each held */
    uint16_t fold_twin;                     /* TONGARA-EXTRAS: how many of the last filtered samples had both sides the same (up to 1023) */
#else
    s3k_mix_real fold_l[48], fold_r[48];   /* TONGARA-EXTRAS: anti-fold: the filters' last 48 samples, for the sinc */
#endif
#endif
#endif
} S3kAudioMix;

void s3k_audio_mix_init(S3kAudioMix *mix, unsigned rate);
void s3k_audio_mix_render(S3kAudioMix *mix, int16_t *stereo, unsigned frames);
/* TONGARA-EXTRAS: FM MIX: render calling 'tick' before each YM2612 sample (src/audio_mix.c). */
typedef void (*S3kAudioMixTick)(void *user, uint32_t fraction);
void s3k_audio_mix_render_ticks(S3kAudioMix *mix, int16_t *stereo, unsigned frames, S3kAudioMixTick tick, void *user);
void s3k_audio_mix_ym_write(S3kAudioMix *mix, unsigned part, uint8_t reg, uint8_t value);
uint8_t s3k_audio_mix_ym_status(const S3kAudioMix *mix);
void s3k_audio_mix_psg_write(S3kAudioMix *mix, uint8_t value);
void s3k_audio_mix_psg_write_at(S3kAudioMix *mix, uint8_t value, uint64_t mc);   /* TONGARA-EXTRAS: main's, for the live effects' engine (DC_LIVE_SEPARATE) */
#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: main's timed mix (src/audio_mix.c, FM MIX): one host sample, the chips run on the
 * master clock up to 'mc'; before each YM2612 sample (every 1,008 master clocks) 'deliver' is called
 * with its time, to give the chips every write made by then (YM2612 writes with
 * s3k_audio_mix_ym_write, PSG writes with s3k_psg_write_at and their own time); then main's gain
 * and its DC blocker, as s3k_audio_mix_render's main path. */
typedef void (*S3kAudioMixDeliver)(void *user, uint64_t mc);
void s3k_audio_mix_render_timed(S3kAudioMix *mix, int16_t *stereo, uint64_t mc, S3kAudioMixDeliver deliver, void *user);
/* TONGARA-EXTRAS: the timed chips with nothing to sound, run to 'mc' in one step (s3k_ym_exact_idle; the PSG's
 * ticks run): nothing is heard, its filters and DC blocker wait (settled: give it a few frames of silence first).
 * 0, and nothing done, if the YM2612 could still sound: render instead. */
int s3k_audio_mix_idle_to(S3kAudioMix *mix, uint64_t mc);
/* TONGARA-EXTRAS: Dreamcast: a whole frame of s3k_audio_mix_render_timed, worked out a block at a time (the
 * same sums): its n host samples at start + (i + 1) x total / n master clocks, each added to stereo (and
 * clamped). 'next' gives the next write's master clock (UINT64_MAX: none): the chip runs straight up to it. */
typedef uint64_t (*S3kAudioMixNext)(void *user);
void s3k_audio_mix_add_frame(S3kAudioMix *mix, int16_t *stereo, unsigned n, uint64_t start, uint32_t total,
                             S3kAudioMixDeliver deliver, S3kAudioMixNext next, void *user);
#endif

#endif
