/*
 * s3k_psg.h - project-written SN76489-style PSG as integrated in the
 * Mega Drive VDP (clock 3,579,545 Hz). Written from documented behaviour.
 */
#ifndef S3K_PSG_H
#define S3K_PSG_H

#include <stdint.h>
#include "dcrsdk_extras.h"                                          /* TONGARA-EXTRAS */

#define S3K_PSG_CLOCK_NTSC 3579545u

typedef struct S3kPsg {
    uint16_t period[4];   /* tone 0-2: 10-bit periods; [3] = noise control (3 bits) */
    uint8_t atten[4];     /* 4-bit attenuation, 15 = off */
    uint16_t counter[4];
    uint8_t output[4];    /* current square/noise output bit */
    uint16_t lfsr;        /* noise shift register */
    uint8_t latch;        /* latched register 0-7 */
    uint32_t frac;        /* fractional tick accumulator */
    int32_t vol[16];      /* amplitude per attenuation step (generated at reset) */
#ifndef DC_PSG_RUN
#define DC_PSG_RUN 1   /* TONGARA-EXTRAS: Dreamcast: a run's PSG samples in one call, silent tones moved on at its end, a tone flipping every tick in one step (0: sample by sample) */
#endif
#if S3K_DC_MAIN_SOUND
    uint64_t tick_mc;              /* TONGARA-EXTRAS: timed (main's FM MIX): the next tick's master clock */
    uint64_t queued_mc[64];        /* TONGARA-EXTRAS: timed: writes waiting for their tick */
    uint8_t queued_value[64], queued_from, queued_count;   /* TONGARA-EXTRAS: timed */
    uint32_t lazy;                 /* TONGARA-EXTRAS: timed: ticks run while silent, not yet worked out (they are in one step when next needed) */
#endif
} S3kPsg;

void s3k_psg_reset(S3kPsg *psg);
void s3k_psg_write(S3kPsg *psg, uint8_t value);
int32_t s3k_psg_sample(S3kPsg *psg, unsigned output_rate);
#if S3K_DC_MAIN_SOUND
/* TONGARA-EXTRAS: main's PSG output (src/psg.c with FM MIX): each channel 0 or twice its level,
   as the chip's own output, and the noise at rate 3 clocked by tone 2's own flips. */
int32_t s3k_psg_sample_main(S3kPsg *psg, unsigned output_rate);
/* TONGARA-EXTRAS: main's timed PSG (src/psg.c, FM MIX): a tick every 240 master clocks, counted from
 * master clock 0; a write made at master clock 'mc' is applied just before the first tick at or after
 * it, as Genesis Plus GX applies it. s3k_psg_sample_to runs every tick before 'until_mc' and gives
 * their average level (one-sided, as main's). */
void s3k_psg_write_at(S3kPsg *psg, uint8_t value, uint64_t mc);
int32_t s3k_psg_sample_to(S3kPsg *psg, uint64_t until_mc);
void s3k_psg_untimed(S3kPsg *psg);   /* any waiting writes applied now */
/* TONGARA-EXTRAS: Dreamcast: every tick before 'until_mc' in one step, for a PSG with nothing to sound
 * (every channel at attenuation 15) and no write waiting: its counters, outputs and noise end as
 * s3k_psg_sample_to leaves them. 0, and nothing done, otherwise. */
int s3k_psg_idle_to(S3kPsg *psg, uint64_t until_mc);
/* TONGARA-EXTRAS: Dreamcast: n samples at once, sample j being s3k_psg_sample_to(psg, first_mc + j x step_mc), for a
 * PSG with no write waiting before the last of them (step_mc at least 240). 0, and nothing done, otherwise. */
int s3k_psg_run(S3kPsg *psg, uint64_t first_mc, uint32_t step_mc, unsigned n, int32_t *out);
#endif

#endif
