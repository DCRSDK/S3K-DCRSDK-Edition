/*
 * s3k_ym2612.h - project-written Yamaha YM2612 (OPN2) FM synthesis core.
 *
 * Written for s3k-c from the documented behaviour of the chip (Yamaha
 * datasheet facts and widely documented register semantics). No code from
 * any existing emulator was used. All state lives in S3kYm2612 so several
 * chips may coexist and callers may embed the struct directly.
 *
 * Model: one call to s3k_ym2612_clock() = one native output sample
 * = 144 master clocks (7,670,453 Hz NTSC / 144 = ~53,267 Hz).
 */
#ifndef S3K_YM2612_H
#define S3K_YM2612_H

#include <stdint.h>
#include "dcrsdk_extras.h"                                          /* TONGARA-EXTRAS */
#if S3K_DC_MAIN_SOUND
#include "s3k_ym2612_exact.h"                                       /* TONGARA-EXTRAS */
#endif

#define S3K_YM2612_CLOCK_NTSC 7670453u
#define S3K_YM2612_CLOCKS_PER_SAMPLE 144u

enum { S3K_YM_EG_ATTACK, S3K_YM_EG_DECAY, S3K_YM_EG_SUSTAIN, S3K_YM_EG_RELEASE };

typedef struct S3kYmOperator {
    uint32_t phase;      /* 20-bit phase accumulator */
    uint16_t att;        /* envelope attenuation, 10 bits, 0 = loudest, 1 unit = 0.09375 dB */
    uint8_t state;       /* S3K_YM_EG_* */
    uint8_t key;         /* key currently on */
    uint8_t ssg_inv;     /* SSG-EG output inversion state */
    uint8_t dt, mul;     /* $30: detune (3 bits), multiple (4 bits) */
    uint8_t tl;          /* $40: total level (7 bits, 0.75 dB steps) */
    uint8_t ks, ar;      /* $50: key scale (2 bits), attack rate (5 bits) */
    uint8_t am, d1r;     /* $60: AM enable, first decay rate */
    uint8_t d2r;         /* $70: second decay (sustain) rate */
    uint8_t sl, rr;      /* $80: sustain level, release rate */
    uint8_t ssg;         /* $90: SSG-EG mode (bit 3 enables) */
} S3kYmOperator;

typedef struct S3kYmChannel {
    uint16_t fnum;       /* 11-bit F-number */
    uint8_t block;       /* 3-bit octave */
    uint8_t latch;       /* $A4 latched high byte (block/fnum high) */
    uint8_t alg, fb;     /* $B0 */
    uint8_t left, right; /* $B4 bit 7 / bit 6 */
    uint8_t ams, pms;    /* $B4 bits 4-5 / 0-2 */
    int32_t fb_hist[2];  /* last two outputs of operator S1 (feedback) */
} S3kYmChannel;

typedef struct S3kYm2612 {
    /* Operators stored in register order: [0]=S1 [1]=S3 [2]=S2 [3]=S4
       (register offsets +0,+4,+8,+12). */
    S3kYmOperator op[6][4];
    S3kYmChannel ch[6];
    /* Channel 3 special mode: per-operator frequencies from $A8-$AE.
       index 0 = $A8/$AC (S3), 1 = $A9/$AD (S1), 2 = $AA/$AE (S2). */
    uint16_t ch3_fnum[3];
    uint8_t ch3_block[3];
    uint8_t ch3_latch;
    uint8_t mode27;      /* last value written to $27 */
    uint8_t dac_enable;  /* $2B bit 7 */
    uint8_t dac_data;    /* $2A */
    uint8_t lfo_enable, lfo_freq; /* $22 */
    uint8_t lfo_step;    /* 0..127 */
    uint16_t lfo_div;
    uint16_t timer_a_reg; /* 10-bit */
    uint8_t timer_b_reg;
    uint16_t timer_a_cnt;
    uint16_t timer_b_cnt;
    uint8_t timer_b_pre;
    uint8_t status;      /* bit0 timer A overflow, bit1 timer B overflow */
    uint16_t eg_cnt;     /* global envelope counter (12 bits) */
    uint8_t eg_div;      /* divides the sample clock by 3 */
    uint8_t quantize9;   /* 1 = truncate channel outputs to the 9-bit DAC (default) */
    uint8_t ladder;      /* 1 = emulate YM2612 DAC crossover distortion (default 0) */
    uint8_t addr[2];
    int32_t chan_out[6]; /* last output of each channel (for meters/debugging) */
    /* Tables generated at reset from math (not copied data) */
    uint16_t logsin[256];  /* -log2(sin) quarter wave, 4.8 fixed point */
    uint16_t exptab[256];  /* 2^-x mantissa, 13 bits */
    uint32_t pm_depth[8];  /* PM depth per PMS as 16.16 frequency ratio - 1 */
#if S3K_DC_MAIN_SOUND
    /* TONGARA-EXTRAS: the chip heard: main's, Genesis Plus GX's sound sample for sample
       (src/ym2612_exact.c). The writes still reach the fields above, so code that reads
       them sees the same registers; this chip's own sound and envelopes no longer run. */
    S3kYmExact exact_chip;
    uint8_t keep_bias;   /* TONGARA-EXTRAS: the idle chip's bias left in its output, as main's (the live effects' chip: its DC blocker takes it off) */
    unsigned *channel_mask;   /* TONGARA-EXTRAS: the channel mask this chip reads and sets (DC_SFX_WORKER: the effects' own); 0: s3k_audio_channel_mask */
#endif
} S3kYm2612;

void s3k_ym2612_reset(S3kYm2612 *chip);
void s3k_ym2612_write(S3kYm2612 *chip, unsigned part, uint8_t reg, uint8_t value);
uint8_t s3k_ym2612_status(const S3kYm2612 *chip);
void s3k_ym2612_clock(S3kYm2612 *chip, int32_t *left, int32_t *right);
/* TONGARA-EXTRAS: Dreamcast: n samples with nothing written between them, as n calls of s3k_ym2612_clock */
void s3k_ym2612_run(S3kYm2612 *chip, unsigned n, int32_t *left, int32_t *right);

#endif
